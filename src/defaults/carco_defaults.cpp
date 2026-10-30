#include "carco_defaults.hpp"
#include "wav_helpers.hpp"
#include <mods/svc/host.h>
#include <fstream>
#include <dr_wav.h>
#include "dolphin/dvd.h"

IMPORT_SERVICE(HostService, svc_host);

namespace fs = std::filesystem;

static fs::path getTrimmedFolder() {
    return fs::path(svc_host->mod_dir(mod_ctx)) / "trimmed";
}

static fs::path getCarcoDefaultsDir() {
    const char* dataDirPath = nullptr;
    AudioHandler::check(svc_host->data_dir(mod_ctx, &dataDirPath), "Getting mod data directory");
    if (dataDirPath == nullptr) {
        throw std::runtime_error("Mod data directory unavailable");
    }

    const fs::path carcoDefaultsDir = fs::path(dataDirPath) / "carco_defaults";
    fs::create_directories(carcoDefaultsDir);

    return carcoDefaultsDir;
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

static byteVec createTrimmedWav(TrackFile& track, uint32_t targetDurationMs) {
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
    byteVec result(begin, begin + outputSize);
    drwav_free(outputData, nullptr);

    return result;
}

static void writeWavFile(const fs::path& outputPath, const byteVec& wavBytes) {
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

        for (auto& track : baseAudioFiles) {
            const auto metadata = std::find_if(
                std::begin(BASE_TRACK_METADATA),
                std::end(BASE_TRACK_METADATA),
                [&](const BaseTrackMetadata& entry) {
                    return entry.name == fs::path(track.name).stem().string();
                }
            );

            if (metadata == std::end(BASE_TRACK_METADATA)) {
                continue;
            }

            // Skip files that have already been created
            const fs::path checkPath = trimmedFolder / (track.name + ".wav");
            if (fs::exists(checkPath)) {
                mods::log::debug("Skipping file: {}", checkPath.string());
                continue;
            }

            const fs::path outputPath = trimmedFolder / track.name;
            auto wavBytes = createTrimmedWav(track, metadata->targetDurationMs);
            writeWavFile(outputPath, wavBytes);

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
        }
    } catch (const std::exception& e) {
        svc_host->fail(mod_ctx, MOD_ERROR, e.what());
        return MOD_ERROR;
    }

    mods::log::debug("Created all base tracks");
}

uint64_t getWavDuration(const byteVec& sourceBytes) {
    WavLayout source = parseWav(sourceBytes);
    const uint64_t totalFrames = source.dataSize / source.blockAlign;
    return totalFrames * 1000 / source.sampleRate;
}

byteVec clipOp_trimTrack(const byteVec& sourceBytes, const ClipMetadata& clip_metadata) {
    byteVec result = trimWavBytes(sourceBytes, clip_metadata.clipStartPosMs, clip_metadata.clipEndPosMs);
    
    // Check for fades
    if (clip_metadata.clipFadeInMs > 0) {
        result = applyFadeIn(result, 0, clip_metadata.clipFadeInMs);
    }

    if (clip_metadata.clipFadeOutMs > 0) {
        const WavLayout wav = parseWav(result);
        const uint64_t totalFrames = wav.dataSize / wav.blockAlign;
        const uint64_t durationMs = totalFrames * 1000 / wav.sampleRate;
        if (clip_metadata.clipFadeOutMs > durationMs) {
            throw std::runtime_error("Fade out exceeds clip duration");
        }

        result = applyFadeOut(result, 
            static_cast<uint32_t>(durationMs - clip_metadata.clipFadeOutMs),
            static_cast<uint32_t>(durationMs));
    }

    return result;
}

byteVec clipOp_loopSetup(const byteVec& sourceBytes, const ClipMetadata& clip_metadata) {
    byteVec mainTrack = sourceBytes;

    // Extract loop clip to overlay onto main track
    byteVec loopClip = clipOp_trimTrack(mainTrack, clip_metadata);
    
    if (clip_metadata.mainTrackFadeOut > 0) {
        const uint64_t durationMs = getWavDuration(mainTrack);
        if (clip_metadata.mainTrackFadeOut > durationMs) {
            throw std::runtime_error("Fade out exceeds clip duration");
        }
        const uint32_t fadeOutStartMs = static_cast<uint32_t>(durationMs - clip_metadata.mainTrackFadeOut);

        const uint64_t mainDurationMs = getWavDuration(mainTrack);
        const uint64_t clipDurationMs = getWavDuration(loopClip);
        printf("=== LOOP SETUP DEBUG ===\n");
        printf("Main duration: %llu ms\n", mainDurationMs);
        printf("Loop duration: %llu ms\n", clipDurationMs);
        printf("Fade out start: %llu ms\n", fadeOutStartMs);
        printf("Loop insert position: %u ms\n", clip_metadata.clipInsertPosMs);
        printf("Loop end: %llu ms\n",
            static_cast<uint64_t>(clip_metadata.clipInsertPosMs) + clipDurationMs);
        printf("Overlap with main track: %lld ms\n",
            static_cast<int64_t>(mainDurationMs) -
            static_cast<int64_t>(clip_metadata.clipInsertPosMs));
        printf("========================\n");
        const uint32_t fadeOutEndMs = static_cast<uint32_t>(durationMs);
        mainTrack = applyFadeOut(mainTrack, fadeOutStartMs, fadeOutEndMs);
    }
    if (clip_metadata.clipFadeInMs > 0) {
        loopClip = applyFadeIn(loopClip, 0, clip_metadata.clipFadeInMs);
    }

    return overlay(mainTrack, loopClip, clip_metadata.clipInsertPosMs);
}

byteVec clipOp_insertAndCut(const byteVec& sourceBytes, const ClipMetadata& clip_metadata) {
    byteVec mainTrack = sourceBytes;

    // Extract clip to overlay onto main track
    byteVec clip = clipOp_trimTrack(mainTrack, clip_metadata);

    // Get shortened main track clip
    if (clip_metadata.newMainTrackEndPosMs == 0) {
        mainTrack = trimWavBytes(mainTrack, 0, clip_metadata.clipStartPosMs);
    } else {
        mainTrack = trimWavBytes(mainTrack, 0, clip_metadata.newMainTrackEndPosMs);
    }

    // Apply any fades to main track
    if (clip_metadata.mainTrackFadeIn > 0) {
        mainTrack = applyFadeIn(mainTrack, 0, clip_metadata.mainTrackFadeIn);
    }
    
    if (clip_metadata.mainTrackFadeOut > 0) {
        const WavLayout wav = parseWav(mainTrack);
        const uint64_t totalFrames = wav.dataSize / wav.blockAlign;
        const uint64_t durationMs = totalFrames * 1000 / wav.sampleRate;
        if (clip_metadata.mainTrackFadeOut > durationMs) {
            throw std::runtime_error("Fade out exceeds clip duration");
        }
        const uint32_t fadeOutStartMs = static_cast<uint32_t>(durationMs - clip_metadata.mainTrackFadeOut);
        const uint32_t fadeOutEndMs = static_cast<uint32_t>(durationMs);
        mainTrack = applyFadeOut(mainTrack, fadeOutStartMs, fadeOutEndMs);
    }

    return overlay(mainTrack, clip, clip_metadata.clipInsertPosMs);
}

std::vector<byteVec> splitTrack(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs, uint32_t sourceFadeOut, uint32_t sourceFadeIn) {
    byteVec preSegment = trimWavBytes(sourceBytes, 0, startMs);
    byteVec postSegment = trimWavBytes(sourceBytes, endMs, static_cast<uint32_t>(getWavDuration(sourceBytes)));

    if (sourceFadeOut > 0) {
        const uint32_t preDuration = static_cast<uint32_t>(getWavDuration(preSegment));
        preSegment = applyFadeOut(preSegment, preDuration - sourceFadeOut, preDuration);
    }

    if (sourceFadeIn > 0) {
        const uint32_t postDuration = static_cast<uint32_t>(getWavDuration(postSegment));
        postSegment = applyFadeIn(postSegment, postDuration - sourceFadeIn, postDuration);
    }

    return {preSegment, postSegment};
}

byteVec clipOp_cut(const byteVec& sourceBytes, const ClipMetadata& clip_metadata) {
    byteVec mainTrack = sourceBytes;

    std::vector<byteVec> split = splitTrack(mainTrack, clip_metadata.clipStartPosMs,
        clip_metadata.clipEndPosMs, clip_metadata.mainTrackFadeOut, clip_metadata.mainTrackFadeIn);

    return concatenateWavBytes(split[0], split[1]);
}

byteVec clipOp_insertSilence(const byteVec& sourceBytes, const ClipMetadata& clip_metadata) {
    byteVec mainTrack = sourceBytes;

    const uint32_t silenceDurationMs = clip_metadata.clipEndPosMs - clip_metadata.clipStartPosMs;
    bool introSilence = clip_metadata.clipStartPosMs == 0 ? true : false;
    if (introSilence) {
        return insertIntroSilence(mainTrack, silenceDurationMs);
    }

    std::vector<byteVec> split = splitTrack(mainTrack, clip_metadata.clipStartPosMs,
        clip_metadata.clipEndPosMs, clip_metadata.mainTrackFadeOut, clip_metadata.mainTrackFadeIn);

    return insertSilence(split[0], split[1], silenceDurationMs);
}

byteVec loadAstFile(const std::string& baseTrackName) {
    const std::string path = "/Audiores/Stream/" + baseTrackName + ".ast";
    DVDFileInfo fileInfo{};

    if (!DVDOpen(path.c_str(), &fileInfo)) {
        throw std::runtime_error("Failed to open AST file: " + path);
    }

    byteVec result;

    try {
        if (fileInfo.length <= 0) {
            throw std::runtime_error("AST file is empty: " + path);
        }

        const size_t fileSize = static_cast<size_t>(fileInfo.length);
        const size_t alignedLen = (fileSize + 31) & ~size_t(31);
        byteVec buffer(alignedLen + 31);
        const uintptr_t address = reinterpret_cast<uintptr_t>(buffer.data());
        const uintptr_t alignedAddress = (address + 31) & ~uintptr_t(31);
        const s32 bytesRead = DVDReadPrio(&fileInfo, reinterpret_cast<void*>(alignedAddress),
            static_cast<s32>(alignedLen), 0, 2);

        if (bytesRead < 0 || static_cast<size_t>(bytesRead) < fileSize) {
            throw std::runtime_error("Failed to read AST file: " + path);
        }

        const auto* data = reinterpret_cast<const std::byte*>(alignedAddress);
        result.assign(data, data + fileSize);
    } catch (...) {
        DVDClose(&fileInfo);
        throw;
    }

    DVDClose(&fileInfo);

    mods::log::debug("Successfully read AST file");
    return result;
}

static std::vector<float> resampleAudio(const std::vector<float>& input, uint32_t inputSampleRate, uint32_t inputChannels,
                                        uint32_t outputSampleRate, uint32_t outputChannels) {
    const uint64_t inputFrames = input.size() / inputChannels;
    const long double outputFramesExact = static_cast<long double>(inputFrames) * outputSampleRate / inputSampleRate;
    const uint64_t outputFrames = static_cast<uint64_t>(std::llround(outputFramesExact));

    ma_data_converter_config config = ma_data_converter_config_init(ma_format_f32, ma_format_f32, inputChannels, outputChannels,
        inputSampleRate, outputSampleRate);
    config.resampling.linear.lpfOrder = MA_MAX_FILTER_ORDER;

    ma_data_converter converter{};

    if (ma_data_converter_init(&config, nullptr, &converter) != MA_SUCCESS) {
        throw std::runtime_error("Failed to initialize miniaudio audio converter");
    }

    struct ConverterCleanup {
        ma_data_converter* converter;
        ~ConverterCleanup() { ma_data_converter_uninit(converter, nullptr); }
    } cleanup{ &converter };

    const uint64_t outputLatency = ma_data_converter_get_output_latency(&converter);
    const uint64_t outputCapacityFrames = outputFrames + outputLatency;
    std::vector<float> output(static_cast<size_t>(outputCapacityFrames) * outputChannels);
    
    ma_uint64 framesIn = inputFrames;
    ma_uint64 framesOut = outputCapacityFrames;
    const ma_result result = ma_data_converter_process_pcm_frames(&converter, input.data(), &framesIn, output.data(), &framesOut);
    output.resize(static_cast<size_t>(framesOut) * outputChannels);
    const size_t expectedSamples = static_cast<size_t>(outputFrames) * outputChannels;

    if (output.size() > expectedSamples) {
        output.resize(expectedSamples);
    }

    return output;
}

byteVec clipOp_insertAstClip(const byteVec& sourceBytes, const ClipMetadata& clip_metadata, std::string_view ast_name) {
    byteVec mainTrack = sourceBytes;
    byteVec astBytes = loadAstFile(std::string(ast_name));

    // Get main track format
    const WavLayout mainLayout = parseWav(mainTrack);
    const uint32_t targetSampleRate = mainLayout.sampleRate;
    const uint32_t targetChannels = mainLayout.channels;

    // Decode AST bytes
    Decoder decoder;
    decoder.open(astBytes);
    const uint32_t sampleRate = decoder.sample_rate();
    const uint32_t channels = decoder.channels();
    const uint64_t startFrame = static_cast<uint64_t>(clip_metadata.clipStartPosMs) * sampleRate / 1000;
    const uint64_t endFrame = static_cast<uint64_t>(clip_metadata.clipEndPosMs) * sampleRate / 1000;

    if (endFrame <= startFrame || endFrame > decoder.length_frames()) {
        throw std::runtime_error("Invalid AST clip positions");
    }

    if (!decoder.seek(startFrame)) {
        throw std::runtime_error("Failed to seek to AST clip start");
    }

    const uint64_t framesToRead = endFrame - startFrame;
    if (framesToRead > std::numeric_limits<size_t>::max() / channels) {
        throw std::runtime_error("AST clip too large");
    }

    std::vector<float> samples(static_cast<size_t>(framesToRead) * channels);
    uint64_t framesRead = 0;

    while (framesRead < framesToRead) {
        const size_t sampleOffset = static_cast<size_t>(framesRead) * channels;
        const size_t remainingSamples = samples.size() - sampleOffset;
        const uint32_t count = decoder.read(std::span<float>{samples}.subspan(sampleOffset));
        if (count == 0) {
            throw std::runtime_error("AST decoder ended before clip was fully read");
        }

        framesRead += count;
    }

    // Resample AST audio
    samples = resampleAudio(samples, sampleRate, channels, mainLayout.sampleRate, mainLayout.channels);

    // Translate to WAV bytes
    byteVec astClipWav = samplesToWav(samples, targetSampleRate, targetChannels);

    // Handle fades
    if (clip_metadata.clipFadeInMs > 0) {
        astClipWav = applyFadeIn(astClipWav, 0, clip_metadata.clipFadeInMs);
    }

    if (clip_metadata.clipFadeOutMs > 0) {
        const uint64_t durationMs = getWavDuration(astClipWav);
        if (clip_metadata.clipFadeOutMs > durationMs) {
            throw std::runtime_error("Fade out exceeds clip duration");
        }
        const uint32_t fadeOutStartMs = static_cast<uint32_t>(durationMs - clip_metadata.clipFadeOutMs);
        const uint32_t fadeOutEndMs = static_cast<uint32_t>(durationMs);
        astClipWav = applyFadeOut(astClipWav, fadeOutStartMs, fadeOutEndMs);
    }

    if (clip_metadata.mainTrackFadeIn > 0) {
        mainTrack = applyFadeIn(mainTrack, 0, clip_metadata.mainTrackFadeIn);
    }
    
    if (clip_metadata.mainTrackFadeOut > 0) {
        const uint64_t durationMs = getWavDuration(mainTrack);
        const uint64_t fadeOutEndMs = clip_metadata.newMainTrackEndPosMs > 0 ? clip_metadata.newMainTrackEndPosMs : durationMs;
        if (clip_metadata.mainTrackFadeOut > durationMs) {
            throw std::runtime_error("Fade out exceeds clip duration");
        }
        const uint32_t fadeOutStartMs = static_cast<uint32_t>(fadeOutEndMs - clip_metadata.mainTrackFadeOut);
        mainTrack = applyFadeOut(mainTrack, fadeOutStartMs, static_cast<uint32_t>(fadeOutEndMs));
    }

    mainTrack = shiftWav(mainTrack, clip_metadata.newMainTrackPosMs);

    return overlay(mainTrack, astClipWav, clip_metadata.clipInsertPosMs, clip_metadata.newMainTrackEndPosMs);
}

static void processTrackEditing() {
    mods::log::debug("Processing track edits");
    try {
        const fs::path trimmedFolder = getTrimmedFolder();
        for (const TrackMetadata metadata : TRACK_METADATA) {
            fs::path filePath = trimmedFolder / (std::string(metadata.baseTrackName) + ".wav");
            const std::string fileName = filePath.stem().string();

            // Get the raw bytes of the base WAV that the new track will be created from
            FileBuffer baseWavBuffer = FILE_BUFFER_INIT;
            mods::log::debug("Base track name: {}", metadata.baseTrackName);
            mods::log::debug("File path: {}", filePath.string());
            mods::log::debug("File exists: {}", fs::exists(filePath));
            mods::log::debug("Trimmed folder: {}", trimmedFolder.string());
            AudioHandler::check(svc_file->read_all(mod_ctx, filePath.string().c_str(), &baseWavBuffer), "Reading base WAV track");
            byteVec workingBytes(static_cast<const std::byte*>(baseWavBuffer.data), 
                static_cast<const std::byte*>(baseWavBuffer.data) + baseWavBuffer.size);

            // For each clip operation, edit on a raw byte level. 'workingBytes' should be edited during each
            // operation, and then the output WAV file should be created only once all operations have finished.
            for (const auto clip : metadata.clips) {
                switch (clip.operation) {
                    case Operation::TRIM:
                        mods::log::debug("Trimming track");
                        workingBytes = clipOp_trimTrack(workingBytes, clip);
                        break;

                    case Operation::LOOP_SETUP:
                        mods::log::debug("Looping track");
                        workingBytes = clipOp_loopSetup(workingBytes, clip);
                        break;

                    case Operation::INSERT_AND_CUT:
                        mods::log::debug("Inserting and cutting in track");
                        workingBytes = clipOp_insertAndCut(workingBytes, clip);
                        break;

                    case Operation::CUT:
                        mods::log::debug("Cutting track");
                        workingBytes = clipOp_cut(workingBytes, clip);
                        break;

                    case Operation::INSERT_SILENCE:
                        mods::log::debug("Inserting silence into track");
                        workingBytes = clipOp_insertSilence(workingBytes, clip);
                        break;

                    case Operation::INSERT_AST_CLIP:
                        mods::log::debug("Inserting AST clip into track");
                        workingBytes = clipOp_insertAstClip(workingBytes, clip, metadata.name);
                        break;
                }
            }

            // Handle amplifications


            // Handle overall fades

            // Write resultant WAV file
            const fs::path outputPath = getCarcoDefaultsDir() / (std::string(metadata.name) + ".wav");
            writeWavFile(outputPath, workingBytes);
        }
    } catch (const std::exception& e) {
        mods::log::debug("Failed to process track edits: {}", e.what());
        throw;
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
    // if (result != MOD_OK) {
    //     return MOD_ERROR;
    // }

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