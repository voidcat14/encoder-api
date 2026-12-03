#define GEODE_DEFINE_EVENT_EXPORTS
#include <EncoderAPI.hpp>

#include <Geode/Geode.hpp>

#include <atomic>
#include <limits>
#include <mutex>
#include <unordered_map>

namespace {
    struct EncoderInstance {
        encoder::EncoderConfig config;
        encoder::EncoderState state = encoder::EncoderState::Created;
        encoder::EncoderStats stats;
        std::string lastError;
    };

    std::mutex g_encodersMutex;
    std::unordered_map<std::uint64_t, EncoderInstance> g_encoders;
    std::atomic<std::uint64_t> g_nextEncoderID{1};

    geode::Result<EncoderInstance*> findEncoder(std::uint64_t id) {
        auto it = g_encoders.find(id);
        if (it == g_encoders.end()) {
            return geode::Err("Unknown Encoder API encoder ID");
        }
        return geode::Ok(&it->second);
    }

    char const* outputTypeName(encoder::OutputType type) {
        switch (type) {
            case encoder::OutputType::File: return "file";
            case encoder::OutputType::Memory: return "memory";
            case encoder::OutputType::RTMP: return "RTMP";
            case encoder::OutputType::RTMPS: return "RTMPS";
        }
        return "unknown";
    }

    std::string const& backendUnavailableMessage(encoder::OutputType type) {
        static const std::string message =
            "No media encoding/output backend is linked in this build yet.";
        static const std::string networkMessage =
            "The media encoder and RTMP/RTMPS output backend are not implemented yet.";
        return (type == encoder::OutputType::RTMP || type == encoder::OutputType::RTMPS)
            ? networkMessage : message;
    }
}

geode::Result<std::uint32_t> encoder::getAPIVersion() {
    return geode::Ok(API_VERSION);
}

geode::Result<std::uint64_t> encoder::createEncoder(EncoderConfig const& config) {
    if (config.width < 16 || config.height < 16 ||
        config.width > 7680 || config.height > 4320) {
        return geode::Err("Video dimensions must be between 16x16 and 7680x4320");
    }
    if (config.fps == 0 || config.fps > 240) {
        return geode::Err("FPS must be between 1 and 240");
    }
    if (config.videoBitrate < 100'000 || config.videoBitrate > 200'000'000) {
        return geode::Err("Video bitrate is outside the supported configuration range");
    }
    if (config.audioBitrate < 8'000 || config.audioBitrate > 1'000'000) {
        return geode::Err("Audio bitrate is outside the supported configuration range");
    }
    if (config.audioChannels == 0 || config.audioChannels > 8 ||
        config.audioSampleRate < 8'000 || config.audioSampleRate > 192'000) {
        return geode::Err("Invalid audio channel count or sample rate");
    }

    if (config.outputType == OutputType::File && config.output.empty()) {
        return geode::Err("A file output path is required");
    }
    if ((config.outputType == OutputType::RTMP ||
         config.outputType == OutputType::RTMPS) && config.output.empty()) {
        return geode::Err("An RTMP/RTMPS ingest URL is required");
    }
    if (config.outputType == OutputType::RTMP &&
        !config.output.starts_with("rtmp://")) {
        return geode::Err("RTMP output must use an rtmp:// URL");
    }
    if (config.outputType == OutputType::RTMPS &&
        !config.output.starts_with("rtmps://")) {
        return geode::Err("RTMPS output must use an rtmps:// URL");
    }
    if ((config.outputType == OutputType::RTMP ||
         config.outputType == OutputType::RTMPS) && config.streamKey.empty()) {
        return geode::Err("A stream key is required for network output");
    }

    auto id = g_nextEncoderID.fetch_add(1, std::memory_order_relaxed);
    std::scoped_lock lock(g_encodersMutex);
    g_encoders.emplace(id, EncoderInstance{config});
    return geode::Ok(id);
}

geode::Result<> encoder::startEncoder(std::uint64_t encoderID) {
    std::scoped_lock lock(g_encodersMutex);
    GEODE_UNWRAP_INTO(auto instance, findEncoder(encoderID));
    instance->state = EncoderState::Failed;
    instance->lastError = backendUnavailableMessage(instance->config.outputType);
    return geode::Err(instance->lastError);
}

geode::Result<> encoder::stopEncoder(std::uint64_t encoderID) {
    std::scoped_lock lock(g_encodersMutex);
    GEODE_UNWRAP_INTO(auto instance, findEncoder(encoderID));
    instance->state = EncoderState::Completed;
    return geode::Ok();
}

geode::Result<> encoder::destroyEncoder(std::uint64_t encoderID) {
    std::scoped_lock lock(g_encodersMutex);
    if (g_encoders.erase(encoderID) == 0) {
        return geode::Err("Unknown Encoder API encoder ID");
    }
    return geode::Ok();
}

geode::Result<encoder::EncoderState> encoder::getEncoderState(std::uint64_t encoderID) {
    std::scoped_lock lock(g_encodersMutex);
    GEODE_UNWRAP_INTO(auto instance, findEncoder(encoderID));
    return geode::Ok(instance->state);
}

geode::Result<std::string> encoder::getEncoderError(std::uint64_t encoderID) {
    std::scoped_lock lock(g_encodersMutex);
    GEODE_UNWRAP_INTO(auto instance, findEncoder(encoderID));
    return geode::Ok(instance->lastError);
}

geode::Result<encoder::EncoderStats> encoder::getEncoderStats(std::uint64_t encoderID) {
    std::scoped_lock lock(g_encodersMutex);
    GEODE_UNWRAP_INTO(auto instance, findEncoder(encoderID));
    return geode::Ok(instance->stats);
}

geode::Result<> encoder::submitVideoFrame(
    std::uint64_t encoderID, std::uint8_t const* rgba,
    std::size_t byteCount, std::uint64_t timestampUs
) {
    (void)timestampUs;
    std::scoped_lock lock(g_encodersMutex);
    GEODE_UNWRAP_INTO(auto instance, findEncoder(encoderID));
    if (!rgba) return geode::Err("Video frame pointer cannot be null");

    const auto expected = static_cast<std::uint64_t>(instance->config.width) *
        static_cast<std::uint64_t>(instance->config.height) * 4ULL;
    if (expected > std::numeric_limits<std::size_t>::max() ||
        byteCount != static_cast<std::size_t>(expected)) {
        return geode::Err("Video frame must contain exactly width * height * 4 RGBA bytes");
    }
    if (instance->state != EncoderState::Encoding) {
        return geode::Err("Cannot submit video frames unless the encoder is active");
    }
    return geode::Err(backendUnavailableMessage(instance->config.outputType));
}

geode::Result<> encoder::submitAudioSamples(
    std::uint64_t encoderID, float const* samples,
    std::size_t sampleCount, std::uint64_t timestampUs
) {
    (void)timestampUs;
    std::scoped_lock lock(g_encodersMutex);
    GEODE_UNWRAP_INTO(auto instance, findEncoder(encoderID));
    if (!samples || sampleCount == 0) {
        return geode::Err("Audio sample buffer cannot be null or empty");
    }
    if (instance->state != EncoderState::Encoding) {
        return geode::Err("Cannot submit audio unless the encoder is active");
    }
    return geode::Err(backendUnavailableMessage(instance->config.outputType));
}
