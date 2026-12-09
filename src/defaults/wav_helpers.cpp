#include "wav_helpers.hpp"

uint16_t readU16LE(const byteVec& bytes, size_t offset) {
    if (offset + 2 > bytes.size()) {
        throw std::runtime_error("Unexpected WAV header end");
    }

    return static_cast<uint16_t>(std::to_integer<uint8_t>(bytes[offset])) |
        (static_cast<uint16_t>(std::to_integer<uint8_t>(bytes[offset + 1])) << 8);
}

uint32_t readU32LE(const byteVec& bytes, size_t offset) {
    if (offset + 4 > bytes.size()) {
        throw std::runtime_error("Unexpected WAV header end");
    }

    return static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[offset])) |
        (static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[offset + 1])) << 8) |
        (static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[offset + 2])) << 16) |
        (static_cast<uint32_t>(std::to_integer<uint8_t>(bytes[offset + 3])) << 24);
}

void writeU16LE(byteVec& bytes, size_t offset, uint32_t value) {
    if (offset + 2 > bytes.size()) {
        throw std::runtime_error("Invalid WAV header offset");
    }

    for (unsigned i = 0; i < 2; i++) {
        bytes[offset + i] = static_cast<std::byte>((value >> (i * 8)) & 0xFF);
    }
}

void writeU32LE(byteVec& bytes, size_t offset, uint32_t value) {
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

WavLayout parseWav(const byteVec& bytes) {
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
            char chunkId[5] = {};
            std::memcpy(chunkId, bytes.data() + offset, 4);

            printf(
                "INVALID WAV CHUNK: %s | Offset: %zu | "
                "Declared size: %u | Available: %zu | File size: %zu\n",
                chunkId,
                offset,
                chunkSize,
                bytes.size() - chunkData,
                bytes.size()
            );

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

void checkClipDuration(uint32_t startMs, uint32_t endMs, std::string type) {
    if (endMs <= startMs) {
        throw std::runtime_error(type + " end must be greater than " + type + " start");
    }
}

void updateWavSize(byteVec& bytes, size_t dataOffset, uint64_t newDataSize, uint64_t newRiffSize) {
    if (newDataSize > UINT32_MAX || newRiffSize > UINT32_MAX) {
        throw std::runtime_error("New WAV exceeds supported size");
    }

    writeU32LE(bytes, dataOffset, static_cast<uint32_t>(newDataSize));
    writeU32LE(bytes, 4, static_cast<uint32_t>(newRiffSize));
}

byteVec trimWavBytes(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs) {
    const WavLayout wav = parseWav(sourceBytes);
    checkFormat(wav);

    const uint64_t totalFrames = wav.dataSize / wav.blockAlign;
    const uint64_t startFrame = convertMsToFrame(startMs, wav.sampleRate);
    const uint64_t endFrame = convertMsToFrame(endMs, wav.sampleRate);

    const uint64_t outputFrames = endFrame > startFrame ? endFrame - startFrame : 0;
    const uint64_t availableFrames = startFrame < totalFrames ? (std::min)(endFrame, totalFrames) - startFrame : 0;
    const uint64_t silenceFrames = outputFrames - availableFrames;
    const uint64_t outputDataSize = outputFrames * wav.blockAlign;
    if (outputDataSize > UINT32_MAX) {
        throw std::runtime_error("WAV exceeds supported size");
    }

    byteVec result(sourceBytes.begin(), sourceBytes.begin() + wav.dataOffset);

    if (availableFrames > 0) {
        const size_t startOffset = static_cast<size_t>(startFrame * wav.blockAlign);
        const size_t copySize = static_cast<size_t>(availableFrames * wav.blockAlign);

        result.insert(result.end(), sourceBytes.begin() + wav.dataOffset + startOffset,
            sourceBytes.begin() + wav.dataOffset + startOffset + copySize);
    }

    result.insert(result.end(), static_cast<size_t>(silenceFrames * wav.blockAlign), std::byte{0});

    updateWavSize(result, wav.dataOffset - 4, outputDataSize, result.size() - 8);

    return result;
}

byteVec applyFadeIn(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs) { return applyFade(sourceBytes, startMs, endMs, true); }

byteVec applyFadeOut(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs) { return applyFade(sourceBytes, startMs, endMs, false); }

byteVec applyFade(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs, bool fadeIn) {
    const WavLayout wav = parseWav(sourceBytes);
    checkFormat(wav);
    checkClipDuration(startMs, endMs, "fade");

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

    const uint64_t inspectFrames = (std::min)(
        totalFrames,
        static_cast<uint64_t>(wav.sampleRate) * 20 / 1000
    );

    float peak = 0.0f;

    for (uint64_t frame = totalFrames - inspectFrames; frame < totalFrames; ++frame) {
        for (uint32_t channel = 0; channel < channels; ++channel) {
            const uint64_t offset = wav.dataOffset +
                frame * wav.blockAlign + channel * sizeof(float);

            float sample;
            std::memcpy(&sample, result.data() + offset, sizeof(float));

            peak = (std::max)(peak, std::abs(sample));
        }
    }

    mods::log::debug("Final 20ms peak amplitude: {}", peak);

    return result;
}

byteVec applyFadeFrames(const byteVec& sourceBytes, uint64_t startFrame, uint64_t endFrame, bool fadeIn) {
    const WavLayout wav = parseWav(sourceBytes);
    checkFormat(wav);

    const uint64_t totalFrames = wav.dataSize / wav.blockAlign;

    if (startFrame >= endFrame || endFrame > totalFrames) {
        throw std::runtime_error("Fade range outside WAV duration");
    }

    byteVec result = sourceBytes;

    const uint32_t channels = wav.blockAlign / sizeof(float);
    const uint64_t fadeFrames = endFrame - startFrame;

    for (uint64_t frame = startFrame; frame < endFrame; ++frame) {
        const float progress = static_cast<float>(frame - startFrame) /
            static_cast<float>(fadeFrames - 1);
        const float volume = fadeIn ? progress : 1.0f - progress;

        for (uint32_t channel = 0; channel < channels; ++channel) {
            const uint64_t offset = wav.dataOffset + frame * wav.blockAlign + channel * sizeof(float);
            float sample;

            std::memcpy(&sample, result.data() + offset, sizeof(float));

            sample *= volume;

            std::memcpy(result.data() + offset, &sample, sizeof(float));
        }
    }

    return result;
}

byteVec overlay(const byteVec& baseBytes, const byteVec& clipBytes, uint32_t insertPosMs) {
    const WavLayout baseTrack = parseWav(baseBytes);
    const WavLayout clip = parseWav(clipBytes);
    checkFormat(baseTrack, clip);

    const uint64_t baseTrackFrames = baseTrack.dataSize / baseTrack.blockAlign;
    const uint64_t clipFrames = clip.dataSize / clip.blockAlign;
    const uint64_t insertPosFrame = convertMsToFrame(insertPosMs, baseTrack.sampleRate);

    if (clipFrames > UINT64_MAX - insertPosFrame) {
        throw std::runtime_error("Clip position exceeds supported range");
    }

    const uint64_t resultFrames = (std::max)(baseTrackFrames, insertPosFrame + clipFrames);
    const uint64_t resultDataSize = resultFrames * baseTrack.blockAlign;

    byteVec result = baseBytes;

    const uint64_t originalDataSize = baseTrack.dataSize;
    const size_t originalDataEnd = baseTrack.dataOffset + originalDataSize;
    const size_t newDataEnd = baseTrack.dataOffset + resultDataSize;

    if (resultDataSize < originalDataSize) {
        result.erase(result.begin() + newDataEnd, result.begin() + originalDataEnd);
    } else if (resultDataSize > originalDataSize) {
        result.insert(result.begin() + originalDataEnd, static_cast<size_t>(resultDataSize - originalDataSize), std::byte{0});
    }

    if (resultDataSize != originalDataSize) {
        updateWavSize(result, baseTrack.dataOffset - 4, resultDataSize, result.size() - 8);
    }

    // i.e. if inserting the clip extends beyond the original base track end
    // if (resultFrames > baseTrackFrames) {
    //     const uint64_t additionalBytes = resultDataSize - baseTrack.dataSize;
    //     const size_t dataEnd = baseTrack.dataOffset + baseTrack.dataSize;
    //     result.insert(result.begin() + dataEnd, static_cast<size_t>(additionalBytes), std::byte{0});

    //     updateWavSize(result, baseTrack.dataOffset - 4,
    //         resultFrames * baseTrack.blockAlign, result.size() - 8);
    // }

    const uint32_t channels = baseTrack.blockAlign / sizeof(float);

    float peakBase = 0.0f;
    float peakClip = 0.0f;
    float peakCombined = 0.0f;

    uint64_t clampedSamples = 0;

    for (uint64_t frame = 0; frame < clipFrames; ++frame) {
        for (uint32_t channel = 0; channel < channels; ++channel) {
            const uint64_t destOffset = baseTrack.dataOffset +
                (insertPosFrame + frame) * baseTrack.blockAlign + channel * sizeof(float);
            const uint64_t sourceOffset = clip.dataOffset +
                frame * clip.blockAlign + channel * sizeof(float);

            float baseTrackSample;
            float clipSample;

            std::memcpy(&baseTrackSample, result.data() + destOffset, sizeof(float));
            std::memcpy(&clipSample, clipBytes.data() + sourceOffset, sizeof(float));

            baseTrackSample = std::clamp(baseTrackSample + clipSample, -1.0f, 1.0f);

            std::memcpy(result.data() + destOffset, &baseTrackSample, sizeof(float));

            peakBase = (std::max)(peakBase, std::abs(baseTrackSample));
            peakClip = (std::max)(peakClip, std::abs(clipSample));

            const float combined = baseTrackSample + clipSample;

            if (combined > 1.0f || combined < -1.0f) {
                ++clampedSamples;
            }

            baseTrackSample = std::clamp(combined, -1.0f, 1.0f);

            peakCombined = (std::max)(peakCombined, std::abs(baseTrackSample));
        }
    }

    // mods::log::debug("Overlay base peak: {}", peakBase);
    // mods::log::debug("Overlay clip peak: {}", peakClip);
    // mods::log::debug("Overlay combined peak: {}", peakCombined);
    // mods::log::debug("Overlay clamped samples: {}", clampedSamples);

    // The AST clip is the base track in this particular overlay.
    const uint64_t astEndFrame = baseTrackFrames;

    mods::log::debug("---- FIRST AST CLIP END ----");

    for (int64_t offset = -5; offset <= 5; ++offset) {
        const int64_t frame = static_cast<int64_t>(astEndFrame) + offset;

        if (frame < 0 || static_cast<uint64_t>(frame) >= resultFrames)
            continue;

        for (uint32_t channel = 0; channel < channels; ++channel) {
            const uint64_t sampleOffset =
                baseTrack.dataOffset +
                static_cast<uint64_t>(frame) * baseTrack.blockAlign +
                channel * sizeof(float);

            float sample = 0.0f;
            std::memcpy(&sample, result.data() + sampleOffset, sizeof(float));

            mods::log::debug(
                "Offset {}, channel {}: {}",
                offset, channel, sample
            );
        }
    }

    return result;
}

byteVec concatenateWavBytes(const byteVec& firstBytes, const byteVec& secondBytes) {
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

byteVec insertIntroSilence(const byteVec& sourceBytes, uint32_t silenceDurationMs) {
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

byteVec insertSilence(const byteVec& firstBytes, const byteVec& secondBytes, uint32_t silenceDurationMs) {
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

byteVec samplesToWav(const std::vector<float>& samples, uint32_t sampleRate, uint32_t channels) {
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

    if (blockAlign > UINT16_MAX || static_cast<uint64_t>(sampleRate) * blockAlign > UINT32_MAX) {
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

byteVec amplifyWav(const byteVec& sourceBytes, int64_t ampAmnt, uint32_t ampStartPosMs, uint32_t ampEndPosMs, bool isRise, bool ampAll) {
    const WavLayout wav = parseWav(sourceBytes);
    checkFormat(wav);
    if (!ampAll) {
        checkClipDuration(ampStartPosMs, ampEndPosMs, "amplify");
    }

    const uint64_t totalFrames = wav.dataSize / wav.blockAlign;
    const uint64_t startFrame = ampAll ? 0 : convertMsToFrame(ampStartPosMs, wav.sampleRate);
    const uint64_t endFrame = ampAll ? totalFrames : convertMsToFrame(ampEndPosMs, wav.sampleRate);

    if (startFrame >= endFrame || endFrame > totalFrames) {
        throw std::runtime_error("Amplification range outside WAV duration");
    }

    if (ampAmnt == 0 && !isRise) { return sourceBytes; }

    byteVec result = sourceBytes;
    const uint32_t channels = wav.blockAlign / sizeof(float);

    uint64_t endPos = isRise ? totalFrames : ampAll ? totalFrames : endFrame;
    for (uint64_t frame = startFrame; frame < endPos; ++frame) {
        float gainDb;

        if (isRise && frame < endFrame) {
            const float progress = static_cast<float>(frame - startFrame) /
                static_cast<float>(endFrame - startFrame);
            gainDb = static_cast<float>(ampAmnt) * progress;
        } else {
            gainDb = static_cast<float>(ampAmnt);
        }

        const float multiplier = std::pow(10.0f, gainDb / 20.0f);

        for (uint32_t channel = 0; channel < channels; ++channel) {
            const uint64_t offset = wav.dataOffset + frame * wav.blockAlign +
                channel * sizeof(float);

            float sample;
            std::memcpy(&sample, result.data() + offset, sizeof(float));
            sample *= multiplier;
            sample = std::clamp(sample, -1.0f, 1.0f);
            std::memcpy(result.data() + offset, &sample, sizeof(float));
        }
    }

    return result;
}

byteVec applyVolumeEnvelope(const byteVec& sourceBytes, const std::vector<VolumePoint>& points) {
    const WavLayout wav = parseWav(sourceBytes);
    checkFormat(wav);

    if (points.empty()) {
        return sourceBytes;
    }

    const uint64_t totalFrames = wav.dataSize / wav.blockAlign;
    const uint32_t channels = wav.channels;

    std::vector<std::pair<uint64_t, float>> framePoints;
    framePoints.reserve(points.size());

    for (const auto& point : points) {
        const uint64_t frame = convertMsToFrame(point.positionMs, wav.sampleRate);

        if (frame > totalFrames) {
            throw std::runtime_error("Volume envelope point exceeds WAV duration");
        }

        if (!std::isfinite(point.gainDb)) {
            throw std::runtime_error("Invalid volume envelope gain");
        }

        framePoints.emplace_back(frame, point.gainDb);
    }

    byteVec result = sourceBytes;
    size_t segment = 0;

    for (uint64_t frame = 0; frame < totalFrames; ++frame) {
        if (frame < framePoints.front().first || frame > framePoints.back().first) {
            continue;
        }

        float gainDb;

        while (segment + 1 < framePoints.size() - 1 && frame > framePoints[segment + 1].first) {
            ++segment;
        }

        const auto& start = framePoints[segment];
        const auto& end = framePoints[segment + 1];
        const float progress = static_cast<float>(frame - start.first) / static_cast<float>(end.first - start.first);

        // Interpolate gain
        gainDb = start.second + (end.second - start.second) * progress;

        const float multiplier = std::pow(10.0f, gainDb / 20.0f);

        for (uint32_t channel = 0; channel < channels; ++channel) {
            const uint64_t offset = wav.dataOffset + frame * wav.blockAlign + channel * sizeof(float);
            float sample;
            std::memcpy(&sample, result.data() + offset, sizeof(float));
            sample *= multiplier;
            std::memcpy(result.data() + offset, &sample, sizeof(float));
        }
    }

    return result;
}