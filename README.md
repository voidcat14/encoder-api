# Encoder API

A Geode API mod for encoding video and audio and sending live streams to RTMP and RTMPS ingest servers. It is being developed for GD Stream, but is intended to be reusable by other Geode mods.

> **Development status:** The repository is being initialized. The API shown below is the planned integration shape, not a released or currently compilable interface. The exact header names and method signatures will be updated when the implementation lands.

## Planned features

- RTMP and RTMPS streaming transports
- H.264 video encoding
- AAC audio encoding
- Hardware encoding when supported, with a software fallback where available
- Start/stop controls, stream state, statistics, and error callbacks
- A reusable interface so other Geode mods do not need to implement their own streaming backend

## Using Encoder API in Your Own Mod

Encoder API is designed to be a dependency of another Geode mod. Your mod will configure a stream, create a session, send captured video/audio data to it, and stop the session when streaming ends.

### 1. Add Encoder API as a dependency

Once Encoder API has a published Geode package, add its mod ID to your mod's mod.json dependencies. The planned mod ID is voidcat.encoder-api.

```json
{
  "dependencies": {
    "voidcat.encoder-api": {
      "version": "*",
      "importance": "required"
    }
  }
}
```

Use a released version constraint instead of * when your mod needs a specific compatible API version.

### 2. Include the API header

The planned public header is:

```cpp
#include <EncoderAPI.hpp>
```

### 3. Create and manage a stream

The following illustrates the intended workflow. It is pseudocode for the planned API and will be replaced with a compile-tested example when the public interface is finalized.

```cpp
// Planned API example — not compilable yet.
encoder::StreamConfig config;
config.url = "rtmps://live.example.com/app";
config.streamKey = getStreamKeySecurely();
config.video.width = 1280;
config.video.height = 720;
config.video.fps = 60;
config.video.bitrate = 4500000;

auto session = encoder::StreamSession::create(config);

session->setStateCallback([](encoder::StreamState state) {
    // Update your mod's UI when the stream state changes.
});

session->setErrorCallback([](const encoder::StreamError& error) {
    // Show a useful error message in your mod.
});

session->start();

// Send captured video frames and audio samples to the session here.

// When the user stops streaming:
session->stop();
```

### 4. Handle stream keys safely

Treat stream keys like passwords:
- Do not hard-code a real stream key in source code.
- Do not print stream keys in logs or error messages.
- Do not include stream keys in crash reports.
- Let the user enter and store their key using an appropriate secure settings mechanism.

### 5. Check compatibility

The API is still under development. Platform support, dependency packaging, exact method signatures, and minimum compatible versions will be documented here as they are implemented. Do not ship a mod that depends on this API until a compatible release is available.

## Development

This repository is under active development. Build instructions and platform-specific dependency notes will be added as the implementation is established.
