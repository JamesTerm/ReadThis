# ReadThis - Design Document

## Overview
A minimal Win32 desktop application that converts pasted text to speech using Microsoft Edge's TTS service (free, no API key required, high-quality voices with Korean support).

## Architecture

```
+---------------------+      WebSocket/HTTPS      +---------------------------+
|   Win32 GUI App     | -----------------------> | api.msedgeservices.com   |
|                     |                           | (Edge TTS service)        |
| - Text area (edit)  | <----------------------- |                           |
| - Play button       |     audio/mp3 chunks      +---------------------------+
| - Stop button       |
+---------------------+
```

## Components

### 1. GUI (Win32 API)
- **Main window** with simple layout:
  - Multi-line edit control (text area) for pasting/editing text
  - "Play" button - sends text to TTS and plays result
  - "Stop" button - halts playback immediately
- Standard Win32 CreateWindowEx, message loop
- Unicode support (for Korean text input)

### 2. TTS Engine - Edge TTS
- **How it works**: Microsoft Edge's "Read Aloud" feature uses a WebSocket-based TTS service that is free and requires no API key. We replicate the same protocol.
- **Endpoint**: `wss://api.msedgeservices.com/tts/cognitiveservices/websocket/v1`
- **Query params**: `?Ocp-Apim-Subscription-Key=<token>&ConnectionId=<uuid>&Sec-MS-GEC=<token>&Sec-MS-GEC-Version=1-143.0.3650.75`
- **Protocol**:
  1. Open WebSocket connection with Edge-like headers
  2. Send SSML configuration message (voice, pitch, rate)
  3. Send SSML with text content
  4. Receive binary audio data chunks
  5. Concatenate chunks into MP3 file
- **No authentication required** - uses a fixed trusted client token (same as Edge browser)

### 3. Voice Selection
- **English**: `en-US-AriaNeural`, `en-US-GuyNeural`, etc.
- **Korean**: `ko-KR-SunHiNeural` (female), `ko-KR-InJoonNeural` (male)
- Voice auto-selection based on detected script, or user override

### 4. Audio Playback
- Write received MP3 data to temp file
- Play via MCI (mciSendString) - simplest MP3 playback on Windows
- Stop = MCI stop + close command
- Clean up temp files after playback

### 5. Configuration
- **Config file**: `config.json` in app directory
  ```json
  {
    "voice_english": "en-US-AriaNeural",
    "voice_korean": "ko-KR-SunHiNeural",
    "rate": "+0%",
    "pitch": "+0Hz"
  }
  ```
- No secrets needed - no API key required

## Language Support
- Korean and English work out of the box
- Auto-detect based on Unicode ranges (Hangul = Korean voice, otherwise English)
- User can override voice in config

## Text Length Handling
- Edge TTS handles long text well but we chunk at ~3000 chars at sentence boundaries for reliability
- Synthesize chunks sequentially, concatenate their MP3 data, then play the combined audio

## Portability
- Single executable + optional config file
- No installer, no API keys, no accounts needed
- Copy folder to any Windows machine and run

## Build System
- CMake with MSVC
- Dependencies: Windows SDK only (WinHTTP for WebSocket, MCI for audio, Win32 for GUI)
- No external libraries required

## Current File Structure
```
ReadThis/
  src/
    main.cpp           - Entry point, window creation, message loop
    edge_tts.cpp/h     - WebSocket client for Edge TTS service
    audio_player.cpp/h - MCI-based audio playback
    config.cpp/h       - Config file loading
    utils.cpp/h        - UUID generation, text chunking, language detection
  config.json          - Voice and settings (optional)
  CMakeLists.txt       - Build configuration
  docs/
    design.md          - This file
    roadmap.md         - Feature roadmap
    history.md         - Project history
    journal/           - Dated technical findings
  Agent_Session_Notes.md
  AGENTS.md            - Repository-specific working guidance
  .gitignore
```

## Technical Notes
- WinHTTP supports WebSockets natively since Windows 8
- The trusted client token is publicly known and stable (used by edge-tts Python lib and others)
- The current endpoint migration changes the host, WebSocket path, and client-token query parameter. ReadThis retains the existing Sec-MS-GEC v1 generation and message protocol; this was verified with the current service but remains an undocumented interface.
- SSML format required for voice/rate/pitch control
- Audio comes as binary WebSocket frames with a header prefix to strip

## Security Considerations
- No secrets to manage
- HTTPS/WSS for all communication
- Temp audio files cleaned up after playback
