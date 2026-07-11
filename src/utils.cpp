#include "utils.h"
#include <windows.h>
#include <rpc.h>

std::wstring GenerateUUID() {
    UUID uuid;
    UuidCreate(&uuid);
    RPC_WSTR str;
    UuidToStringW(&uuid, &str);
    std::wstring result((wchar_t*)str);
    RpcStringFreeW(&str);
    // Remove dashes
    std::wstring clean;
    for (auto c : result) {
        if (c != L'-') clean += c;
    }
    return clean;
}

std::vector<std::wstring> ChunkText(const std::wstring& text, size_t maxLen) {
    std::vector<std::wstring> chunks;
    if (text.empty()) return chunks;

    size_t pos = 0;
    while (pos < text.size()) {
        if (pos + maxLen >= text.size()) {
            chunks.push_back(text.substr(pos));
            break;
        }
        // Find sentence boundary near maxLen
        size_t end = pos + maxLen;
        size_t breakAt = end;
        // Look backwards for sentence-ending punctuation
        for (size_t i = end; i > pos + maxLen / 2; --i) {
            wchar_t c = text[i];
            if (c == L'.' || c == L'!' || c == L'?' || c == L'\n' ||
                c == 0x3002 || c == 0xFF01 || c == 0xFF1F) { // Korean/CJK punctuation
                breakAt = i + 1;
                break;
            }
        }
        chunks.push_back(text.substr(pos, breakAt - pos));
        pos = breakAt;
    }
    return chunks;
}

bool IsKoreanText(const std::wstring& text) {
    int korean = 0, total = 0;
    for (wchar_t c : text) {
        if (c > 127) {
            total++;
            // Hangul syllables U+AC00-U+D7AF, Jamo U+1100-U+11FF, Compat Jamo U+3130-U+318F
            if ((c >= 0xAC00 && c <= 0xD7AF) ||
                (c >= 0x1100 && c <= 0x11FF) ||
                (c >= 0x3130 && c <= 0x318F)) {
                korean++;
            }
        }
    }
    return total > 0 && korean > total / 2;
}

std::string WideToUtf8(const std::wstring& wide) {
    if (wide.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(), nullptr, 0, nullptr, nullptr);
    std::string result(len, 0);
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(), result.data(), len, nullptr, nullptr);
    return result;
}

std::wstring Utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(), nullptr, 0);
    std::wstring result(len, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(), result.data(), len);
    return result;
}
