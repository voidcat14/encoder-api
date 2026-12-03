# Encoder API

A reusable Geode API mod for Geometry Dash mods that need video/audio streaming. Project ID: `voidcat.encoder-api`.

> [!WARNING]
> **Early development — live broadcasting is not implemented yet.** This repository currently provides the Geode API boundary, session validation/state handling, media-input function declarations, and build packaging. It does not yet contain H.264/AAC encoders or an RTMP/RTMPS muxer. `startSession()` therefore returns an explicit backend-unavailable error.

## What is implemented

- Geode API mod metadata and public-header packaging
- Event-export functions for calls from dependent mods
- RTMP/RTMPS URL validation
- Session creation, state, error, statistics, stop, and destroy API
- Video-frame and audio-sample submission API declarations
- Input validation for resolution, frame rate, bitrate, audio settings, and RGBA frame size
- No stream-key logging

## Still required for actual streaming

- H.264 video encoder (hardware acceleration when supported, software fallback)
- AAC audio encoder
- RTMP and RTMPS muxing/network output with TLS for RTMPS
- Real media-frame/audio processing and timestamp synchronization
- Reconnection, queue/backpressure policy, and live statistics
- Platform-specific capture and audio integration in the consuming mod
- Secure stream-key entry and storage

The planned order is Windows and macOS first. Mobile targets should not be advertised as streaming-capable until their encoders, capture paths, TLS/network backend, and lifecycle behavior are implemented and tested.

## Using Encoder API in Your Own Mod

### 1. Add the runtime dependency

Add this to your mod's existing `mod.json`:

```json
{
  "dependencies": {
    "voidcat.encoder-api": {
      "version": ">=v0.1.0",
      "importance": "required"
    }
  }
}
```

Install/ship the Encoder API mod alongside your mod. The dependency must be enabled at runtime. For local development before a public package release, copy the current public header into your project's include directory and keep it synchronized with this repository.

### 2. Include the public header

When using Geode's dependency-provided headers:

```cpp
#include <voidcat.encoder-api/include/EncoderAPI.hpp>
```

### 3. Configure and create a session

```cpp
#include <voidcat.encoder-api/include/EncoderAPI.hpp>

void createMyStream() {
    auto apiVersion = encoder::getAPIVersion();
    if (apiVersion.isErr() || apiVersion.unwrap() < encoder::API_VERSION) {
        geode::log::warn("Encoder API is missing or incompatible");
        return;
    }

    encoder::StreamConfig config;
    config.url = "rtmps://live.example.com/app";
    config.streamKey = getStreamKeyFromSecurePrompt();
    config.width = 1280;
    config.height = 720;
    config.fps = 60;
    config.videoBitrate = 4'500'000;
    config.audioBitrate = 160'000;
    config.audioSampleRate = 48'000;
    config.audioChannels = 2;

    auto created = encoder::createSession(config);
    if (created.isErr()) {
        geode::log::error("Could not create stream: {}", created.unwrapErr());
        return;
    }

    const std::uint64_t sessionID = created.unwrap();

    auto started = encoder::startSession(sessionID);
    if (started.isErr()) {
        auto error = encoder::getLastError(sessionID);
        if (error.isOk()) {
            geode::log::warn("Stream did not start: {}", error.unwrap());
        }
        encoder::destroySession(sessionID);
        return;
    }

    // Submit captured frames and audio while the session is running.
    // Stop and destroy the session when the user ends the stream.
    encoder::stopSession(sessionID);
    encoder::destroySession(sessionID);
}
```

The above lifecycle compiles against the current API shape, but start will currently fail because the media backend is not implemented.

### 4. Submit media

Video frames use tightly packed RGBA8 pixels. The byte count must equal `width * height * 4`. Timestamps are microseconds.

```cpp
encoder::submitVideoFrame(
    sessionID,
    rgbaPixels.data(),
    rgbaPixels.size(),
    timestampMicroseconds
);
```

Audio uses interleaved float32 PCM. `sampleCount` is the number of float values, not the number of audio frames.

```cpp
encoder::submitAudioSamples(
    sessionID,
    interleavedFloatSamples.data(),
    interleavedFloatSamples.size(),
    timestampMicroseconds
);
```

These submission functions validate input and report the unavailable backend in the current release. They do not encode or transmit media yet.

### 5. Query state and statistics

```cpp
auto state = encoder::getState(sessionID);
auto stats = encoder::getStats(sessionID);
auto error = encoder::getLastError(sessionID);
```

Always check each `geode::Result` before calling `unwrap()`.

### 6. Protect stream keys

Treat stream keys as passwords:
- Never hard-code a real stream key.
- Never print it or include it in logs/crash reports.
- Ask the user for it at runtime and avoid persistent plaintext storage.
- Clear temporary copies and destroy the session when finished.

## Building

Requirements:
- Geode SDK compatible with `mod.json`
- Geode CLI
- CMake 3.21+
- C++23 compiler

Set `GEODE_SDK` to your SDK directory and run:

```sh
geode build
```

GitHub Actions builds Windows, macOS, iOS, Android 32-bit, and Android 64-bit package targets. A successful package build only confirms the current API layer compiles; it does not prove live streaming works on that platform.

## Project layout

```text
encoder-api/
├── .github/workflows/build.yml
├── include/EncoderAPI.hpp
├── src/main.cpp
├── CMakeLists.txt
├── mod.json
└── README.md
```

## Compatibility

- Geode: `6.1.0`
- Geometry Dash target: `2.2091`
- API version: `1` (unstable)
- RTMP/RTMPS media backend: not implemented
