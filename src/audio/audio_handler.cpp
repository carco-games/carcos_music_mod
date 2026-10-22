#include "audio_handler.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>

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

// IMPORT_SERVICE(AudioService, svc_audio);
IMPORT_SERVICE(FileService, svc_file);

struct AudioHandler::Decoder::Impl {
    enum class Kind { None, Mp3, Flac, Wav, Vorbis } kind{};
    drmp3 mp3{};
    drwav wav{};
    drflac* flac{};
    stb_vorbis* vorbis{};
    uint32_t rate{}, channels{};
    uint64_t length{};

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
    }
};

AudioHandler::Decoder::Decoder() = default;
AudioHandler::Decoder::~Decoder() = default;

void AudioHandler::Decoder::close() {
    impl.reset();
}

void AudioHandler::Decoder::open(std::span<const std::byte> bytes) {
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
        throw std::runtime_error{
            "Unsupported or damaged audio file. Choose MP3, Ogg Vorbis, FLAC, or WAV."};
    }
    if (next->channels < 1 || next->channels > 2 || next->rate < 8000 || next->rate > 192000) {
        throw std::runtime_error{"Choose mono or stereo audio between 8 and 192 kHz."};
    }
    if (!next->length) {
        throw std::runtime_error{"The file contains no decodable audio frames."};
    }
    impl = std::move(next);
}

uint32_t AudioHandler::Decoder::read(std::span<float> interleaved) {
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
    default:
        return 0;
    }
}

bool AudioHandler::Decoder::seek(uint64_t frame) {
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
    default:
        return false;
    }
}

uint32_t AudioHandler::Decoder::sample_rate() const {
    return impl ? impl->rate : 0;
}

uint32_t AudioHandler::Decoder::channels() const {
    return impl ? impl->channels : 0;
}

uint64_t AudioHandler::Decoder::length_frames() const {
    return impl ? impl->length : 0;
}

const char* AudioHandler::Decoder::format_name() const {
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
    default:
        return "None";
    }
}

AudioHandler* g_audioHandler;
std::unique_ptr<AudioHandler::TrackFile> primaryTrack;
std::unique_ptr<AudioHandler::TrackFile> secondaryTrack;
std::unique_ptr<AudioHandler::TrackFile> astTrack;
// AudioStreamHandle primaryStream{};
// AudioStreamHandle secondaryStream{};
// AudioStreamHandle astStream{};
std::array<float, 4096 * 2> pcm{};
uint32_t pendingFrames{}, pendingOffset{}, openRetries{};
int64_t seekPercent{};
bool picking{}, playing{}, primaryPaused{}, primaryEof{}, primaryLoop{}, duckBgm{true}, primaryWrapped{};
double startSeconds{}, positionSeconds{};

void AudioHandler::initialize(ConfigHandler* config_handler) {
    configHandler = config_handler;
    g_audioHandler = this;
}

void check(ModResult result, const char* operation) {
    if (result != MOD_OK) {
        throw std::runtime_error{std::string{operation} + " failed (" + std::to_string(result) + ")."};
    }
}

double primaryDuration() {
    return primaryTrack ? double(primaryTrack->decoder.length_frames()) / primaryTrack->decoder.sample_rate() : 0;
}

double secondaryDuration() {
    return secondaryTrack ? double(secondaryTrack->decoder.length_frames()) / secondaryTrack->decoder.sample_rate() : 0;
}

void close_primary_stream() {
    // if (stream) {
    //     svc_audio->close(mod_ctx, stream);
    // }
    // stream = 0;
    // snapshot = AUDIO_STREAM_STATE_INIT;
    // pendingFrames = pendingOffset = 0;
    // startPending = false;
    // eof = false;
}

void stop() {
    close_primary_stream();
    // advancePending = false;
    // playing = primaryPaused = false;
    // positionSeconds = startSeconds = 0;
    // message.clear();
}

void primaryStartAt(double seconds, bool shouldPlay) {
    if (!primaryTrack) {
        return;
    }

    close_primary_stream();
    const auto frame = std::min<uint64_t>(
        static_cast<uint64_t>(std::max(0.0, seconds) * primaryTrack->decoder.sample_rate()),
        primaryTrack->decoder.length_frames() - 1);
    if (!primaryTrack->decoder.seek(frame)) {
        g_audioHandler->setPrimaryTrackPlaying(false);
        primaryPaused = false;
        throw std::runtime_error{"The decoder could not seek to that position."};
    }

    positionSeconds = startSeconds + double(frame) / primaryTrack->decoder.sample_rate();
    g_audioHandler->setPrimaryTrackPlaying(shouldPlay);
    primaryPaused = !g_audioHandler->getPrimaryTrackPlaying();
    primaryWrapped = false;
    g_audioHandler->setStartPrimaryTrack(true);
    openRetries = 0;
}

void AudioHandler::loadPrimaryTrack(std::string filepath, int64_t trackID, int64_t trackType) {
    auto next = std::make_unique<TrackFile>();
    check(svc_file->read_all(mod_ctx, filepath.c_str(), &next->bytes), "Reading music");
    next->decoder.open({static_cast<const std::byte*>(next->bytes.data), next->bytes.size});
    next->location = filepath;
    std::string nextLocation{filepath};
    stop();
    primaryTrack = std::move(next);
    seekPercent = 0;
    PrimaryTrackPlaying = true;
    PrimaryTrackID = trackID;
    PrimaryTrackType = trackType;
    // message.clear();
}

void AudioHandler::stopPrimaryStream() {
    close_primary_stream();
    PrimaryTrackPlaying = false;
}

void AudioHandler::stopTracks() {

}

ModResult AudioHandler::pumpPrimary() {
    if (startPrimaryTrack) {
        // AudioStreamDesc desc = AUDIO_STREAM_DESC_INIT;
        // desc.format = AUDIO_FORMAT_F32;
        // desc.sample_rate = primaryTrack->decoder.sample_rate();
        // desc.channels = primaryTrack->decoder.channels();
        // desc.volume = getPrimaryTrack()->getVolume() / 100.0f;
        // desc.pitch = pitch / 100.0f;
        // desc.duck_bgm = duckBgm;
        // desc.stop_on_scene_change = false;
        // const auto result = svc_audio->open(mod_ctx, &desc, &stream);
        // if (result == MOD_UNAVAILABLE && ++openRetries < 300) {
        //     return;
        // }

        if (PrimaryTrackPlaying) {
            // check(svc_audio->play(mod_ctx, primaryStream, fade_ms()), "Starting playback");
        }
        startPrimaryTrack = false;
    }

    // if (!primaryStream) {
    //     return;
    // }

    // check(svc_audio->get_state(mod_ctx, stream, &snapshot), "Reading playback state");
    // positionSeconds = startSeconds
        // + snapshot.position_frames / static_cast<double>(primaryTrack->decoder.sample_rate());
    if (primaryWrapped) {
        positionSeconds = std::fmod(positionSeconds, primaryDuration());
    } else {
        positionSeconds = std::min(positionSeconds, secondaryDuration());
    }

    // if (snapshot.phase == AUDIO_STREAM_ENDED) {
        if (primaryLoop && PrimaryTrackPlaying) {
            primaryStartAt(((double)getPrimaryTrack()->getLoopStartPosMs() / 1000.0), true);
        } else {
            close_primary_stream();
            PrimaryTrackPlaying = primaryPaused = false;
            positionSeconds = primaryDuration();
        }
        return MOD_OK;
    // }

    for (unsigned batch = 0; batch < 4 && !primaryEof; ++batch) {
        uint32_t budget{};
        // check(svc_audio->get_writable_frames(mod_ctx, stream, &budget), "Checking stream capacity");
        if (!budget) {
            break;
        }

        if (pendingOffset == pendingFrames) {
            pendingOffset = 0;
            const auto count = std::min(budget, 4096u);
            pendingFrames = primaryTrack->decoder.read({pcm.data(), count * primaryTrack->decoder.channels()});
            if (!pendingFrames && primaryLoop) {
                if (!primaryTrack->decoder.seek(0)) {
                    throw std::runtime_error{"Could not rewind the loop."};
                }
                primaryWrapped = true;
                pendingFrames =
                    primaryTrack->decoder.read({pcm.data(), count * primaryTrack->decoder.channels()});
                if (!pendingFrames) {
                    throw std::runtime_error{"No audio could be decoded at the loop start."};
                }
            }
            if (!pendingFrames) {
                // check(svc_audio->end_of_stream(mod_ctx, stream), "Finishing stream");
                primaryEof = true;
                break;
            }
        }

        uint32_t accepted{};
        // check(svc_audio->write(mod_ctx, primaryStream,
        //           pcm.data() + pendingOffset * primaryTrack->decoder.channels(),
        //           std::min(budget, pendingFrames - pendingOffset), &accepted),
            // "Writing audio");
        pendingOffset += accepted;
        if (!accepted) {
            break;
        }
    }
}

ModResult AudioHandler::update(ModError* error) {
    if (stopAllTracks) {
        stopTracks();
        stopAllTracks = false;
        return MOD_OK;
    }

    if (stopPrimaryTrack) {
        stopPrimaryStream();
        PrimaryTrackPlaying = false;
        stopPrimaryTrack = false;
    }

    ModResult result;
    if (startPrimaryTrack) {
        std::string filepath = getPrimaryTrack()->getFilepath();
        if (!filepath.empty()) {
            loadPrimaryTrack(filepath, PrimaryTrackID, PrimaryTrackType);
        }
        // Begin track playback
    }

    // Check if primary audio data needs to be pumped
    if (PrimaryTrackPlaying) {
        result = pumpPrimary();
    }

    // Check if secondary audio data needs to be pumped
    if (SecondaryTrackPlaying) {
        
    }

    return MOD_OK;
}