#include "wav_helpers.hpp"

static uint16_t readU16LE(const byteVec& bytes, size_t offset) {
    if (offset + 2 > bytes.size()) {
        throw std::runtime_error("Unexpected WAV header end");
    }

    return static_cast<uint16_t>(std::to_integer<uint8_t>(bytes[offset])) |
        (static_cast<uint16_t>(std::to_integer<uint8_t>(bytes[offset + 1])) << 8);
}

static uint32_t readU32LE(const byteVec& bytes, size_t offset) {
    if (offset + 4 > bytes.size()) {
        throw std::runtime_error("Unexpected WAV header end");
    }

    return static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[offset])) |
        (static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[offset + 1])) << 8) |
        (static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[offset + 2])) << 16) |
        (static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[offset + 3])) << 24);
}

static void writeU16LE(byteVec& bytes, size_t offset, uint32_t value) {
    if (offset + 2 > bytes.size()) {
        throw std::runtime_error("Invalid WAV header offset");
    }

    for (unsigned i = 0; i < 2; i++) {
        bytes[offset + i] = static_cast<std::byte>((value >> (i * 8)) & 0xFF);
    }
}

static void writeU32LE(byteVec& bytes, size_t offset, uint32_t value) {
    if (offset + 4 > bytes.size()) {
        throw std::runtime_error("Invalid WAV header offset");
    }

    for (unsigned i = 0; i < 4; i++) {
        bytes[offset + i] = static_cast<std::byte>((value >> (i * 8)) & 0xFF);
    }
}

uint64_t convertMsToFrame(uint32_t pos, uint32_t sample_rate) {
    return static_cast<uint64_t>(pos) * sample_rate / 1000;
}

static WavLayout parseWav(const byteVec& bytes) {
    if (bytes.size() < 12 || std::memcmp(bytes.data(), "RIFF", 4) != 0 ||
        std::memcmp(bytes.data() + 8, "WAVE", 4) != 0) {
        throw std::runtime_error("Not RIFF/WAVE file");
    }

    WavLayout layout{};
    bool foundFmt = false;
    bool foundData = false;
    size_t offset = 12;

    while (offset + 8 <= bytes.size()) {
        const uint32_t chunkSize = readU32LE(bytes, offset + 4);
        const size_t chunkData = offset + 8;
        if (chunkSize > bytes.size() - chunkData) {
            throw std::runtime_error("Invalid WAV chunk size");
        }

        if (std::memcmp(bytes.data() + offset, "fmt ", 4) == 0) {
            if (chunkSize < 16) {
                throw std::runtime_error("Invalid WAV fmt chunk");
            }

            layout.formatTag = readU16LE(bytes, chunkData);
            layout.channels = readU16LE(bytes, chunkData + 2);
            layout.sampleRate = readU32LE(bytes, chunkData + 4);
            layout.blockAlign = readU16LE(bytes, chunkData + 12);
            layout.bitsPerSample = readU16LE(bytes, chunkData + 14);

            if (layout.formatTag != 3) {
                throw std::runtime_error("Unsupported WAV encoding");
            }

            if (layout.channels == 0 || layout.sampleRate == 0 || layout.bitsPerSample == 0 ||
                layout.bitsPerSample % 8 != 0 || layout.blockAlign == 0) {
                throw std::runtime_error("Invalid WAV audio format");
            }

            foundFmt = true;
        } else if (std::memcmp(bytes.data() + offset, "data", 4) == 0) {
            layout.dataOffset = chunkData;
            layout.dataSize = chunkSize;
            foundData = true;
        }

        const size_t paddedChunkSize = static_cast<size_t>(chunkSize) + (chunkSize & 1u);

        if (paddedChunkSize > bytes.size() - chunkData) {
            break;
        }

        offset = chunkData + paddedChunkSize;
    }

    if (!foundFmt || !foundData) {
        throw std::runtime_error("WAV is missing fmt or data chunk");
    }

    const uint32_t expectedBlockAlign = static_cast<uint32_t>(layout.channels) * (layout.bitsPerSample / 8);
    if (layout.blockAlign != expectedBlockAlign || layout.dataSize % layout.blockAlign != 0) {
        throw std::runtime_error("Unsupported or invalid WAV frame layout");
    }

    return layout;
}

void checkFormat(const WavLayout& wav) {
    if (wav.formatTag != 3 || wav.bitsPerSample != 32) {
        throw std::runtime_error("Only 32-bit floating-point WAVs supported");
    }
}

void checkFormat(const WavLayout& first, const WavLayout& second) {
    if (first.formatTag != 3 || second.formatTag != 3 ||
        first.bitsPerSample != 32 || second.bitsPerSample != 32) {
        throw std::runtime_error("Concatenate requires 32-bit floating-point WAVs");
    }

    if (first.sampleRate != second.sampleRate || first.channels != second.channels ||
        first.blockAlign != second.blockAlign) {
        throw std::runtime_error("Concatenate clip formats do not match");
    }
}

void updateWavSize(byteVec& bytes, size_t dataOffset, uint64_t newDataSize, uint64_t newRiffSize) {
    if (newDataSize > UINT32_MAX || newRiffSize > UINT32_MAX) {
        throw std::runtime_error("New WAV exceeds supported size");
    }

    writeU32LE(bytes, dataOffset, static_cast<uint32_t>(newDataSize));
    writeU32LE(bytes, 4, static_cast<uint32_t>(newRiffSize));
}

static byteVec trimWavBytes(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs) {
    const WavLayout wav = parseWav(sourceBytes);
    checkFormat(wav);

    if (endMs <= startMs) {
        throw std::runtime_error("Trim end must greater than trim start");
    }

    const uint64_t totalFrames = wav.dataSize / wav.blockAlign;
    const uint64_t startFrame = convertMsToFrame(startMs, wav.sampleRate);
    const uint64_t endFrame = convertMsToFrame(endMs, wav.sampleRate);

    if (startFrame >= endFrame || endFrame > totalFrames) {
        throw std::runtime_error("Trim range outside WAV duration");
    }

    const uint64_t startOffset64 = startFrame * wav.blockAlign;
    const uint64_t endOffset64 = endFrame * wav.blockAlign;
    const size_t startOffset = static_cast<size_t>(startOffset64);
    const size_t trimmedSize = static_cast<size_t>(endOffset64 - startOffset64);

    byteVec result(sourceBytes.begin(), sourceBytes.begin() + wav.dataOffset);
    result.insert(result.end(), sourceBytes.begin() + wav.dataOffset + startOffset,
        sourceBytes.begin() + wav.dataOffset + startOffset + trimmedSize);

    updateWavSize(result, wav.dataOffset - 4, trimmedSize, result.size() - 8);

    return result;
}

static byteVec applyByteFade(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs, bool fadeIn) {
    const WavLayout wav = parseWav(sourceBytes);
    checkFormat(wav);

    if (endMs <= startMs) {
        throw std::runtime_error("Fade end must greater than fade start");
    }

    const uint64_t totalFrames = wav.dataSize / wav.blockAlign;
    const uint64_t startFrame = static_cast<uint64_t>(startMs) * wav.sampleRate / 1000;
    const uint64_t endFrame = static_cast<uint64_t>(endMs) * wav.sampleRate / 1000;

    if (startFrame >= endFrame || endFrame > totalFrames) {
        throw std::runtime_error("Fade range outside WAV duration");
    }

    byteVec result = sourceBytes;
    const uint32_t channels = wav.blockAlign / sizeof(float);
    const uint64_t fadeFrames = endFrame - startFrame;

    for (uint64_t frame = startFrame; frame < endFrame; ++frame) {
        const uint64_t fadePosition = frame - startFrame;
        const float progress = fadeFrames <= 1 ? 0.0f : static_cast<float>(fadePosition) / static_cast<float>(fadeFrames - 1);
        const float volume = fadeIn ? progress : 1.0f - progress;

        for (uint32_t channel = 0; channel < channels; ++channel) {
            const uint64_t sampleOffset = wav.dataOffset + frame * wav.blockAlign + channel * sizeof(float);
            float sample;
            std::memcpy(&sample, result.data() + sampleOffset, sizeof(float));

            sample *= volume;

            std::memcpy(result.data() + sampleOffset, &sample, sizeof(float));
        }
    }

    return result;
}

static byteVec overlay(const byteVec& baseBytes, const byteVec& clipBytes, uint32_t insertPosMs) {
    const WavLayout baseTrack = parseWav(baseBytes);
    const WavLayout clip = parseWav(clipBytes);
    checkFormat(baseTrack, clip);

    const uint64_t baseTrackFrames = baseTrack.dataSize / baseTrack.blockAlign;
    const uint64_t clipFrames = clip.dataSize / clip.blockAlign;
    const uint64_t insertPosFrame = convertMsToFrame(insertPosMs, baseTrack.sampleRate);

    if (clipFrames > UINT64_MAX - insertPosFrame) {
        throw std::runtime_error("Clip position exceeds supported range");
    }

    const uint64_t requiredFrames = insertPosFrame + clipFrames;
    const uint64_t resultFrames = std::max(baseTrackFrames, requiredFrames);

    byteVec result = baseBytes;

    // i.e. if inserting the clip extends beyond the original base track end
    if (resultFrames > baseTrackFrames) {
        const uint64_t additionalFrames = resultFrames - baseTrackFrames;
        const uint64_t additionalBytes = additionalFrames * baseTrack.blockAlign;

        if (additionalBytes > SIZE_MAX - result.size()) {
            throw std::runtime_error("Extended WAV exceeds supported size");
        }

        const size_t dataEnd = baseTrack.dataOffset + baseTrack.dataSize;
        result.insert(result.begin() + dataEnd, static_cast<size_t>(additionalBytes), std::byte{0});

        updateWavSize(result, baseTrack.dataOffset - 4,
            resultFrames * baseTrack.blockAlign, result.size() + additionalBytes - 8);
    }

    const uint32_t channels = baseTrack.blockAlign / sizeof(float);

    for (uint64_t frame = 0; frame < clipFrames; ++frame) {
        for (uint32_t channel = 0; channel < channels; ++channel) {
            const uint64_t baseTrackOffset = baseTrack.dataOffset +
                (insertPosFrame + frame) * baseTrack.blockAlign + channel * sizeof(float);
            const uint64_t clipOffset = clip.dataOffset +
                frame * clip.blockAlign + channel * sizeof(float);

            float baseTrackSample;
            float clipSample;

            std::memcpy(&baseTrackSample, result.data() + baseTrackOffset, sizeof(float));
            std::memcpy(&clipSample, clipBytes.data() + clipOffset, sizeof(float));

            baseTrackSample = std::clamp(baseTrackSample + clipSample, -1.0f, 1.0f);

            std::memcpy(result.data() + baseTrackOffset, &baseTrackSample, sizeof(float));
        }
    }

    return result;
}

static byteVec concatenateWavBytes(const byteVec& firstBytes, const byteVec& secondBytes) {
    const WavLayout first = parseWav(firstBytes);
    const WavLayout second = parseWav(secondBytes);
    checkFormat(first, second);

    byteVec result = firstBytes;
    result.resize(first.dataOffset + first.dataSize);
    result.insert(result.end(), secondBytes.begin() + second.dataOffset,
        secondBytes.begin() + second.dataOffset + second.dataSize);

    updateWavSize(result, first.dataOffset - 4,
        static_cast<uint64_t>(first.dataSize) + second.dataSize, result.size() - 8);

    return result;
}

// 
static byteVec insertIntroSilence(const byteVec& sourceBytes, uint32_t silenceDurationMs) {
    const WavLayout wav = parseWav(sourceBytes);
    checkFormat(wav);

    const uint64_t silenceFrames = convertMsToFrame(silenceDurationMs, wav.sampleRate);
    const uint64_t silenceBytes = silenceFrames * wav.blockAlign;
    const uint64_t newDataSize = static_cast<uint64_t>(wav.dataSize) + silenceBytes;
    if (silenceBytes > SIZE_MAX - sourceBytes.size()) {
        throw std::runtime_error("WAV exceeds supported size");
    }

    byteVec result = sourceBytes;
    result.insert(result.begin() + wav.dataOffset, static_cast<size_t>(silenceBytes), std::byte{0});
    
    updateWavSize(result, wav.dataOffset - 4, newDataSize, result.size() - 8);

    return result;
}

static byteVec insertSilence(const byteVec& firstBytes, const byteVec& secondBytes, uint32_t silenceDurationMs) {
    const WavLayout first = parseWav(firstBytes);
    const WavLayout second = parseWav(secondBytes);

    checkFormat(first, second);

    const uint64_t silenceFrames = convertMsToFrame(silenceDurationMs, first.sampleRate);
    const uint64_t silenceBytes = silenceFrames * first.blockAlign;
    const uint64_t newDataSize = static_cast<uint64_t>(first.dataSize) + second.dataSize + silenceBytes;

    byteVec result = firstBytes;
    result.resize(first.dataOffset + first.dataSize);

    if (newDataSize > UINT32_MAX || silenceBytes > SIZE_MAX - result.size()) {
        throw std::runtime_error("WAV exceeds supported size");
    }

    result.insert(result.end(), static_cast<size_t>(silenceBytes), std::byte{0});
    result.insert(result.end(), secondBytes.begin() + second.dataOffset,
        secondBytes.begin() + second.dataOffset + second.dataSize);
    
    updateWavSize(result, first.dataOffset - 4, newDataSize, result.size() - 8);

    return result;
}

static byteVec samplesToWav(const std::vector<float>& samples, uint32_t sampleRate, uint32_t channels) {
    if (sampleRate == 0 || channels == 0) {
        throw std::runtime_error("Invalid WAV format");
    }

    if (samples.size() % channels != 0) {
        throw std::runtime_error("Sample count is not frame-aligned");
    }

    if (samples.size() > (UINT32_MAX - 36) / sizeof(float)) {
        throw std::runtime_error("WAV exceeds supported size");
    }

    const uint32_t dataSize = static_cast<uint32_t>(samples.size() * sizeof(float));
    const uint32_t blockAlign = channels * sizeof(float);

    if (blockAlign > UINT16_MAX || static_cast<uint64_t>(sampleRate) * blockAlign > UINT31_MAX) {
        throw std::runtime_error("WAV format values exceed supported size");
    }

    // Standard 44-byte WAV header + audio samples
    byteVec wav(44 + dataSize, std::byte{0});

    // RIFF Header
    wav[0] = std::byte{'R'};
    wav[1] = std::byte{'I'};
    wav[2] = std::byte{'F'};
    wav[3] = std::byte{'F'};
    writeU32LE(wav, 4, 36 + dataSize);

    wav[8] = std::byte{'W'};
    wav[9] = std::byte{'A'};
    wav[10] = std::byte{'V'};
    wav[11] = std::byte{'E'};

    // fmt chunk
    wav[12] = std::byte{'f'};
    wav[13] = std::byte{'m'};
    wav[14] = std::byte{'t'};
    wav[15] = std::byte{' '};

    writeU32LE(wav, 16, 16);    // fmt chunk size
    writeU16LE(wav, 20, 3);     // IEEE float format
    writeU16LE(wav, 22, static_cast<uint16_t>(channels));
    writeU32LE(wav, 24, sampleRate);
    writeU32LE(wav, 28, sampleRate * blockAlign);
    writeU16LE(wav, 32, static_cast<uint16_t>(blockAlign));
    writeU16LE(wav, 34, 32);    // Bits per sample

    // Data chunk
    wav[36] = std::byte{'d'};
    wav[37] = std::byte{'a'};
    wav[38] = std::byte{'t'};
    wav[39] = std::byte{'a'};
    writeU32LE(wav, 40, dataSize);

    // Copy interleaved float samples after header
    std::memcpy(wav.data() + 44, samples.data(), dataSize);

    return wav;
}