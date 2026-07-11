#pragma once
#include <string>

struct Config {
    std::wstring voiceEnglish = L"en-US-AriaNeural";
    std::wstring voiceKorean = L"ko-KR-SunHiNeural";
    std::wstring rate = L"+0%";
    std::wstring pitch = L"+0Hz";
};

Config LoadConfig(const std::wstring& path);
