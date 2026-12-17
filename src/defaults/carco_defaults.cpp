#include "carco_defaults.hpp"
#include "config.hpp"
#include "wav_helpers.hpp"
#include <mods/svc/host.h>
#include <fstream>
#include <dr_wav.h>
#include "dolphin/dvd.h"
#include "miniaudio.h"

static std::thread carcoDefaultsThread;
std::atomic<CarcoDefaultsStatus> g_carcoDefaultsStatus{STANDBY};
Folder g_defaultsFolder;
std::string failedMsg;

IMPORT_SERVICE(HostService, svc_host);

namespace fs = std::filesystem;

static fs::path getTrimmedFolder() {
    const char* dataDirPath = nullptr;
    check(svc_host->data_dir(mod_ctx, &dataDirPath), "Getting mod data directory");
    if (dataDirPath == nullptr) {
        throw std::runtime_error("Mod data directory unavailable");
    }

    const fs::path trimmedFolder = fs::path(dataDirPath) / "trimmed";
    fs::create_directories(trimmedFolder);

    return trimmedFolder;
}

static fs::path getCarcoDefaultsDir() {
    const char* dataDirPath = nullptr;
    check(svc_host->data_dir(mod_ctx, &dataDirPath), "Getting mod data directory");
    if (dataDirPath == nullptr) {
        throw std::runtime_error("Mod data directory unavailable");
    }

    const fs::path carcoDefaultsDir = fs::path(dataDirPath) / "carco_defaults";
    fs::create_directories(carcoDefaultsDir);

    return carcoDefaultsDir;
}

const char* g_dataDir = nullptr;

static std::string requiredFileNames[] = {
    "Armogohma", "Blizzeta", "Diababa", "Faron_Light_Spirit", "Faron_Woods",
    "Fyrus", "Ganon", "Ganondorf", "Gerudo_Desert", "Hidden_Village",
    "History_Of_Light_And_Shadow", "Hyrule_Castle", "Hyrule_Castle_Overtaken", "Ilia",
    "Into_The_Twilight", "Kakariko_Village", "Lake_Hylia", "Midna",
    "Midnas_Lament", "Morpheel", "Ook", "Princess_Zelda", "Puppet_Zelda", "Stallord", "Ralis",
};

bool checkBaseTracksFolder(Folder& baseTracksFolder) {
    for (const auto& requiredFileName : requiredFileNames) {
        bool fileFound = std::any_of(
            baseTracksFolder.entries.begin(),
            baseTracksFolder.entries.end(),
            [&requiredFileName](const auto& file) {
                return std::filesystem::path(file.name).stem().string() == requiredFileName;
            }
        );

        if (!fileFound) {
            return false;
        }
    }

    return true;
}

bool checkBaseTrackExists(std::string name, std::string folderpath) {
    for (const auto& entry : fs::directory_iterator(folderpath)) {
        if (!entry.is_regular_file()) continue;

        if (entry.path().stem() == name) {
            return true;
        }
    }

    return false;
}

static std::string carcoDefaultsNames[] = {
    "blizzeta_a", "blizzeta_b", "blizzeta_c", "d_lv09_01",
    "demo04_B", "demo06_01_A", "demo07_01", "demo07_04",
    "demo07_02A", "demo07_02c_03", "demo09_00", "demo11_01", "demo11_02",
    "demo18_02", "demo27-4628", "demo27-5750loop",
    "demo35", "diababa_phase_2", "e_ganon_d01",
    "faron_woods", "fyrus_intro", "fyrus_main",
    "ganon_bgm", "ganon_bgm_portal", "ganondorf",
    "ganondorf_duel", "gerudo_desert", "hidden_village",
    "hyrule_field", "kakariko_village", "lake_hylia",
    "midnas_lament", "morpheel_intro", "morpheel_phase_1",
    "morpheel_phase_2_intro", "morpheel_phase_2", "ook",
    "our_children_taken", "puppet_zelda",
    "stallord_intro_1", "stallord_phase_1", "stallord_intro_2", "stallord_phase_2",
    "ToalVillage_d02", "ToalVillage_d03", "vulnerable",
};

std::vector<fs::path> collectCarcoDefaults() {
    std::vector<fs::path> defaultsPaths{};
    const fs::path defaultsFolder = getCarcoDefaultsDir();

    if (!fs::exists(defaultsFolder) || !fs::is_directory(defaultsFolder)) {
        return defaultsPaths;
    }

    for (const auto& file : fs::directory_iterator(defaultsFolder)) {
        if (!file.is_regular_file()) {
            continue;
        }

        const std::string fileName = file.path().stem().string();

        for (const TrackMetadata metadata : TRACK_METADATA) {
            if (fileName == metadata.name) defaultsPaths.emplace_back(file.path());
        }
    }

    return defaultsPaths;
}

bool checkCarcoDefaultsExist(ModContext*, void*) {
    std::vector<fs::path> defaultsPaths = collectCarcoDefaults();
    return defaultsPaths.empty() ? true : false;
}

static byteVec createTrimmedWav(Z2DxTrackFile& track, uint32_t targetDurationMs) {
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
    const uint64_t framesToKeep = (std::min)(targetFrames, totalFrames - startFrame);
    if (framesToKeep == 0 || framesToKeep > (std::numeric_limits<size_t>::max)() / channels) {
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

    mods::log::debug("Wrote WAV file: {}", outputPath.string());
}

static std::vector<Z2DxTrackFile> baseAudioFiles;

static void createTrimmedBaseFiles(const fs::path& trimmedFolder) {
    mods::log::debug("Beginning base trimming logic");
    try {        
        // fs::create_directories(trimmedFolder);

        for (auto& track : baseAudioFiles) {
            mods::log::debug("Trimming base: {}", track.name);
            const auto metadata = std::find_if(
                std::begin(BASE_TRACK_METADATA),
                std::end(BASE_TRACK_METADATA),
                [&](const BaseTrackMetadata& entry) {
                    return entry.name == fs::path(track.name).stem().string();
                }
            );

            if (metadata == std::end(BASE_TRACK_METADATA)) {
                mods::log::debug("No metadata for {}", track.name);
                continue;
            }


            // Skip files that have already been created
            const fs::path checkPath = trimmedFolder / track.name;
            mods::log::debug("Checking if {} already exists", checkPath.string());
            if (fs::is_regular_file(checkPath)) {
                mods::log::debug("Skipping file: {}", checkPath.string());
                continue;
            }

            const fs::path outputPath = trimmedFolder / (fs::path(track.name).stem().string() + ".wav");
            auto wavBytes = createTrimmedWav(track, metadata->targetDurationMs);
            writeWavFile(outputPath, wavBytes);
        }
    } catch (const std::exception& e) {
        mods::log::debug("{}", e.what());
        g_carcoDefaultsStatus.store(FAILED);
        return;
    }

    mods::log::debug("Created all base tracks");
    g_carcoDefaultsStatus.store(BEGIN_PROCESSING_EDITS);
}

uint32_t checkOpDuration(uint32_t clipDuration, uint32_t operationMs, std::string type) {
    if (operationMs > clipDuration) {
        mods::log::debug("Operation duration: {}", operationMs);
        throw std::runtime_error("Attempted operation is longer than clip duration: " + type);
    }

    return operationMs;
}

uint32_t getWavDuration(const byteVec& sourceBytes) {
    WavLayout source = parseWav(sourceBytes);
    const uint64_t totalFrames = source.dataSize / source.blockAlign;
    return static_cast<uint32_t>(totalFrames * 1000 / source.sampleRate);
}

byteVec checkFades(const byteVec& sourceBytes, const uint32_t fadeInMs, const uint32_t fadeOutMs) {
    if (fadeInMs <= 0 && fadeOutMs <= 0) {
        return sourceBytes;
    }

    byteVec result = sourceBytes;

    // Fade-in
    if (fadeInMs > 0) {
        const WavLayout wav = parseWav(result);
        // const uint64_t totalFrames = wav.dataSize / wav.blockAlign;
        const uint64_t fadeFrames = static_cast<uint64_t>(fadeInMs) * wav.sampleRate / 1000;
        // applyFadeFrames(getWavDuration(sourceBytes), fadeInMs, "Fade-In");
        result = applyFadeFrames(result, 0, fadeFrames, true);
    }

    // Fade-out
    if (fadeOutMs > 0) {
        const WavLayout wav = parseWav(result);
        const uint64_t totalFrames = wav.dataSize / wav.blockAlign;
        const uint64_t fadeFrames = static_cast<uint64_t>(fadeOutMs) * wav.sampleRate / 1000;
        result = applyFadeFrames(result, totalFrames - fadeFrames, totalFrames, false);
        // const uint32_t durationMs = checkOpDuration(getWavDuration(result), fadeOutMs, "Fade-Out");
        // result = applyFadeOut(result, durationMs - fadeOutMs, durationMs);
    }

    return result;
}

byteVec clipOp_trimTrack(const byteVec& sourceBytes, const ClipMetadata& clip_metadata) {
    return checkFades(trimWavBytes(sourceBytes, clip_metadata.clipStartPosMs, clip_metadata.clipEndPosMs), 
        clip_metadata.clipFadeInMs, clip_metadata.clipFadeOutMs);
}

byteVec clipOp_loopSetup(const byteVec& sourceBytes, const ClipMetadata& clip_metadata) {
    byteVec mainTrack = sourceBytes;
    if (clip_metadata.newMainTrackEndPosMs > 0) {
        mainTrack = trimWavBytes(sourceBytes, 0, clip_metadata.newMainTrackEndPosMs);
    }
    return overlay(checkFades(mainTrack, clip_metadata.mainTrackFadeIn, clip_metadata.mainTrackFadeOut),
        clipOp_trimTrack(sourceBytes, clip_metadata), clip_metadata.clipInsertPosMs);
}

byteVec clipOp_insertAndCut(const byteVec& sourceBytes, const ClipMetadata& clip_metadata) {
    // Trim main track to either new end pos or just "trim" entire track
    byteVec mainTrack = trimWavBytes(sourceBytes, 0, clip_metadata.newMainTrackEndPosMs > 0 ?
        clip_metadata.newMainTrackEndPosMs : getWavDuration(sourceBytes));

    return overlay(checkFades(mainTrack, clip_metadata.mainTrackFadeIn, clip_metadata.mainTrackFadeOut),
        clipOp_trimTrack(sourceBytes, clip_metadata), clip_metadata.clipInsertPosMs);
}

std::vector<byteVec> splitTrack(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs, uint32_t fadeOut, uint32_t fadeIn) {
    byteVec preSegment = trimWavBytes(sourceBytes, 0, startMs);
    byteVec postSegment = trimWavBytes(sourceBytes, startMs, static_cast<uint32_t>(getWavDuration(sourceBytes)));

    // Check pre-segment fade-out
    if (fadeOut > 0) {
        const uint32_t preDuration = getWavDuration(preSegment);
        checkOpDuration(getWavDuration(preSegment), fadeOut, "Pre-segment FadeOut");
        preSegment = applyFadeOut(preSegment, preDuration - fadeOut, preDuration);
    }

    // Check post-segment fade-in
    if (fadeIn > 0) {
        postSegment = applyFadeIn(postSegment, 0,
            checkOpDuration(getWavDuration(postSegment), fadeIn, "Post-segment FadeIn"));
    }

    return {preSegment, postSegment};
}

byteVec clipOp_cut(const byteVec& sourceBytes, const ClipMetadata& clip_metadata) {
    byteVec preCutSegment = trimWavBytes(sourceBytes, 0, clip_metadata.clipStartPosMs);
    byteVec postCutSegment = trimWavBytes(sourceBytes, clip_metadata.clipEndPosMs, getWavDuration(sourceBytes));
    preCutSegment = checkFades(preCutSegment, 0, clip_metadata.mainTrackFadeOut);
    postCutSegment = checkFades(postCutSegment, clip_metadata.mainTrackFadeIn, 0);
    return concatenateWavBytes(preCutSegment, postCutSegment);
}

byteVec clipOp_insertSilence(const byteVec& sourceBytes, const ClipMetadata& clip_metadata) {
    // Check for intro silence
    const uint32_t silenceDurationMs = clip_metadata.clipEndPosMs - clip_metadata.clipStartPosMs;
    if (clip_metadata.clipStartPosMs == 0) {
        return insertIntroSilence(sourceBytes, silenceDurationMs);
    }

    // Insert silence between two segments
    std::vector<byteVec> split = splitTrack(sourceBytes, clip_metadata.clipStartPosMs,
        clip_metadata.clipEndPosMs, clip_metadata.mainTrackFadeOut, clip_metadata.mainTrackFadeIn);

    return insertSilence(split[0], split[1], silenceDurationMs);
}

std::string requestedAstPath;
DVDFileInfo astFileInfo{};
byteVec requestedAstBytes;

byteVec loadAstFile(const std::string& baseTrackName) {
    requestedAstPath = "/Audiores/Stream/" + baseTrackName + ".ast";

    g_carcoDefaultsStatus.store(REQUEST_AST_OPEN);
    while (g_carcoDefaultsStatus.load() == REQUEST_AST_OPEN) {
        std::this_thread::yield();
    }

    if (g_carcoDefaultsStatus.load() == FAILED) {
        g_carcoDefaultsStatus.store(STANDBY);
        return requestedAstBytes;
    }

    if (astFileInfo.length <= 0) {
        throw std::runtime_error("AST file is empty: " + requestedAstPath);
    }

    g_carcoDefaultsStatus.store(REQUEST_AST_READ);
    while (g_carcoDefaultsStatus.load() == REQUEST_AST_READ) {
        std::this_thread::yield();
    }

    if (g_carcoDefaultsStatus.load() == FAILED) {
        g_carcoDefaultsStatus.store(STANDBY);
        return requestedAstBytes;
    }

    mods::log::debug("Successfully read AST file");
    return requestedAstBytes;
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
    ma_data_converter_process_pcm_frames(&converter, input.data(), &framesIn, output.data(), &framesOut);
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
    g_carcoDefaultsStatus.store(AST_LOAD_SUCCESS);

    // Get main track format
    const WavLayout mainLayout = parseWav(mainTrack);
    const uint32_t targetSampleRate = mainLayout.sampleRate;
    const uint32_t targetChannels = mainLayout.channels;

    // Decode AST bytes
    Z2DxDecoder decoder;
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
    if (framesToRead > (std::numeric_limits<size_t>::max)() / channels) {
        throw std::runtime_error("AST clip too large");
    }

    std::vector<float> samples(static_cast<size_t>(framesToRead) * channels);
    uint64_t framesRead = 0;

    while (framesRead < framesToRead) {
        const size_t sampleOffset = static_cast<size_t>(framesRead) * channels;
        const uint32_t count = decoder.read(std::span<float>{samples}.subspan(sampleOffset));
        if (count == 0) {
            throw std::runtime_error("AST decoder ended before clip was fully read");
        }

        framesRead += count;
    }

    // Resample AST audio
    samples = resampleAudio(samples, sampleRate, channels, mainLayout.sampleRate, mainLayout.channels);

    // Translate to WAV bytes
    byteVec astClipWavBytes = samplesToWav(samples, targetSampleRate, targetChannels);

    // Handle AST clip fades
    astClipWavBytes = checkFades(astClipWavBytes, clip_metadata.clipFadeInMs, clip_metadata.clipFadeOutMs);

    /*
        If newMainTrackStartPosMs is > 0, that means the main track starts after
        the ast clip begins. Therefore, the main track should be overlaid on the
        ast clip, not the other way around as is usually the case with other
        overlays.

        However, the main track's end position needs to be determined prior to
        applying its fade-out. If the fade-out were applied before, the fade could
        be cut out when the main track is trimmed down to a shorter duration.
    */
    if (clip_metadata.newMainTrackEndPosMs > 0) {
        mainTrack = trimWavBytes(mainTrack, 0, clip_metadata.newMainTrackEndPosMs);
    }

    mainTrack = checkFades(mainTrack, clip_metadata.mainTrackFadeIn, clip_metadata.mainTrackFadeOut);

    if (clip_metadata.newMainTrackStartPosMs > 0) {
        return overlay(astClipWavBytes, mainTrack, clip_metadata.newMainTrackStartPosMs);
    } else {
        return overlay(mainTrack, astClipWavBytes, clip_metadata.clipInsertPosMs);
    }
}

byteVec clipOp_amplify(const byteVec& sourceBytes, const Amplifications& amp_metadata) {
    // byteVec result = sourceBytes;

    if (amp_metadata.rise > 0) {
        return amplifyWav(sourceBytes, 0, amp_metadata.amplifyStartPosMs,
            amp_metadata.riseEndPosMs, true, false);
    }
    
    // if (amp_metadata.amplifyAmnt > 0) {
        return amplifyWav(sourceBytes, amp_metadata.amplifyAmnt, amp_metadata.amplifyStartPosMs,
            amp_metadata.amplifyEndPosMs, false, amp_metadata.amplifyAll);
    // }

    // return result;
}

std::string requestFilePath;
FileBuffer requestBuffer;

static bool processTrackEditing(const fs::path& trimmedFolder, const fs::path& defaultsFolder) {
    mods::log::debug("Processing track edits");
    try {
        for (const TrackMetadata metadata : TRACK_METADATA) {
            requestFilePath = "";
            requestBuffer = FILE_BUFFER_INIT;
            const fs::path outputPath = defaultsFolder / (std::string(metadata.name) + ".wav");

            // Skip if Carco Default has already been created
            if (fs::is_regular_file(outputPath)) {
                mods::log::debug("Carco Default already created: {}", outputPath.string());
                continue;
            }

            fs::path filePath = trimmedFolder / (std::string(metadata.baseTrackName) + ".wav");
            // const std::string fileName = filePath.stem().string();

            requestFilePath = filePath.string();
            g_carcoDefaultsStatus.store(REQUEST_READ);
            while (g_carcoDefaultsStatus.load() == REQUEST_READ) {
                // Wait on main thread to finish file read
                std::this_thread::yield();
            }

            if (g_carcoDefaultsStatus.load() == FAILED) {
                g_carcoDefaultsStatus.store(STANDBY);
                return false;
            }

            byteVec workingBytes(static_cast<const std::byte*>(requestBuffer.data), 
                static_cast<const std::byte*>(requestBuffer.data) + requestBuffer.size);
            g_carcoDefaultsStatus.store(REQUEST_FULFILLED);
            requestBuffer = FILE_BUFFER_INIT;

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
            for (const auto amplification : metadata.amplifications) {
                workingBytes = clipOp_amplify(workingBytes, amplification);
            }

            // Handle Volume envelopes
            for (const auto& envelope : metadata.volumeEnvelopes) {
                workingBytes = applyVolumeEnvelope(workingBytes, envelope.points);
            }

            // Handle overall fades
            workingBytes = checkFades(workingBytes, metadata.trackFadeInMs, metadata.trackFadeOutMs);

            // Write resultant WAV file
            writeWavFile(outputPath, workingBytes);
        }
    } catch (const std::exception& e) {
        // failedMsg = std::string(e.what());
        g_carcoDefaultsStatus.store(FAILED);
        return false;
    }

    mods::log::debug("Successfully created Carco Defaults");
    g_carcoDefaultsStatus.store(FINISHED);
    return true;
}

void collectBases() {
    // Collect all base audio files
    FileStreamHandle file{};
    for (const auto& track : Z2DxGetBaseTracksFolder().entries) {
        requestFilePath = track.location;
        // g_carcoDefaultsStatus.store(REQUEST_OPEN);
        // while (g_carcoDefaultsStatus.load() == REQUEST_OPEN) {
        //     std::this_thread::yield();
        // }

        // if (g_carcoDefaultsStatus.load() == FAILED) {
        //     g_carcoDefaultsStatus.store(STANDBY);
        //     return;
        // }

        // mods::log::debug("Adding base audio file to vector");
        // baseAudioFiles.emplace_back();
        // auto& trackData = baseAudioFiles.back();
        // g_carcoDefaultsStatus.store(REQUEST_READ);
        // while (g_carcoDefaultsStatus.load() == REQUEST_READ) {
        //     std::this_thread::yield();
        // }

        // if (g_carcoDefaultsStatus.load() == FAILED) {
        //     g_carcoDefaultsStatus.store(STANDBY);
        //     return;
        // }

        // trackData.bytes = requestBuffer;
        // requestBuffer = FILE_BUFFER_INIT;
        // g_carcoDefaultsStatus.store(REQUEST_FULFILLED);

        // trackData.name = track.name;
        // trackData.location = track.location;
        // trackData.decoder.open({
        //     static_cast<const std::byte*>(trackData.bytes.data),
        //     trackData.bytes.size
        // });

        // // Find first audible ms pos
        // trackData.firstAudibleMs = findFirstAudibleMs(trackData.decoder);
        // trackData.decoder.seek(0);

        if (svc_file->open(mod_ctx, track.location.c_str(), FILE_OPEN_READ, &file) != MOD_OK) {
            return;
        }

        baseAudioFiles.emplace_back();
        auto& trackData = baseAudioFiles.back();
        svc_file->read_all(mod_ctx, track.location.c_str(), &trackData.bytes);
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

    g_carcoDefaultsStatus.store(BEGIN_BASES_TRIM);
}

void prepareCarcoDefaults() {
    if (svc_host->data_dir(mod_ctx, &g_dataDir) != MOD_OK) {
        throw std::runtime_error("Could not get data directory");
    }

    baseAudioFiles.clear();

    g_carcoDefaultsStatus.store(COLLECT_BASES);
}

uint32_t findFirstAudibleMs(Z2DxDecoder& decoder) {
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

void setCarcoDefaults(ModContext*, void*) {
    // Collect any files usable for Carco Defaults mode
    std::vector<fs::path> carcoDefaultsPaths = collectCarcoDefaults();
    if (carcoDefaultsPaths.empty()) return;

    // Gather filePath, name, and loop start pos for each default
    for (const TrackMetadata metadata : TRACK_METADATA) {
        const std::string_view& name = metadata.name;
        auto iter = std::find_if(
            carcoDefaultsPaths.begin(),
            carcoDefaultsPaths.end(),
            [&name](const fs::path& defaultPath) {
                return defaultPath.stem().string() == name;
            }
        );

        auto trackMetadata = std::find_if(
            std::begin(TRACK_METADATA),
            std::end(TRACK_METADATA),
            [&name](const TrackMetadata& metadata) {
                return metadata.name == name;
            }
        );

        fs::path filePath;
        int64_t trackType;
        int64_t trackID;
        uint32_t loopStartPosMs;

        if (iter != carcoDefaultsPaths.end() && trackMetadata != std::end(TRACK_METADATA)) {
            filePath = *iter;
            trackType = trackMetadata->trackType;
            trackID = trackMetadata->trackID;
            loopStartPosMs = trackMetadata->loopStartPosMs;
        } else {
            continue;
        }

        const auto setConfigs = [&](int64_t type, int64_t id) {
            TrackConfig& trackConfig = Z2DxGetTrackConfig(type, id);
            trackConfig.getFilepath().set(filePath.string());
            trackConfig.getLoopStartPosMs().set(loopStartPosMs);
            trackConfig.getShouldLoop().set(loopStartPosMs != 0);
            trackConfig.getPlayOriginal().set(false);
            trackConfig.getVolume().set(trackMetadata->defaultVolume);
            trackConfig.getFadeOutDurationMs().set(trackMetadata->trackConfigFadeOutMs);
        };

        if (name == "vulnerable") {
            setConfigs(TrackType::TRACK_Boss, BOSS_DIABABA_VULN);
            setConfigs(TrackType::TRACK_Boss, BOSS_FYRUS_VULN);
            setConfigs(TrackType::TRACK_Boss, BOSS_MORPHEEL_VULN);
            setConfigs(TrackType::TRACK_Boss, BOSS_STALLORD_VULN);
            setConfigs(TrackType::TRACK_Boss, BOSS_ARMOGOHMA_VULN);
            setConfigs(TrackType::TRACK_Boss, BOSS_ARGOROK_VULN);
        } else {
            setConfigs(trackType, trackID);
        }

        // TrackConfig& trackConfig = Z2DxGetTrackConfig(trackType, trackID);
        // mods::log::debug("Setting track cvars for: {}", std::string(trackMetadata->name));
        // trackConfig.getFilepath().set(filePath.string());
        // trackConfig.getLoopStartPosMs().set(loopStartPosMs);
        // trackConfig.getShouldLoop().set(loopStartPosMs != 0);
        // trackConfig.getPlayOriginal().set(false);
        // trackConfig.getVolume().set(trackMetadata->defaultVolume);
    }
}

void startCollectBaseFilesThread() {
    carcoDefaultsThread = std::thread([]() {
        collectBases();
    });
}

void startTrimBasesThread() {
    const fs::path trimmedFolder = getTrimmedFolder();
    carcoDefaultsThread = std::thread([trimmedFolder]() {
        createTrimmedBaseFiles(trimmedFolder);
    });
}

void startEditProcessingThread() {
    const fs::path trimmedFolder = getTrimmedFolder();
    const fs::path defaultsFolder = getCarcoDefaultsDir();
    carcoDefaultsThread = std::thread([trimmedFolder, defaultsFolder]() {
        processTrackEditing(trimmedFolder, defaultsFolder);
    });
}

void Z2DxCarcoDefaultsCallback() {
    switch (g_carcoDefaultsStatus.load()) {
        case COLLECT_BASES:
            if (carcoDefaultsThread.joinable()) {
                carcoDefaultsThread.join();
            }

            g_carcoDefaultsStatus.store(COLLECTING_BASES);
            startCollectBaseFilesThread();
            break;

        case BEGIN_BASES_TRIM:
            if (carcoDefaultsThread.joinable()) {
                carcoDefaultsThread.join();
            }

            g_carcoDefaultsStatus.store(TRIMMING_BASES);
            startTrimBasesThread();
            break;

        case BEGIN_PROCESSING_EDITS:
            if (carcoDefaultsThread.joinable()) {
                carcoDefaultsThread.join();
            }

            g_carcoDefaultsStatus.store(WORK_THREAD);
            startEditProcessingThread();
            break;

        case REQUEST_OPEN: {
            FileStreamHandle file{};
            if (svc_file->open(mod_ctx, requestFilePath.c_str(), FILE_OPEN_READ, &file) != MOD_OK) {
                mods::log::debug("Could not open file: {}", requestFilePath);
                g_carcoDefaultsStatus.store(FAILED);
                break;
            }

            g_carcoDefaultsStatus.store(COLLECTING_BASES);
            break;
        }

        /*
            This status means the edits thread neads svc_file to read bytes into a buffer.
            svc_file needs to be in the main thread only, so send bytes into a
            variable accessible by both threads
        */
        case REQUEST_READ: {
            // if (requestBuffer.data != nullptr) {
            //     svc_file->free(mod_ctx, &requestBuffer);
            // }

            FileStreamHandle file{};
            if (svc_file->open(mod_ctx, requestFilePath.c_str(), FILE_OPEN_READ, &file) != MOD_OK) {
                mods::log::debug("Could not open file: {}", requestFilePath);
                g_carcoDefaultsStatus.store(FAILED);
                break;
            }

            check(svc_file->read_all(mod_ctx, requestFilePath.c_str(), &requestBuffer), "Reading requested file");
            g_carcoDefaultsStatus.store(WORK_THREAD);
            break;
        }

        case REQUEST_FULFILLED:
            svc_file->free(mod_ctx, &requestBuffer);
            requestFilePath = "";
            g_carcoDefaultsStatus.store(WORK_THREAD);
            break;

        // Edits thread can request an ast file to be opened using DVDOpen
        case REQUEST_AST_OPEN:
            DVDClose(&astFileInfo);

            if (!DVDOpen(requestedAstPath.c_str(), &astFileInfo)) {
                g_carcoDefaultsStatus.store(FAILED);
                throw std::runtime_error("Failed to open AST file: " + requestedAstPath);
            }

            g_carcoDefaultsStatus.store(WORK_THREAD);
            break;

        // Edits thread can request AST file to be read into byteVec variable
        case REQUEST_AST_READ: {
            const size_t fileSize = static_cast<size_t>(astFileInfo.length);
            const size_t alignedLen = (fileSize + 31) & ~size_t(31);
            byteVec buffer(alignedLen + 31);
            const uintptr_t address = reinterpret_cast<uintptr_t>(buffer.data());
            const uintptr_t alignedAddress = (address + 31) & ~uintptr_t(31);
            const s32 bytesRead = DVDReadPrio(&astFileInfo, reinterpret_cast<void*>(alignedAddress),
                static_cast<s32>(alignedLen), 0, 2);
            if (bytesRead < 0 || static_cast<size_t>(bytesRead) < fileSize) {
                g_carcoDefaultsStatus.store(FAILED);
                throw std::runtime_error("Main thread failed to read requested AST file: " + requestedAstPath);
            }

            const auto* data = reinterpret_cast<const std::byte*>(alignedAddress);
            requestedAstBytes.assign(data, data + fileSize);

            DVDClose(&astFileInfo);

            g_carcoDefaultsStatus.store(WORK_THREAD);
            break;
        }

        case AST_LOAD_SUCCESS:
            requestedAstPath = "";
            requestedAstBytes.clear();
            g_carcoDefaultsStatus.store(WORK_THREAD);
            break;

        case FINISHED:
            if (carcoDefaultsThread.joinable()) {
                carcoDefaultsThread.join();
            }

            g_carcoDefaultsStatus.store(STANDBY);
            break;

        case STANDBY:
        case COLLECTING_BASES:
        case TRIMMING_BASES:
        case WORK_THREAD:
        default:
            break;

        case FAILED:
            // printf(failedMsg.c_str());
            // failedMsg = "";
            break;
    }
}