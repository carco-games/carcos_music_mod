#include "../context.hpp"
#include <mods/svc/file.h>
#include <cstddef>
#include <cstdint>
#include <span>

class Z2DxDecoder {
public:
    Z2DxDecoder();
    ~Z2DxDecoder();
    Z2DxDecoder(const Z2DxDecoder&) = delete;
    Z2DxDecoder& operator=(const Z2DxDecoder&) = delete;
    Z2DxDecoder(Z2DxDecoder&&) noexcept;
    Z2DxDecoder& operator=(Z2DxDecoder&&) noexcept;

    void open(std::span<const std::byte> bytes);
    void close();
    uint32_t read(std::span<float> interleaved);
    bool seek(uint64_t frame);
    uint32_t sample_rate() const;
    uint32_t channels() const;
    uint64_t length_frames() const;
    const char* format_name() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

struct Z2DxTrackFile {
    FileBuffer bytes = FILE_BUFFER_INIT;
    Z2DxDecoder decoder{};
    std::string name, location;
    bool remembered{};
    uint32_t firstAudibleMs{};

    Z2DxTrackFile() = default;
    Z2DxTrackFile(const Z2DxTrackFile&) = delete;
    Z2DxTrackFile& operator=(const Z2DxTrackFile&) = delete;

    Z2DxTrackFile(Z2DxTrackFile&& other) noexcept :
        bytes(other.bytes),
        decoder(std::move(other.decoder)),
        name(std::move(other.name)),
        location(std::move(other.location)),
        firstAudibleMs(other.firstAudibleMs),
        remembered(other.remembered)
    {
        other.bytes = FILE_BUFFER_INIT;
    }

    Z2DxTrackFile& operator=(Z2DxTrackFile&& other) noexcept {
        if (this == &other) { return *this; }

        bytes = other.bytes;
        decoder = std::move(other.decoder);
        name = std::move(other.name);
        location = std::move(other.location);
        remembered = other.remembered;
        firstAudibleMs = other.firstAudibleMs;
        other.bytes = FILE_BUFFER_INIT;
        return *this;
    }

    ~Z2DxTrackFile() {
        decoder.close();
        svc_file->free(mod_ctx, &bytes);
    }
};