# Encoder API

# note both mods were made by ai
A reusable, general-purpose audio/video encoding API for Geode mods and other compatible native applications.

**Project ID:** `voidcat.encoder-api`

Encoder API is deliberately independent of Geometry Dash capture and GD Stream. Any compatible client can submit video frames and audio samples and select an output destination. GD Stream is simply one client.

## Architecture

- **Media input:** timestamped video frames and audio samples supplied by the caller.
- **Encoding:** selectable codecs and encoder settings, implemented by pluggable platform/backend code.
- **Output:** file/container, memory, or live RTMP/RTMPS output.

The API should not require a Geode dependency for generic media processing beyond Geode's API-distribution mechanism. UI-specific helpers such as Node IDs belong in the client mod that actually modifies Geometry Dash menus.

## Intended capabilities

- Video input: RGBA8 frames
- Audio input: interleaved float32 PCM
- Video codecs: H.264, H.265, VP9, AV1 (backend/platform dependent)
- Audio codecs: AAC, Opus, MP3, PCM (backend/platform dependent)
- Outputs: file, memory, RTMP, RTMPS
- Session lifecycle, state/error reporting, statistics, and timestamped A/V submission

Unsupported codecs and outputs must return explicit errors. The public API is not a promise that every codec is available on every platform.

## Current implementation status

> **Early development.** The current code defines the generic API, validates configuration, manages encoder sessions, and exposes media submission functions. It does **not** yet contain actual codec implementations, muxers, or output backends. `startEncoder()` currently returns an explicit backend-unavailable error. No media is encoded or transmitted yet.

Still required:
- Real video and audio encoder backends
- Container muxers for file output
- Memory output callbacks/buffers
- RTMP and RTMPS transport with TLS
- Platform hardware acceleration and software fallback
- Timestamp synchronization, bounded queues/backpressure, and error handling
- Automated tests with generated sample media

## Use from another Geode mod

Add Encoder API as a required dependency in the client's `mod.json`:

```json
{
  "dependencies": {
    "voidcat.encoder-api": ">=v0.1.0"
  }
}
```

Geode CLI 1.4+ automatically installs dependency headers and linkable files from the Geode dependency package when configured. Include the public header:

```cpp
#include <voidcat.encoder-api/include/EncoderAPI.hpp>
```

Create an encoder:

```cpp
encoder::EncoderConfig config;
config.outputType = encoder::OutputType::File;
config.output = "recording.mp4";
config.width = 1920;
config.height = 1080;
config.fps = 60;
config.videoCodec = encoder::VideoCodec::H264;
config.audioCodec = encoder::AudioCodec::AAC;

auto created = encoder::createEncoder(config);
if (created.isErr()) {
    // Handle configuration error.
    return;
}

auto encoderID = created.unwrap();
auto started = encoder::startEncoder(encoderID);
if (started.isErr()) {
    auto error = encoder::getEncoderError(encoderID);
    // Handle backend/initialization error.
    encoder::destroyEncoder(encoderID);
    return;
}

// Submit RGBA frames and interleaved float32 PCM samples here.
// Timestamps are microseconds.

encoder::stopEncoder(encoderID);
encoder::destroyEncoder(encoderID);
```

This demonstrates the intended API shape. Encoding remains unavailable until a backend is implemented and linked.

## Output configuration examples

```cpp
// File output
config.outputType = encoder::OutputType::File;
config.output = "capture.mp4";

// Memory output
config.outputType = encoder::OutputType::Memory;

// RTMP output
config.outputType = encoder::OutputType::RTMP;
config.output = "rtmp://ingest.example/app";
config.streamKey = streamKey;

// RTMPS output
config.outputType = encoder::OutputType::RTMPS;
config.output = "rtmps://ingest.example/app";
config.streamKey = streamKey;
```

Never hard-code or log real stream keys. Secure credential entry/storage is part of the remaining work.

## Dependencies

Encoder API itself does not depend on Node IDs or other UI mods: it is a general media API. A client that modifies Geometry Dash menus should add only the helpers it uses. GD Stream uses:

- `voidcat.encoder-api` — generic encoding API
- `geode.node-ids` — stable IDs for locating existing Geometry Dash menu nodes

This avoids making every media-processing client install a Geometry Dash UI helper.

## Build

Requirements: compatible Geode SDK, Geode CLI, CMake 3.21+, and a C++23 compiler.

```sh
geode build
```

GitHub Actions targets Windows, macOS, iOS, Android 32-bit, and Android 64-bit. A successful build only confirms that the API layer compiles; it does not confirm that a platform can encode media.

## Project structure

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

- Geode SDK: 6.1.0
- Geometry Dash target: 2.2091
- Encoder API interface version: 2
- Encoding backends: not implemented yet
