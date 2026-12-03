# Encoder API

A reusable, general-purpose audio/video encoding API for Geode mods and other compatible native applications.

**Project ID:** `voidcat.encoder-api`

The API is not tied to Geometry Dash streaming. Any compatible mod can submit video frames and audio samples, choose an encoder configuration, and select an output destination.

## Design

Encoder API separates three things:

1. **Media input** — video frames and audio samples supplied by the calling mod/application.
2. **Encoding** — selectable video/audio codecs and configuration.
3. **Output** — file, memory buffer, or a live network destination such as RTMP/RTMPS.

GD Stream is one client of this API. It captures Geometry Dash and submits its media to Encoder API. Other mods can use the same API for recordings, conversions, clips, or live streams without depending on GD Stream.

## API capabilities planned

- Video: H.264, H.265, VP9, AV1
- Audio: AAC, Opus, MP3, PCM
- Input: RGBA8 video frames and interleaved float32 PCM audio
- Output: file, memory, RTMP, RTMPS
- Session lifecycle, state/error reporting, and encoding statistics
- Timestamped media submission for audio/video synchronization

Codec availability will depend on the encoder backend and target platform. The API must report unsupported codecs/output types rather than pretending they work.

## Current implementation status

<blockquote>
**Early development.** The current code defines the generic API, validates encoder configuration, manages encoder sessions, and exposes media submission functions. It does **not** yet contain actual codec implementations or output/muxing backends. `startEncoder()` returns an explicit backend-unavailable error. No video or audio is encoded or written yet.
</blockquote>

Still required:
- Real video and audio encoder backends
- Container/muxer support for file output
- Memory output callbacks/buffers
- RTMP and RTMPS network output with TLS
- Platform-specific hardware acceleration and software fallback
- Timestamp synchronization, queues/backpressure, and error handling
- Automated tests using generated sample media

## Use from another Geode mod

Add the runtime dependency to your mod's `mod.json`:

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

Include the public header:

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

This example demonstrates the intended API shape; it cannot encode yet until a backend is added.

## Output examples

File:
```cpp
config.outputType = encoder::OutputType::File;
config.output = "capture.mp4";
```

Memory:
```cpp
config.outputType = encoder::OutputType::Memory;
```

RTMP:
```cpp
config.outputType = encoder::OutputType::RTMP;
config.output = "rtmp://ingest.example/app";
config.streamKey = streamKey;
```

RTMPS:
```cpp
config.outputType = encoder::OutputType::RTMPS;
config.output = "rtmps://ingest.example/app";
config.streamKey = streamKey;
```

Never hard-code or log real stream keys. Secure credential entry/storage is part of the remaining work.

## Build

Requirements: compatible Geode SDK, Geode CLI, CMake 3.21+, and a C++23 compiler.

```sh
geode build
```

GitHub Actions currently targets Windows, macOS, iOS, Android 32-bit, and Android 64-bit. A successful build only confirms the API layer compiles; it does not confirm that a platform can encode media.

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
