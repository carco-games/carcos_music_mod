#pragma once

#include "../audio/audio_handler.hpp"

using byteVec = std::vector<std::byte>;

uint16_t readU16LE(const byteVec& bytes, size_t offset);
uint32_t readU32LE(const byteVec& bytes, size_t offset);
void writeU32LE(byteVec& bytes, size_t offset, uint32_t value);

struct WavLayout {
    uint16_t formatTag{};
    uint32_t sampleRate{};
    uint16_t channels{};
    uint16_t bitsPerSample{};
    uint16_t blockAlign{};
    size_t dataOffset{};
    size_t dataSize{};
};

WavLayout parseWav(const byteVec& bytes);
byteVec trimWavBytes(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs);
byteVec applyFadeIn(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs);
byteVec applyFadeOut(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs);
byteVec applyByteFade(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs, bool fadeIn);
byteVec appendSilence(const byteVec& sourceBytes, uint32_t silenceDurationMs);
byteVec shiftWav(const byteVec& sourceBytes, uint32_t shiftMs);
byteVec overlay(const byteVec& baseBytes, const byteVec& clipBytes, uint32_t insertPosMs, uint32_t endMainTrackMs = 0);
byteVec concatenateWavBytes(const byteVec& firstBytes, const byteVec& secondBytes);
byteVec insertIntroSilence(const byteVec& sourceBytes, uint32_t silenceDurationMs);
byteVec insertSilence(const byteVec& firstBytes, const byteVec& secondBytes, uint32_t silenceDurationMs);
byteVec samplesToWav(const std::vector<float>& samples, uint32_t sampleRate, uint32_t channels);