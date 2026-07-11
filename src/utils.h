#pragma once
#include <string>
#include <vector>

std::wstring GenerateUUID();
std::vector<std::wstring> ChunkText(const std::wstring& text, size_t maxLen = 3000);
bool IsKoreanText(const std::wstring& text);
std::string WideToUtf8(const std::wstring& wide);
std::wstring Utf8ToWide(const std::string& utf8);
