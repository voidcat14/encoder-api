#define GEODE_DEFINE_EVENT_EXPORTS
#include <EncoderAPI.hpp>

#include <Geode/Geode.hpp>

#include <atomic>
#include <mutex>
#include <unordered_map>
#include <utility>

namespace {
    struct Session {
        encoder::StreamConfig config;
        encoder::StreamState state = encoder::StreamState::Created;
        std::string lastError;
    };

    std::mutex g_sessionsMutex;
    std::unordered_map<std::uint64_t, Session> g_sessions;
    std::atomic<std::uint64_t> g_nextSessionID{1};

    bool isSupportedIngestURL(std::string const& url) {
        return url.starts_with("rtmp://") || url.starts_with("rtmps://");
    }

    geode::Result<Session*> findSession(std::uint64_t id) {
        auto it = g_sessions.find(id);
        if (it == g_sessions.end()) {
            return geode::Err("Unknown Encoder API session ID");
        }
        return geode::Ok(&it->second);
    }
}

geode::Result<std::uint32_t> encoder::getAPIVersion() {
    return geode::Ok(API_VERSION);
}

geode::Result<std::uint64_t> encoder::createSession(StreamConfig const& config) {
    if (!isSupportedIngestURL(config.url)) {
        return geode::Err("Stream URL must start with rtmp:// or rtmps://");
    }
    if (config.streamKey.empty()) {
        return geode::Err("Stream key cannot be empty");
    }
    if (config.width < 16 || config.height < 16 ||
        config.width > 7680 || config.height > 4320) {
        return geode::Err("Video dimensions must be between 16x16 and 7680x4320");
    }
    if (config.fps == 0 || config.fps > 120) {
        return geode::Err("FPS must be between 1 and 120");
    }
    if (config.videoBitrate < 100'000 || config.videoBitrate > 100'000'000) {
        return geode::Err("Video bitrate is outside the supported configuration range");
    }
    if (config.audioChannels == 0 || config.audioChannels > 2 ||
        config.audioSampleRate < 8'000 || config.audioSampleRate > 192'000) {
        return geode::Err("Invalid audio channel count or sample rate");
    }

    auto id = g_nextSessionID.fetch_add(1, std::memory_order_relaxed);
    std::scoped_lock lock(g_sessionsMutex);
    g_sessions.emplace(id, Session{config});
    return geode::Ok(id);
}

geode::Result<> encoder::startSession(std::uint64_t sessionID) {
    std::scoped_lock lock(g_sessionsMutex);
    GEODE_UNWRAP_INTO(auto session, findSession(sessionID));

    // The session lifecycle and public API are in place. The FFmpeg-backed
    // encoder/muxer is a separate implementation step and is not shipped yet.
    session->state = StreamState::Failed;
    session->lastError =
        "No streaming backend is available in this build. RTMP/RTMPS encoding is not implemented yet.";
    return geode::Err(session->lastError);
}

geode::Result<> encoder::stopSession(std::uint64_t sessionID) {
    std::scoped_lock lock(g_sessionsMutex);
    GEODE_UNWRAP_INTO(auto session, findSession(sessionID));
    if (session->state == StreamState::Streaming ||
        session->state == StreamState::Connecting) {
        session->state = StreamState::Stopping;
    }
    session->state = StreamState::Stopped;
    return geode::Ok();
}

geode::Result<> encoder::destroySession(std::uint64_t sessionID) {
    std::scoped_lock lock(g_sessionsMutex);
    if (g_sessions.erase(sessionID) == 0) {
        return geode::Err("Unknown Encoder API session ID");
    }
    return geode::Ok();
}

geode::Result<encoder::StreamState> encoder::getState(std::uint64_t sessionID) {
    std::scoped_lock lock(g_sessionsMutex);
    GEODE_UNWRAP_INTO(auto session, findSession(sessionID));
    return geode::Ok(session->state);
}

geode::Result<std::string> encoder::getLastError(std::uint64_t sessionID) {
    std::scoped_lock lock(g_sessionsMutex);
    GEODE_UNWRAP_INTO(auto session, findSession(sessionID));
    return geode::Ok(session->lastError);
}
