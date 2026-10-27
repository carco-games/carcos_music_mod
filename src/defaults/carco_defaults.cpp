#include "carco_defaults.hpp"
#include <mods/svc/host.h>
#include <fstream>
#include <dr_wav.h>

IMPORT_SERVICE(HostService, svc_host);

namespace fs = std::filesystem;

static fs::path getTrimmedFolder() {
    return fs::path(svc_host->mod_dir(mod_ctx)) / "trimmed";
}
const char* g_dataDir = nullptr;

AudioHandler* g_handler;

static std::string requiredFileNames[] = {
    "Armogohma", "Blizzeta", "Diababa", "Faron_Light_Spirit", "Faron_Woods",
    "Fyrus", "Ganon", "Ganondorf", "Gerudo_Desert", "Hidden_Village",
    "History_Of_Light_And_Shadow", "Hyrule_Castle", "Ilia",
    "Into_The_Twilight", "Kakariko_Village", "Lake_Hylia", "Midna",
    "Midnas_Lament", "Morpheel", "Ook", "Puppet_Zelda",
    "Ralis",
};

bool checkCarcoDefaultsFolder(Folder& defaults_folder) {
    for (const auto& requiredFileName : requiredFileNames) {
        bool fileFound = std::any_of(
            defaults_folder.entries.begin(),
            defaults_folder.entries.end(),
            [&requiredFileName](const auto& file) {
                return std::filesystem::path(file.name).stem() == requiredFileName;
            }
        );

        if (!fileFound) {
            return false;
        }
    }

    return true;
}

static std::vector<std::byte> createTrimmedWav(TrackFile& track, uint32_t targetDurationMs) {
    auto& decoder = track.decoder;

    const uint32_t sampleRate = decoder.sample_rate();
    const uint32_t channels = decoder.channels();
    const uint64_t totalFrames = decoder.length_frames();

    if (sampleRate == 0 || channels == 0) {
        throw std::runtime_error("Invalid audio format");
    }

    const uint64_t startFrame = static_cast<uint64_t>(track.firstAudibleMs) * sampleRate / 1000;
    if (startFrame >= totalFrames) {
        throw std::runtime_error("Audio start is beyond track length");
    }

    const uint64_t targetFrames = static_cast<uint64_t>(targetDurationMs) * sampleRate / 1000;
    const uint64_t framesToKeep = std::min(targetFrames, totalFrames - startFrame);
    if (framesToKeep == 0 || framesToKeep > std::numeric_limits<size_t>::max() / channels) {
        throw std::runtime_error("Invalid trimmed audio length");
    }

    if (!decoder.seek(startFrame)) {
        throw std::runtime_error("Failed to seek to audio start");
    }

    std::vector<float> samples(static_cast<size_t>(framesToKeep) * channels);
    uint64_t framesReadTotal = 0;

    while (framesReadTotal < framesToKeep) {
        const size_t remainingFrames = static_cast<size_t>(framesToKeep - framesReadTotal);
        const uint32_t framesRead = decoder.read({
            samples.data() + framesReadTotal * channels,
            remainingFrames * channels
        });

        if (framesRead == 0) {
            throw std::runtime_error("Unexpected end of audio");
        }

        framesReadTotal += framesRead;
    }

    decoder.seek(0);

    // Encode samples as 32-bit floating-point WAV
    drwav_data_format format{};
    format.container = drwav_container_riff;
    format.format = DR_WAVE_FORMAT_IEEE_FLOAT;
    format.channels = channels;
    format.sampleRate = sampleRate;
    format.bitsPerSample = 32;

    void* outputData = nullptr;
    size_t outputSize = 0;
    drwav wav{};

    if (!drwav_init_memory_write(&wav, &outputData, &outputSize, &format, nullptr)) {
        throw std::runtime_error("Failed to initialize WAV writer");
    }

    const uint64_t written = drwav_write_pcm_frames(&wav, framesToKeep, samples.data());
    drwav_uninit(&wav);

    if (written != framesToKeep) {
        drwav_free(outputData, nullptr);
        throw std::runtime_error("Failed to encode WAV file");
    }

    const auto* begin = static_cast<const std::byte*>(outputData);
    std::vector<std::byte> result(begin, begin + outputSize);
    drwav_free(outputData, nullptr);

    return result;
}

static void writeTrimmedWav(const fs::path& outputPath, const std::vector<std::byte>& wavBytes) {
    std::ofstream output(outputPath, std::ios::binary);

    if (!output) {
        throw std::runtime_error("Could not open output file: " + outputPath.string());
    }

    output.write(reinterpret_cast<const char*>(wavBytes.data()), static_cast<std::streamsize>(wavBytes.size()));
    if (!output) {
        throw std::runtime_error("Failed to write WAV: " + outputPath.string());
    }
}

static std::vector<TrackFile> baseAudioFiles;

static ModResult createTrimmedBaseFiles() {
    mods::log::debug("[Trimmed WAV] Starting creation");
    mods::log::debug("[Trimmed WAV] Number of base tracks: {}", baseAudioFiles.size());
    try {
        const fs::path trimmedFolder = getTrimmedFolder();
        mods::log::debug("[Trimmed WAV] Output folder: {}", trimmedFolder.string());
        fs::create_directories(trimmedFolder);
        mods::log::debug("[Trimmed WAV] Output folder created/verified");
        size_t tracksProcessed = 0;
        size_t tracksSkipped = 0;

        for (auto& track : baseAudioFiles) {
            mods::log::debug("[Trimmed WAV] Processing track: '{}'", track.name);
            const auto metadata = std::find_if(
                std::begin(BASE_TRACK_METADATA),
                std::end(BASE_TRACK_METADATA),
                [&](const BaseTrackMetadata& entry) {
                    return entry.name == fs::path(track.name).stem().string();
                }
            );

            if (metadata == std::end(BASE_TRACK_METADATA)) {
                mods::log::debug("[Trimmed WAV] No metadata found for '{}'; skipping", track.name);
                ++tracksSkipped;
                continue;
            }

            mods::log::debug(
                "[Trimmed WAV] Found metadata for '{}'; target duration: {} ms",
                track.name,
                metadata->targetDurationMs
            );

            mods::log::debug("[Trimmed WAV] Generating WAV bytes for '{}'",
                             track.name);

            auto wavBytes = createTrimmedWav(track, metadata->targetDurationMs);
            mods::log::debug(
                "[Trimmed WAV] Generated {} bytes for '{}'",
                wavBytes.size(),
                track.name
            );
            const fs::path outputPath = trimmedFolder / (track.name);
            mods::log::debug("[Trimmed WAV] Writing to: {}",
                             outputPath.string());
            writeTrimmedWav(outputPath, wavBytes);
            mods::log::debug("[Trimmed WAV] Write completed for: {}",
                             outputPath.string());

            // Verify the file exists and report its size.
            if (fs::exists(outputPath)) {
                mods::log::debug(
                    "[Trimmed WAV] Verified file exists: {} ({} bytes)",
                    outputPath.string(),
                    fs::file_size(outputPath)
                );
            } else {
                mods::log::debug(
                    "[Trimmed WAV] WARNING: File does not exist after writing: {}",
                    outputPath.string()
                );
            }

            ++tracksProcessed;
        }

        // const fs::path playPath = trimmedFolder / ("Fyrus.wav");
        // g_handler->loadPrimaryTrack(playPath.string(), 0, 0);
        // g_handler->initializePlayback();
    } catch (const std::exception& e) {
        svc_host->fail(mod_ctx, MOD_ERROR, e.what());
        return MOD_ERROR;
    }
}

void trimTrack(const fs::path& filePath, const ClipMetadata& clip_metadata) {

}

void clipOperations(const fs::path& filePath, const TrackMetadata& metadata) {
    for (const ClipMetadata& clip : metadata.clips) {
        // switch (clip.operation) {
        //     case Operation::TRIM:

        // }
    }
}

static void processTrackEditing() {
    for (const auto& track : fs::directory_iterator(getTrimmedFolder())) {
        const fs::path filePath = track.path();
        const std::string fileName = filePath.stem().string();

        const auto metadata = std::find_if(
            std::begin(TRACK_METADATA),
            std::end(TRACK_METADATA),
            [&](const TrackMetadata& entry) {
                return entry.name == fileName;
            }
        );

        if (metadata == std::end(TRACK_METADATA)) {
            continue;
        }

        // const auto baseTrack = std::find_if(
        //     baseAudioFiles.begin(),
        //     baseAudioFiles.end(),
        //     [&]
        // )

        for (const auto clip : metadata->clips) {
            switch (clip.operation) {

            }
        }
    }
}

static std::vector<AstClip> baseAstClips;

ModResult createCarcoDefaults(Folder& defaults_folder) {
    mods::log::debug("Creating default tracks");
    if (svc_host->data_dir(mod_ctx, &g_dataDir) != MOD_OK) {
        return MOD_ERROR;
    }

    ModResult result{};
    FileStreamHandle file{};

    // Collect all base audio files
    for (const auto& track : defaults_folder.entries) {
        result = svc_file->open(mod_ctx, track.location.c_str(), FILE_OPEN_READ, &file);
        if (result != MOD_OK) {
            return result;
        }

        baseAudioFiles.emplace_back();
        auto& trackData = baseAudioFiles.back();
        result = svc_file->read_all(mod_ctx, track.location.c_str(), &trackData.bytes);
        trackData.name = track.name;
        trackData.location = track.location;
        trackData.decoder.open({
            static_cast<const std::byte*>(trackData.bytes.data),
            trackData.bytes.size
        });

        // Find first audible ms pos
        trackData.firstAudibleMs = findFirstAudibleMs(trackData.decoder);
        trackData.decoder.seek(0);
    }

    // Create trimmed base WAV files
    result = createTrimmedBaseFiles();
    if (result != MOD_OK) {
        return MOD_ERROR;
    }

    // Gather needed base AST files and extract clips
    // For loop to iterate over (ideally) required ast filepaths
    // AudioHandler::extractAstClips(baseAstClips, name)

    // Perform clip operations
    processTrackEditing();

    // Create custom tracks
    if (g_dataDir == nullptr) {
        throw std::runtime_error("Data dir is null");
    }

    return MOD_OK;
}

uint32_t findFirstAudibleMs(Decoder& decoder) {
    constexpr float threshold = 1e-10f; // -200 dBFS
    constexpr uint32_t framesPerRead = 4096;
    const uint32_t sampleRate = decoder.sample_rate();
    const uint32_t channels = decoder.channels();

    if (sampleRate == 0 || channels == 0) {
        return 0;
    }

    std::array<float, framesPerRead * 2> buffer{};
    uint64_t framesScanned = 0;

    while (true) {
        const uint32_t framesRead = decoder.read(std::span<float>{buffer.data(), framesPerRead * channels});

        if (framesRead == 0) { break; }

        for (uint32_t frame = 0; frame < framesRead; ++frame) {
            for (uint32_t channel = 0; channel < channels; ++channel) {
                const float sample = buffer[frame * channels + channel];

                if (std::abs(sample) > threshold) {
                    const uint64_t firstFrame = framesScanned + frame;

                    return static_cast<uint32_t>(firstFrame * 1000 / sampleRate);
                }
            }
        }

        framesScanned += framesRead;
    }

    return 0;
}

void initializeDefaults(AudioHandler* audio_handler) {
    g_handler = audio_handler;
}