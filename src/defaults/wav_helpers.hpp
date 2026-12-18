#pragma once

#include "Z2DxStreamMgr.hpp"
#include "track_metadata.hpp"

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

/**
 * @brief Parses a vector of WAV file bytes into a WavLayout struct
 * 
 * @param bytes WAV audio data
 * @return Instance of WavLayout struct
 */
WavLayout parseWav(const byteVec& bytes);


/**
 * @brief Trims WAV audio data between a start and end point in milliseconds
 * 
 * @param sourceBytes source WAV audio data
 * @param startMs start position in milliseconds
 * @param endMs end position in milliseconds
 * @return Byte vector of trimmed WAV audio data
 */
byteVec trimWavBytes(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs);


/**
 * @brief Applies a fade to input WAV audio data
 * 
 * @param sourceBytes source WAV audio data
 * @param startMs start position of fade in milliseconds
 * @param endMs end position of fade in milliseconds
 * @param fadeIn fade-in flag
 * @return Byte vector of faded WAV audio data
 */
byteVec applyFade(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs, bool fadeIn);

byteVec applyFadeFrames(const byteVec& sourceBytes, uint64_t startFrame, uint64_t endFrame, bool fadeIn);


// Fade helpers
byteVec applyFadeIn(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs);
byteVec applyFadeOut(const byteVec& sourceBytes, uint32_t startMs, uint32_t endMs);


/**
 * @brief Overlays 2 sets of WAV audio data onto one another
 * 
 * @param baseBytes audio data to be overlaid onto
 * @param overlayBytes audio data to overlay onto base data
 * @param insertPosMs position to begin overlay in milliseconds
 * @return Byte vector of overlaid WAV audio data
 */
byteVec overlay(const byteVec& baseBytes, const byteVec& overlayBytes, uint32_t insertPosMs);


/**
 * @brief Concatenates 2 sets of WAV audio data
 * 
 * @param firstBytes first set of WAV audio data
 * @param secondBytes second set of WAV audio data
 * @return Byte vector of concatenated WAV audio data
 */
byteVec concatenateWavBytes(const byteVec& firstBytes, const byteVec& secondBytes);


/**
 * @brief Inserts silence before the source WAV audio data
 * 
 * @param sourceBytes source WAV audio data
 * @param silenceDurationMs duration of intro silence in milliseconds
 * @return Byte vector of WAV audio data with intro silence
 */
byteVec insertIntroSilence(const byteVec& sourceBytes, uint32_t silenceDurationMs);


/**
 * @brief Inserts silence between 2 sets of WAV audio data
 * 
 * @param firstBytes first set of WAV audio data
 * @param secondBytes second set of WAV audio data
 * @param silenceDurationMs duration of silence in milliseconds
 * @return Byte vector of WAV audio data containing inserted silence
 */
byteVec insertSilence(const byteVec& firstBytes, const byteVec& secondBytes, uint32_t silenceDurationMs);


/**
 * @brief Converts input samples to WAV format
 * 
 * @param samples input samples
 * @param sampleRate target sample rate
 * @param channels target channels
 * @return Samples in WAV format
 */
byteVec samplesToWav(const std::vector<float>& samples, uint32_t sampleRate, uint32_t channels);

byteVec amplifyWav(const byteVec& sourceBytes, int64_t ampAmnt, uint32_t ampStartPosMs, uint32_t ampEndPosMs, bool isRise, bool ampAll);
byteVec applyVolumeEnvelope(const byteVec& sourceBytes, const std::vector<VolumePoint>& points);