#include "../audio/audio_handler.hpp"

using byteVec = std::vector<std::byte>;

static uint16_t readU16LE(const byteVec& bytes, size_t offset);
static uint32_t readU32LE(const byteVec& bytes, size_t offset);
static void writeU32LE(byteVec& bytes, size_t offset, uint32_t value);

struct WavLayout {
    uint16_t formatTag{};
    uint32_t sampleRate{};
    uint16_t channels{};
    uint16_t bitsPerSample{};
    uint16_t blockAlign{};
    size_t dataOffset{};
    size_t dataSize{};
};

static WavLayout parseWav(const byteVec& bytes);
static byteVec trimWavBytes(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs);
static byteVec applyByteFade(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs, bool fadeIn);
static byteVec applyFadeIn(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs) { return applyByteFade(sourceBytes, startMs, endMs, true); }
static byteVec applyFadeOut(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs) { return applyByteFade(sourceBytes, startMs, endMs, false); }
static byteVec overlay(const byteVec& baseBytes, const byteVec& clipBytes, uint32_t insertPosMs);
static byteVec concatenateWavBytes(const byteVec& firstBytes, const byteVec& secondBytes);
static byteVec insertIntroSilence(const byteVec& sourceBytes, uint32_t silenceDurationMs);
static byteVec insertSilence(const byteVec& firstBytes, const byteVec& secondBytes, uint32_t silenceDurationMs);
static byteVec samplesToWav(const std::vector<float>& samples, uint32_t sampleRate, uint32_t channels);