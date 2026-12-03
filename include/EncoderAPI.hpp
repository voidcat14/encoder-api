#pragma once

#include <Geode/loader/EventExport.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

#undef MY_MOD_ID
#define MY_MOD_ID "voidcat.encoder-api"

namespace encoder {
    inline constexpr std::uint32_t API_VERSION = 1;

    enum class StreamState : std::uint8_t {
        Created,
        Connecting,
        Streaming,
        Stopping,
        Stopped,
        Failed
    };

    struct StreamConfig {
        std::string url;
        std::string streamKey;
        std::uint32_t width = 1280;
        std::uint32_t height = 720;
        std::uint32_t fps = 60;
        std::uint32_t videoBitrate = 4'500'000;
        std::uint32_t audioBitrate = 160'000;
        std::uint32_t audioSampleRate = 48'000;
        std::uint8_t audioChannels = 2;
    };

    struct StreamStats {
        std::uint64_t videoFramesSubmitted = 0;
        std::uint64_t audioSamplesSubmitted = 0;
        std::uint64_t bytesSent = 0;
        std::uint64_t reconnectCount = 0;
        std::uint32_t bitrate = 0;
        double framesPerSecond = 0.0;
        double droppedFrames = 0.0;
    };

    GEODE_EVENT_EXPORT(geode::Result<std::uint32_t>, getAPIVersion, (), ());
    GEODE_EVENT_EXPORT(geode::Result<std::uint64_t>, createSession,
        (StreamConfig const& config), (config));
    GEODE_EVENT_EXPORT(geode::Result<>, startSession,
        (std::uint64_t sessionID), (sessionID));
    GEODE_EVENT_EXPORT(geode::Result<>, stopSession,
        (std::uint64_t sessionID), (sessionID));
    GEODE_EVENT_EXPORT(geode::Result<>, destroySession,
        (std::uint64_t sessionID), (sessionID));
    GEODE_EVENT_EXPORT(geode::Result<StreamState>, getState,
        (std::uint64_t sessionID), (sessionID));
    GEODE_EVENT_EXPORT(geode::Result<std::string>, getLastError,
        (std::uint64_t sessionID), (sessionID));
    GEODE_EVENT_EXPORT(geode::Result<StreamStats>, getStats,
        (std::uint64_t sessionID), (sessionID));

    // Frames are tightly packed RGBA8 pixels. The timestamp is in microseconds.
    GEODE_EVENT_EXPORT(geode::Result<>, submitVideoFrame,
        (std::uint64_t sessionID, std::uint8_t const* rgba, std::size_t byteCount,
         std::uint64_t timestampUs),
        (sessionID, rgba, byteCount, timestampUs));

    // Audio is interleaved float32 PCM. sampleCount is the number of float values,
    // not the number of frames.
    GEODE_EVENT_EXPORT(geode::Result<>, submitAudioSamples,
        (std::uint64_t sessionID, float const* samples, std::size_t sampleCount,
         std::uint64_t timestampUs),
        (sessionID, samples, sampleCount, timestampUs));
}
