#include "config.h"
#include "utils.h"
#include <fstream>
#include <sstream>

// Minimal JSON parsing - just extract string values for known keys
static std::wstring ExtractJsonValue(const std::string& json, const std::string& key) {
    std::string search = "\"" + key + "\"";
    auto pos = json.find(search);
    if (pos == std::string::npos) return {};
    pos = json.find(':', pos);
    if (pos == std::string::npos) return {};
    pos = json.find('"', pos);
    if (pos == std::string::npos) return {};
    pos++;
    auto end = json.find('"', pos);
    if (end == std::string::npos) return {};
    return Utf8ToWide(json.substr(pos, end - pos));
}

Config LoadConfig(const std::wstring& path) {
    Config cfg;
    std::ifstream file(path);
    if (!file.is_open()) return cfg;

    std::stringstream ss;
    ss << file.rdbuf();
    std::string json = ss.str();

    auto v = ExtractJsonValue(json, "voice_english");
    if (!v.empty()) cfg.voiceEnglish = v;
    v = ExtractJsonValue(json, "voice_korean");
    if (!v.empty()) cfg.voiceKorean = v;
    v = ExtractJsonValue(json, "rate");
    if (!v.empty()) cfg.rate = v;
    v = ExtractJsonValue(json, "pitch");
    if (!v.empty()) cfg.pitch = v;

    return cfg;
}
