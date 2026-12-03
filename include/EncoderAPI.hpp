#pragma once

#include <Geode/loader/EventExport.hpp>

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

    // Returns the API version when the API mod is loaded.
    inline geode::Result<std::uint32_t> getAPIVersion()
        GEODE_EVENT_EXPORT(&getAPIVersion, ());

    // Creates a configured session. This does not begin network activity.
    inline geode::Result<std::uint64_t> createSession(StreamConfig const& config)
        GEODE_EVENT_EXPORT(&createSession, (config));

    // Starts the session. Returns an error if no compatible streaming backend
    // is available on the current platform.
    inline geode::Result<> startSession(std::uint64_t sessionID)
        GEODE_EVENT_EXPORT(&startSession, (sessionID));

    inline geode::Result<> stopSession(std::uint64_t sessionID)
        GEODE_EVENT_EXPORT(&stopSession, (sessionID));

    inline geode::Result<> destroySession(std::uint64_t sessionID)
        GEODE_EVENT_EXPORT(&destroySession, (sessionID));

    inline geode::Result<StreamState> getState(std::uint64_t sessionID)
        GEODE_EVENT_EXPORT(&getState, (sessionID));

    inline geode::Result<std::string> getLastError(std::uint64_t sessionID)
        GEODE_EVENT_EXPORT(&getLastError, (sessionID));
}
