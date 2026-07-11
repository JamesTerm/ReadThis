#pragma once
#include <string>
#include <vector>
#include <functional>

// Callback: called with audio data chunks (MP3). Return false to abort.
using AudioDataCallback = std::function<bool(const std::vector<uint8_t>& data)>;

// Synthesize text to MP3 audio using Edge TTS service.
// voice: e.g. "en-US-AriaNeural" or "ko-KR-SunHiNeural"
// rate: e.g. "+0%" or "+20%"
// pitch: e.g. "+0Hz"
// Returns complete MP3 data, or empty on failure.
std::vector<uint8_t> EdgeTTSSynthesize(
    const std::wstring& text,
    const std::wstring& voice,
    const std::wstring& rate,
    const std::wstring& pitch,
    bool* cancelFlag = nullptr,
    std::wstring* errorOut = nullptr
);
