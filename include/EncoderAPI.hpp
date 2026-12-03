#pragma once

#include <Geode/loader/EventExport.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

#undef MY_MOD_ID
#define MY_MOD_ID "voidcat.encoder-api"

namespace encoder {
    inline constexpr std::uint32_t API_VERSION = 2;

    enum class EncoderState : std::uint8_t {
        Created, Initializing, Encoding, Finalizing, Completed, Failed
    };

    enum class OutputType : std::uint8_t {
        File, Memory, RTMP, RTMPS
    };

    enum class VideoCodec : std::uint8_t {
        H264, H265, VP9, AV1
    };

    enum class AudioCodec : std::uint8_t {
        AAC, Opus, MP3, PCM
    };

    enum class PixelFormat : std::uint8_t {
        RGBA8
    };

    enum class AudioSampleFormat : std::uint8_t {
        Float32Interleaved
    };

    struct EncoderConfig {
        OutputType outputType = OutputType::File;
        std::string output;
        std::string streamKey;

        std::uint32_t width = 1280;
        std::uint32_t height = 720;
        std::uint32_t fps = 60;
        std::uint32_t videoBitrate = 4'500'000;
        VideoCodec videoCodec = VideoCodec::H264;
        PixelFormat pixelFormat = PixelFormat::RGBA8;

        std::uint32_t audioBitrate = 160'000;
        std::uint32_t audioSampleRate = 48'000;
        std::uint8_t audioChannels = 2;
        AudioCodec audioCodec = AudioCodec::AAC;
        AudioSampleFormat audioSampleFormat = AudioSampleFormat::Float32Interleaved;
    };

    struct EncoderStats {
        std::uint64_t videoFramesSubmitted = 0;
        std::uint64_t audioSamplesSubmitted = 0;
        std::uint64_t bytesWritten = 0;
        std::uint32_t bitrate = 0;
        double framesPerSecond = 0.0;
        double droppedFrames = 0.0;
    };

    GEODE_EVENT_EXPORT(geode::Result<std::uint32_t>, getAPIVersion, (), ());
    GEODE_EVENT_EXPORT(geode::Result<std::uint64_t>, createEncoder,
        (EncoderConfig const& config), (config));
    GEODE_EVENT_EXPORT(geode::Result<>, startEncoder,
        (std::uint64_t encoderID), (encoderID));
    GEODE_EVENT_EXPORT(geode::Result<>, stopEncoder,
        (std::uint64_t encoderID), (encoderID));
    GEODE_EVENT_EXPORT(geode::Result<>, destroyEncoder,
        (std::uint64_t encoderID), (encoderID));
    GEODE_EVENT_EXPORT(geode::Result<EncoderState>, getEncoderState,
        (std::uint64_t encoderID), (encoderID));
    GEODE_EVENT_EXPORT(geode::Result<std::string>, getEncoderError,
        (std::uint64_t encoderID), (encoderID));
    GEODE_EVENT_EXPORT(geode::Result<EncoderStats>, getEncoderStats,
        (std::uint64_t encoderID), (encoderID));

    // RGBA8 frame buffer; byteCount must equal width * height * 4.
    // Timestamps are in microseconds.
    GEODE_EVENT_EXPORT(geode::Result<>, submitVideoFrame,
        (std::uint64_t encoderID, std::uint8_t const* rgba, std::size_t byteCount,
         std::uint64_t timestampUs),
        (encoderID, rgba, byteCount, timestampUs));

    // Interleaved float32 PCM; sampleCount is the number of float values.
    GEODE_EVENT_EXPORT(geode::Result<>, submitAudioSamples,
        (std::uint64_t encoderID, float const* samples, std::size_t sampleCount,
         std::uint64_t timestampUs),
        (encoderID, samples, sampleCount, timestampUs));
}
