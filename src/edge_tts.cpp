#include "edge_tts.h"
#include "utils.h"
#include <windows.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <string>
#include <vector>
#include <cstring>
#include <ctime>
#include <cstdio>

#pragma comment(lib, "crypt32.lib")

static const wchar_t* TRUSTED_CLIENT_TOKEN = L"6A5AA1D4EAFF4E9FB37E23D68491D6F4";
static const char* TRUSTED_CLIENT_TOKEN_A = "6A5AA1D4EAFF4E9FB37E23D68491D6F4";
static const wchar_t* WSS_HOST = L"speech.platform.bing.com";

static const long long WIN_EPOCH = 11644473600LL;

static std::wstring ErrorStr(const wchar_t* step, DWORD code) {
    wchar_t buf[256];
    swprintf_s(buf, L"%s failed: error %lu", step, code);
    return buf;
}

// Generate Sec-MS-GEC token (SHA256 of timestamp + trusted client token)
static std::string GenerateSecMsGec() {
    // Get current UTC time
    time_t now;
    time(&now);
    long long ticks = (long long)now;

    // Add Windows file time epoch offset
    ticks += WIN_EPOCH;

    // Round down to nearest 5 minutes
    ticks -= ticks % 300;

    // Convert to 100-nanosecond intervals
    ticks *= 10000000LL;

    // Build string to hash
    char tickStr[64];
    sprintf_s(tickStr, "%lld", ticks);
    std::string strToHash = std::string(tickStr) + TRUSTED_CLIENT_TOKEN_A;

    // SHA256 hash
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    CryptAcquireContextW(&hProv, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT);
    CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash);
    CryptHashData(hHash, (const BYTE*)strToHash.c_str(), (DWORD)strToHash.size(), 0);

    BYTE hashBytes[32];
    DWORD hashLen = 32;
    CryptGetHashParam(hHash, HP_HASHVAL, hashBytes, &hashLen, 0);

    CryptDestroyHash(hHash);
    CryptReleaseContext(hProv, 0);

    // Convert to uppercase hex
    char hex[65];
    for (int i = 0; i < 32; i++) {
        sprintf_s(hex + i * 2, 3, "%02X", hashBytes[i]);
    }
    hex[64] = 0;
    return std::string(hex);
}

// Generate random MUID (32 hex chars uppercase)
static std::string GenerateMUID() {
    BYTE bytes[16];
    HCRYPTPROV hProv = 0;
    CryptAcquireContextW(&hProv, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT);
    CryptGenRandom(hProv, 16, bytes);
    CryptReleaseContext(hProv, 0);

    char hex[33];
    for (int i = 0; i < 16; i++) {
        sprintf_s(hex + i * 2, 3, "%02X", bytes[i]);
    }
    hex[32] = 0;
    return std::string(hex);
}

static std::string BuildConfigMessage(const std::wstring& voice, const std::wstring& rate, const std::wstring& pitch) {
    std::string msg;
    msg += "Content-Type:application/json; charset=utf-8\r\n";
    msg += "Path:speech.config\r\n\r\n";
    msg += "{\"context\":{\"synthesis\":{\"audio\":{\"metadataoptions\":{\"sentenceBoundaryEnabled\":\"false\",\"wordBoundaryEnabled\":\"false\"},\"outputFormat\":\"audio-24khz-48kbitrate-mono-mp3\"}}}}";
    return msg;
}

static std::string BuildSSMLMessage(const std::wstring& text, const std::wstring& voice, 
                                     const std::wstring& rate, const std::wstring& pitch,
                                     const std::wstring& requestId) {
    std::string voiceUtf8 = WideToUtf8(voice);
    std::string rateUtf8 = WideToUtf8(rate);
    std::string pitchUtf8 = WideToUtf8(pitch);
    std::string textUtf8 = WideToUtf8(text);
    std::string reqId = WideToUtf8(requestId);

    // Escape XML special chars in text
    std::string escaped;
    for (char c : textUtf8) {
        switch (c) {
            case '&': escaped += "&amp;"; break;
            case '<': escaped += "&lt;"; break;
            case '>': escaped += "&gt;"; break;
            case '"': escaped += "&quot;"; break;
            case '\'': escaped += "&apos;"; break;
            default: escaped += c;
        }
    }

    std::string msg;
    msg += "X-RequestId:" + reqId + "\r\n";
    msg += "Content-Type:application/ssml+xml\r\n";
    msg += "Path:ssml\r\n\r\n";
    msg += "<speak version='1.0' xmlns='http://www.w3.org/2001/10/synthesis' xml:lang='en-US'>";
    msg += "<voice name='" + voiceUtf8 + "'>";
    msg += "<prosody pitch='" + pitchUtf8 + "' rate='" + rateUtf8 + "' volume='+0%'>";
    msg += escaped;
    msg += "</prosody></voice></speak>";
    return msg;
}

std::vector<uint8_t> EdgeTTSSynthesize(
    const std::wstring& text,
    const std::wstring& voice,
    const std::wstring& rate,
    const std::wstring& pitch,
    bool* cancelFlag,
    std::wstring* errorOut)
{
    std::vector<uint8_t> audioData;
    if (text.empty()) {
        if (errorOut) *errorOut = L"Empty text";
        return audioData;
    }

    auto setErr = [&](const wchar_t* step, DWORD code = 0) {
        if (errorOut) {
            if (code) *errorOut = ErrorStr(step, code);
            else *errorOut = step;
        }
    };

    // Generate DRM tokens
    std::string secMsGec = GenerateSecMsGec();
    std::string muid = GenerateMUID();

    // Build WebSocket URL path with Sec-MS-GEC
    std::wstring connId = GenerateUUID();
    std::wstring secMsGecW = Utf8ToWide(secMsGec);
    
    wchar_t path[1024];
    swprintf_s(path, L"/consumer/speech/synthesize/readaloud/edge/v1?TrustedClientToken=%s&ConnectionId=%s&Sec-MS-GEC=%s&Sec-MS-GEC-Version=1-143.0.3650.75",
               TRUSTED_CLIENT_TOKEN, connId.c_str(), secMsGecW.c_str());

    // Open WinHTTP session
    HINTERNET hSession = WinHttpOpen(
        L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/143.0.0.0 Safari/537.36 Edg/143.0.0.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) { setErr(L"WinHttpOpen", GetLastError()); return audioData; }

    HINTERNET hConnect = WinHttpConnect(hSession, WSS_HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) { setErr(L"WinHttpConnect", GetLastError()); WinHttpCloseHandle(hSession); return audioData; }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", path,
                                             nullptr, WINHTTP_NO_REFERER,
                                             WINHTTP_DEFAULT_ACCEPT_TYPES,
                                             WINHTTP_FLAG_SECURE);
    if (!hRequest) { setErr(L"WinHttpOpenRequest", GetLastError()); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return audioData; }

    // Set WebSocket upgrade option
    if (!WinHttpSetOption(hRequest, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, nullptr, 0)) {
        setErr(L"SetOption WebSocket", GetLastError());
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
        return audioData;
    }

    // Add headers matching Edge browser
    std::wstring muidW = Utf8ToWide(muid);
    std::wstring headers;
    headers += L"Pragma: no-cache\r\n";
    headers += L"Cache-Control: no-cache\r\n";
    headers += L"Origin: chrome-extension://jdiccldimpdaibmpdkjnbmckianbfold\r\n";
    headers += L"Accept-Encoding: gzip, deflate, br, zstd\r\n";
    headers += L"Accept-Language: en-US,en;q=0.9\r\n";
    headers += L"Cookie: muid=" + muidW + L";\r\n";
    WinHttpAddRequestHeaders(hRequest, headers.c_str(), -1L, WINHTTP_ADDREQ_FLAG_ADD);

    if (!WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, nullptr, 0, 0, 0)) {
        setErr(L"WinHttpSendRequest", GetLastError());
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
        return audioData;
    }

    if (!WinHttpReceiveResponse(hRequest, nullptr)) {
        setErr(L"WinHttpReceiveResponse", GetLastError());
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
        return audioData;
    }

    // Check HTTP status code
    DWORD statusCode = 0;
    DWORD statusSize = sizeof(statusCode);
    WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &statusSize, WINHTTP_NO_HEADER_INDEX);
    if (statusCode != 101) {
        wchar_t buf[128];
        swprintf_s(buf, L"HTTP status %lu (expected 101)", statusCode);
        setErr(buf);
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
        return audioData;
    }

    // Complete WebSocket upgrade
    HINTERNET hWebSocket = WinHttpWebSocketCompleteUpgrade(hRequest, 0);
    if (!hWebSocket) {
        setErr(L"WebSocketCompleteUpgrade", GetLastError());
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
        return audioData;
    }
    WinHttpCloseHandle(hRequest);

    // Send config message
    std::string configMsg = BuildConfigMessage(voice, rate, pitch);
    DWORD err = WinHttpWebSocketSend(hWebSocket, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,
                                      (void*)configMsg.c_str(), (DWORD)configMsg.size());
    if (err != ERROR_SUCCESS) { setErr(L"WebSocketSend config", err); goto cleanup; }

    // Send SSML message
    {
        std::wstring requestId = GenerateUUID();
        std::string ssmlMsg = BuildSSMLMessage(text, voice, rate, pitch, requestId);
        err = WinHttpWebSocketSend(hWebSocket, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,
                                    (void*)ssmlMsg.c_str(), (DWORD)ssmlMsg.size());
        if (err != ERROR_SUCCESS) { setErr(L"WebSocketSend SSML", err); goto cleanup; }
    }

    // Receive audio data
    {
        std::vector<uint8_t> buffer(65536);
        bool done = false;
        while (!done) {
            if (cancelFlag && *cancelFlag) break;

            DWORD bytesRead = 0;
            WINHTTP_WEB_SOCKET_BUFFER_TYPE bufType;
            err = WinHttpWebSocketReceive(hWebSocket, buffer.data(), (DWORD)buffer.size(), &bytesRead, &bufType);
            if (err != ERROR_SUCCESS) {
                setErr(L"WebSocketReceive", err);
                break;
            }

            if (bufType == WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE ||
                bufType == WINHTTP_WEB_SOCKET_BINARY_FRAGMENT_BUFFER_TYPE) {
                // Binary message: first 2 bytes are header length (big-endian)
                if (bytesRead > 2) {
                    uint16_t headerLen = ((uint16_t)buffer[0] << 8) | buffer[1];
                    if ((DWORD)(headerLen + 2) < bytesRead) {
                        audioData.insert(audioData.end(),
                                        buffer.begin() + 2 + headerLen,
                                        buffer.begin() + bytesRead);
                    }
                }
            } else if (bufType == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE ||
                       bufType == WINHTTP_WEB_SOCKET_UTF8_FRAGMENT_BUFFER_TYPE) {
                // Text message - check for turn.end
                std::string msg((char*)buffer.data(), bytesRead);
                if (msg.find("turn.end") != std::string::npos) {
                    done = true;
                }
            } else if (bufType == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) {
                done = true;
            }
        }
    }

    if (audioData.empty() && errorOut && errorOut->empty()) {
        setErr(L"No audio data received");
    }

cleanup:
    WinHttpWebSocketClose(hWebSocket, WINHTTP_WEB_SOCKET_SUCCESS_CLOSE_STATUS, nullptr, 0);
    WinHttpCloseHandle(hWebSocket);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return audioData;
}
