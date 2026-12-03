#include "audio_handler.hpp"
#include "config.hpp"
#include "../defaults/carco_defaults.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include "Z2AudioLib/Z2AudioMgr.h"
#include "Z2AudioLib/Z2SeqMgr.h"

#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#include "dr_mp3.h"
#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_STDIO
#include "dr_flac.h"
#define DR_WAV_IMPLEMENTATION
#define DR_WAV_NO_STDIO
#include "dr_wav.h"
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "stb_vorbis.c"
extern "C" {
#include "libvgmstream.h"
#include "libvgmstream_streamfile.h"
}

// IMPORT_SERVICE(AudioService, svc_audio);
IMPORT_SERVICE(FileService, svc_file);

namespace AstHelpers {

struct MemoryStream {
    const std::byte* data;
    size_t size;
    std::string filename;
};

int memoryRead(void* userData, uint8_t* dst, int64_t offset, int length) {
    auto* stream = static_cast<MemoryStream*>(userData);

    if (!stream || !dst || offset < 0 || length <= 0) {
        return 0;
    }

    const auto start = static_cast<uint64_t>(offset);
    if (start >= stream->size) {
        return 0;
    }

    const size_t available = stream->size - static_cast<size_t>(start);
    const size_t count = std::min(available, static_cast<size_t>(length));

    std::memcpy(dst, stream->data + start, count);
    return static_cast<int>(count);
}

int64_t memoryGetSize(void* userData) {
    const auto* stream = static_cast<MemoryStream*>(userData);
    return stream ? stream->size : 0;
}

const char* memoryGetName(void* userData) {
    const auto* stream = static_cast<MemoryStream*>(userData);
    return stream ? stream->filename.c_str() : "";
}

libstreamfile_t* memoryOpen(void* userData, const char* filename) {
    const auto* original = static_cast<MemoryStream*>(userData);

    if (!original || !filename || original->filename != filename) {
        return nullptr;
    }

    auto stream = std::make_unique<MemoryStream>(*original);
    auto file = std::make_unique<libstreamfile_t>();

    file->user_data = stream.get();
    file->read = memoryRead;
    file->get_size = memoryGetSize;
    file->get_name = memoryGetName;
    file->open = memoryOpen;
    file->close = [](libstreamfile_t* sf) {
        if (!sf) {
            return;
        }

        delete static_cast<MemoryStream*>(sf->user_data);
        delete sf;
    };

    stream.release();
    return file.release();
}

libstreamfile_t* createMemoryStreamFile(std::span<const std::byte> bytes) {
    auto stream = std::make_unique<MemoryStream>();
    stream->data = bytes.data();
    stream->size = static_cast<int64_t>(bytes.size());
    stream->filename = "audio.ast";

    auto file = std::make_unique<libstreamfile_t>();
    file->user_data = stream.get();
    file->read = memoryRead;
    file->get_size = memoryGetSize;
    file->get_name = memoryGetName;
    file->open = memoryOpen;
    file->close = [](libstreamfile_t* sf) {
        if (!sf) {
            return;
        }

        delete static_cast<MemoryStream*>(sf->user_data);
        delete sf;
    };

    stream.release();
    return file.release();
}

}; // AstHelpers

struct Decoder::Impl {
    enum class Kind { None, Mp3, Flac, Wav, Vorbis, Ast } kind{};
    drmp3 mp3{};
    drwav wav{};
    drflac* flac{};
    stb_vorbis* vorbis{};
    libvgmstream_t* vgmstream{};

    uint32_t rate{}, channels{};
    uint64_t length{};

    size_t bufferedFrames{};
    size_t bufferOffset{};

    ~Impl() {
        if (kind == Kind::Mp3) {
            drmp3_uninit(&mp3);
        }
        if (kind == Kind::Wav) {
            drwav_uninit(&wav);
        }
        if (flac) {
            drflac_close(flac);
        }
        if (vorbis) {
            stb_vorbis_close(vorbis);
        }
        if (vgmstream) {
            libvgmstream_free(vgmstream);
        }
    }
};

Decoder::Decoder() = default;
Decoder::~Decoder() = default;
Decoder::Decoder(Decoder&&) noexcept = default;
Decoder& Decoder::operator=(Decoder&&) noexcept = default;

void Decoder::close() {
    impl.reset();
}

void Decoder::open(std::span<const std::byte> bytes) {
    auto next = std::make_unique<Impl>();
    if (bytes.size() < 4 || bytes.size() > std::numeric_limits<int>::max()) {
        throw std::runtime_error{"Empty or oversized audio file."};
    }
    if (std::memcmp(bytes.data(), "OggS", 4) == 0) {
        int error{};
        next->vorbis = stb_vorbis_open_memory(reinterpret_cast<const unsigned char*>(bytes.data()),
            static_cast<int>(bytes.size()), &error, nullptr);
        if (!next->vorbis) {
            throw std::runtime_error{
                "Cannot decode this Ogg file. Choose Ogg Vorbis; Ogg Opus is not supported."};
        }
        next->kind = Impl::Kind::Vorbis;
        const auto info = stb_vorbis_get_info(next->vorbis);
        next->rate = info.sample_rate;
        next->channels = info.channels;
        next->length = stb_vorbis_stream_length_in_samples(next->vorbis);
    } else if (std::memcmp(bytes.data(), "fLaC", 4) == 0) {
        next->flac = drflac_open_memory(bytes.data(), bytes.size(), nullptr);
        if (!next->flac) {
            throw std::runtime_error{"Cannot decode this FLAC file."};
        }
        next->kind = Impl::Kind::Flac;
        next->rate = next->flac->sampleRate;
        next->channels = next->flac->channels;
        next->length = next->flac->totalPCMFrameCount;
    } else if (drwav_init_memory(&next->wav, bytes.data(), bytes.size(), nullptr)) {
        next->kind = Impl::Kind::Wav;
        next->rate = next->wav.sampleRate;
        next->channels = next->wav.channels;
        next->length = next->wav.totalPCMFrameCount;
    } else if (drmp3_init_memory(&next->mp3, bytes.data(), bytes.size(), nullptr)) {
        next->kind = Impl::Kind::Mp3;
        next->rate = next->mp3.sampleRate;
        next->channels = next->mp3.channels;
        next->length = drmp3_get_pcm_frame_count(&next->mp3);
        if (!drmp3_seek_to_pcm_frame(&next->mp3, 0)) {
            throw std::runtime_error{"Cannot rewind this MP3 file."};
        }
    } else {
        // AST decoder
        next->vgmstream = libvgmstream_init();

        if (!next->vgmstream) {
            throw std::runtime_error{"Could not initialize vgmstream decoder"};
        }

        libvgmstream_config_t config{};
        config.ignore_loop = true;
        config.force_sfmt = LIBVGMSTREAM_SFMT_FLOAT;

        libvgmstream_setup(next->vgmstream, &config);

        auto* streamFile = AstHelpers::createMemoryStreamFile(bytes);
        const int result = libvgmstream_open_stream(next->vgmstream, streamFile, 0);
        streamFile->close(streamFile);
        // libstreamfile_close(streamFile);

        if (result < 0 || !next->vgmstream->format) {
            throw std::runtime_error{
                "Unsupported or damaged audio file. Choose MP3, "
                "Ogg Vorbis, FLAC, WAV, or a supported AST file."
            };
        }

        const auto* format = next->vgmstream->format;

        next->kind = Impl::Kind::Ast;
        next->rate = static_cast<uint32_t>(format->sample_rate);
        next->channels = static_cast<uint32_t>(format->channels);
        next->length = format->play_samples > 0 ?
            static_cast<uint64_t>(format->play_samples) : 0;
    }
    if (next->channels < 1 || next->channels > 2 || next->rate < 8000 || next->rate > 192000) {
        throw std::runtime_error{"Choose mono or stereo audio between 8 and 192 kHz."};
    }
    if (!next->length) {
        throw std::runtime_error{"The file contains no decodable audio frames."};
    }
    impl = std::move(next);
}

uint32_t Decoder::read(std::span<float> interleaved) {
    if (!impl) {
        return 0;
    }
    const auto frames =
        std::min<size_t>(interleaved.size() / impl->channels, std::numeric_limits<int>::max() / 2);
    switch (impl->kind) {
    case Impl::Kind::Mp3:
        return drmp3_read_pcm_frames_f32(&impl->mp3, frames, interleaved.data());
    case Impl::Kind::Flac:
        return drflac_read_pcm_frames_f32(impl->flac, frames, interleaved.data());
    case Impl::Kind::Wav:
        return drwav_read_pcm_frames_f32(&impl->wav, frames, interleaved.data());
    case Impl::Kind::Vorbis:
        return stb_vorbis_get_samples_float_interleaved(impl->vorbis, impl->channels,
            interleaved.data(), static_cast<int>(frames * impl->channels));
    case Impl::Kind::Ast: {
            // AST reader
            size_t framesWritten = 0;
            const size_t capacityFrames = interleaved.size() / impl->channels;

            while (framesWritten < capacityFrames) {
                if (impl->bufferOffset < impl->bufferedFrames) {
                    const size_t available = impl->bufferedFrames - impl->bufferOffset;
                    const size_t framesToCopy = std::min(available, capacityFrames - framesWritten);
                    const auto* samples = static_cast<const float*>(impl->vgmstream->decoder->buf);
                    const size_t sourceOffset = impl->bufferOffset * impl->channels;
                    const size_t destinationOffset = framesWritten * impl->channels;
                    const size_t sampleCount = framesToCopy * impl->channels;

                    std::copy_n(samples + sourceOffset, sampleCount, interleaved.data() + destinationOffset);

                    impl->bufferOffset += framesToCopy;
                    framesWritten += framesToCopy;
                    continue;
                }

                const auto* state = impl->vgmstream->decoder;
                if (state && state->done) {
                    break;
                }

                if (libvgmstream_render(impl->vgmstream) < 0) {
                    throw std::runtime_error{"vgmstream failed while decoding ast"};
                }

                const auto* decoded = impl->vgmstream->decoder;
                impl->bufferedFrames = static_cast<size_t>(std::max(decoded->buf_samples, 0));
                impl->bufferOffset = 0;

                if (impl->bufferedFrames == 0) {
                    if (decoded->done) {
                        break;
                    }
                    break;
                }
            }

            return static_cast<uint32_t>(framesWritten);
    }
    default:
        return 0;
    }
}

bool Decoder::seek(uint64_t frame) {
    if (!impl || frame >= impl->length) {
        return false;
    }
    switch (impl->kind) {
    case Impl::Kind::Mp3:
        return drmp3_seek_to_pcm_frame(&impl->mp3, frame);
    case Impl::Kind::Flac:
        return drflac_seek_to_pcm_frame(impl->flac, frame);
    case Impl::Kind::Wav:
        return drwav_seek_to_pcm_frame(&impl->wav, frame);
    case Impl::Kind::Vorbis:
        return frame <= std::numeric_limits<unsigned int>::max() &&
               stb_vorbis_seek(impl->vorbis, frame);
    case Impl::Kind::Ast:
        libvgmstream_seek(impl->vgmstream, static_cast<int64_t>(frame));
        impl->bufferedFrames = 0;
        impl->bufferOffset = 0;
        return true;
    default:
        return false;
    }
}

uint32_t Decoder::sample_rate() const {
    return impl ? impl->rate : 0;
}

uint32_t Decoder::channels() const {
    return impl ? impl->channels : 0;
}

uint64_t Decoder::length_frames() const {
    return impl ? impl->length : 0;
}

const char* Decoder::format_name() const {
    if (!impl) {
        return "None";
    }
    switch (impl->kind) {
    case Impl::Kind::Mp3:
        return "MP3";
    case Impl::Kind::Flac:
        return "FLAC";
    case Impl::Kind::Wav:
        return "WAV";
    case Impl::Kind::Vorbis:
        return "Ogg Vorbis";
    case Impl::Kind::Ast:
        return impl->vgmstream->format->meta_name;
    default:
        return "None";
    }
}

AudioHandler* g_audioHandler;
std::unique_ptr<TrackFile> primaryTrack;
std::unique_ptr<TrackFile> secondaryTrack;
std::unique_ptr<TrackFile> astTrack;
// AudioStreamHandle primaryStream{};
// AudioStreamHandle secondaryStream{};
// AudioStreamHandle astStream{};
std::array<float, 4096 * 2> pcm{};
uint32_t pendingFrames{}, pendingOffset{}, openRetries{};
int64_t primarySeekPercent{};
bool picking{}, playing{}, primaryPaused{}, primaryEof{}, primaryLoop{}, duckBgm{true}, primaryWrapped{};
double startSeconds{}, positionSeconds{};

void AudioHandler::initialize(ConfigHandler* config_handler) {
    configHandler = config_handler;
    g_audioHandler = this;
}

double primaryDuration() {
    return primaryTrack ? double(primaryTrack->decoder.length_frames()) / primaryTrack->decoder.sample_rate() : 0;
}

double secondaryDuration() {
    return secondaryTrack ? double(secondaryTrack->decoder.length_frames()) / secondaryTrack->decoder.sample_rate() : 0;
}

// void primaryStartAt(double seconds, bool shouldPlay) {
//     if (!primaryTrack) {
//         return;
//     }

//     const auto frame = std::min<uint64_t>(
//         static_cast<uint64_t>(std::max(0.0, seconds) * primaryTrack->decoder.sample_rate()),
//         primaryTrack->decoder.length_frames() - 1);
//     if (!primaryTrack->decoder.seek(frame)) {
//         g_audioHandler->setPrimaryStreamPlaying(false);
//         primaryPaused = false;
//         throw std::runtime_error{"The decoder could not seek to that position."};
//     }

//     positionSeconds = startSeconds + double(frame) / primaryTrack->decoder.sample_rate();
//     g_audioHandler->setPrimaryStreamPlaying(shouldPlay);
//     primaryPaused = !g_audioHandler->getPrimaryStreamPlaying();
//     primaryWrapped = false;
//     g_audioHandler->setStartPrimaryStream(true);
//     openRetries = 0;
// }

void AudioHandler::loadTrack(int64_t trackID, int64_t trackType) {
    TrackConfig& trackConfig = Z2DxGetConfig()->getTrackConfig(trackType, trackID);

    // Check if custom music should be played at all
    if (trackConfig.getPlayOriginal().get()) {
        return;
    }

    // Check if requested track is already playing
    if (primaryStream.checkTrackPlaying(trackID) || secondaryStream.checkTrackPlaying(trackID)) {
        return;
    }

    // Get filepath of track
    const std::string filePath = trackConfig->getFilepath();

    check(svc_file->check(mod_ctx, filePath.c_str()), "Accessing Track File");
    FileStreamHandle file{};
    check(svc_file->open(mod_ctx, filePath.c_str(), FILE_OPEN_READ, &file), "Opening file");
    uint64_t size{};
    const auto sizeResult = svc_file->size(mod_ctx, file, &size);
    svc_file->close(mod_ctx, file);
    check(sizeResult, "Reading file size");
    if (!size || size > 256u * 1024u * 1024u) {
        throw std::runtime_error{"Audio file is empty."};
    }

    auto next = std::make_unique<TrackFile>();
    check(svc_file->read_all(mod_ctx, filePath.c_str(), &next->bytes), "Reading music");
    next->decoder.open({static_cast<const std::byte*>(next->bytes.data), next->bytes.size});
    next->location = filePath;

    if (!primaryStream.isPlaying()) {
        mods::log::debug("Initializing primary stream");
        primaryTrack = std::move(next);
        primaryStream.configureStream(configHandler, trackID, trackType);
        primaryStream.initStream(primaryTrack.get());
    } else if (!secondaryStream.isPlaying()) {
        mods::log::debug("Initializing secondary stream");
        secondaryTrack = std::move(next);
        secondaryStream.configureStream(configHandler, trackID, trackType);
        secondaryStream.initStream(secondaryTrack.get());
    }
}

ModResult AudioHandler::update(ModError* error) {
    // Check fade finishes
    primaryStream.checkFadeFinished();
    secondaryStream.checkFadeFinished();

    // Check volume changes
    primaryStream.checkVolume(configHandler);
    secondaryStream.checkVolume(configHandler);

    return MOD_OK;
}

bool AudioHandler::checkDuck() {
    if (primaryStream.isPlaying()) {
        if (primaryStream.isPaused() && !secondaryStream.isPlaying()) {
            return false;
        }

        return true;
    }

    if (secondaryStream.isPlaying()) {
        if (secondaryStream.isPaused() && !primaryStream.isPlaying()) {
            return false;
        }

        return true;
    }

    return false;
}

void AudioHandler::stopBgmMusic() {
    primaryStream.fadeOutStream(1000, 0.0f);
    secondaryStream.fadeOutStream(1000, 0.0f);
}

void AudioHandler::resumeOriginalMusic() {
    Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(1.0f, 0);
}