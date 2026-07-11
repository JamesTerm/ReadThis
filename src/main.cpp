#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include "edge_tts.h"
#include "audio_player.h"
#include "config.h"
#include "utils.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")

// Dark mode support
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

static bool g_darkMode = false;
static HBRUSH g_hBrushBg = nullptr;
static COLORREF g_clrBg = RGB(255, 255, 255);
static COLORREF g_clrText = RGB(0, 0, 0);

static bool IsDarkModeEnabled() {
    // Check registry for apps dark mode preference
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD val = 1, size = sizeof(val);
        RegQueryValueExW(hKey, L"AppsUseLightTheme", nullptr, nullptr, (BYTE*)&val, &size);
        RegCloseKey(hKey);
        return val == 0;
    }
    // Also check high contrast
    HIGHCONTRAST hc = { sizeof(hc) };
    SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0);
    if (hc.dwFlags & HCF_HIGHCONTRASTON) {
        // High contrast is on - use system colors
        return GetSysColor(COLOR_WINDOW) < RGB(128, 128, 128);
    }
    return false;
}

static void SetupColors() {
    g_darkMode = IsDarkModeEnabled();
    if (g_darkMode) {
        g_clrBg = GetSysColor(COLOR_WINDOW);
        g_clrText = GetSysColor(COLOR_WINDOWTEXT);
        // If system colors aren't dark enough (non-HC dark mode), use manual dark
        if (g_clrBg > RGB(128, 128, 128)) {
            g_clrBg = RGB(30, 30, 30);
            g_clrText = RGB(230, 230, 230);
        }
    } else {
        g_clrBg = GetSysColor(COLOR_WINDOW);
        g_clrText = GetSysColor(COLOR_WINDOWTEXT);
    }
    if (g_hBrushBg) DeleteObject(g_hBrushBg);
    g_hBrushBg = CreateSolidBrush(g_clrBg);
}

// Control IDs
#define IDC_TEXTAREA  101
#define IDC_PLAY      102
#define IDC_STOP      103
#define IDC_STATUS    104

// Custom messages
#define WM_TTS_DONE   (WM_USER + 1)
#define WM_TTS_ERROR  (WM_USER + 2)

static HWND g_hWnd = nullptr;
static HWND g_hTextArea = nullptr;
static HWND g_hPlayBtn = nullptr;
static HWND g_hStopBtn = nullptr;
static HWND g_hStatus = nullptr;

static AudioPlayer g_player;
static Config g_config;
static std::atomic<bool> g_cancelFlag{false};
static std::thread g_ttsThread;
static std::wstring g_tempFile;
static std::wstring g_lastError;

static void SetStatus(const wchar_t* text) {
    SetWindowTextW(g_hStatus, text);
}

static void EnableControls(bool playing) {
    EnableWindow(g_hPlayBtn, !playing);
    EnableWindow(g_hStopBtn, playing);
}

static void DoTTS(std::wstring text, HWND hwnd) {
    // Determine voice based on text content
    bool korean = IsKoreanText(text);
    const std::wstring& voice = korean ? g_config.voiceKorean : g_config.voiceEnglish;

    // Chunk text if needed
    auto chunks = ChunkText(text);
    std::vector<uint8_t> allAudio;

    for (size_t i = 0; i < chunks.size(); ++i) {
        if (g_cancelFlag.load()) return;

        std::wstring errMsg;
        auto data = EdgeTTSSynthesize(chunks[i], voice, g_config.rate, g_config.pitch, (bool*)&g_cancelFlag, &errMsg);
        if (data.empty()) {
            g_lastError = errMsg;
            PostMessage(hwnd, WM_TTS_ERROR, 0, 0);
            return;
        }
        allAudio.insert(allAudio.end(), data.begin(), data.end());
    }

    if (g_cancelFlag.load()) return;

    // Write to temp file
    wchar_t tempPath[MAX_PATH];
    GetTempPathW(MAX_PATH, tempPath);
    g_tempFile = std::wstring(tempPath) + L"readthis_audio.mp3";

    HANDLE hFile = CreateFileW(g_tempFile.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        PostMessage(hwnd, WM_TTS_ERROR, 0, 0);
        return;
    }
    DWORD written;
    WriteFile(hFile, allAudio.data(), (DWORD)allAudio.size(), &written, nullptr);
    CloseHandle(hFile);

    PostMessage(hwnd, WM_TTS_DONE, 0, 0);
}

static void OnPlay() {
    // Get text from textarea
    int len = GetWindowTextLengthW(g_hTextArea);
    if (len == 0) {
        SetStatus(L"No text to read.");
        return;
    }

    std::wstring text(len + 1, 0);
    GetWindowTextW(g_hTextArea, text.data(), len + 1);
    text.resize(len);

    // Stop previous
    g_player.Stop();
    g_cancelFlag = false;

    // Wait for previous thread
    if (g_ttsThread.joinable()) g_ttsThread.join();

    EnableControls(true);
    SetStatus(L"Generating speech...");

    g_ttsThread = std::thread(DoTTS, text, g_hWnd);
}

static void OnStop() {
    g_cancelFlag = true;
    g_player.Stop();
    EnableControls(false);
    SetStatus(L"Stopped.");
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        // Setup dark mode colors
        SetupColors();

        // Enable dark title bar
        BOOL darkValue = g_darkMode ? TRUE : FALSE;
        DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkValue, sizeof(darkValue));

        // Create text area
        g_hTextArea = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
            10, 10, 560, 300, hwnd, (HMENU)IDC_TEXTAREA, nullptr, nullptr);

        // Set a nicer font
        HFONT hFont = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        SendMessage(g_hTextArea, WM_SETFONT, (WPARAM)hFont, TRUE);

        // Play button
        g_hPlayBtn = CreateWindowW(L"BUTTON", L"Play",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            10, 320, 100, 35, hwnd, (HMENU)IDC_PLAY, nullptr, nullptr);
        SendMessage(g_hPlayBtn, WM_SETFONT, (WPARAM)hFont, TRUE);

        // Stop button
        g_hStopBtn = CreateWindowW(L"BUTTON", L"Stop",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            120, 320, 100, 35, hwnd, (HMENU)IDC_STOP, nullptr, nullptr);
        SendMessage(g_hStopBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
        EnableWindow(g_hStopBtn, FALSE);

        // Status label
        g_hStatus = CreateWindowW(L"STATIC", L"Ready. Paste text and click Play.",
            WS_CHILD | WS_VISIBLE,
            10, 365, 560, 25, hwnd, (HMENU)IDC_STATUS, nullptr, nullptr);
        SendMessage(g_hStatus, WM_SETFONT, (WPARAM)hFont, TRUE);

        return 0;
    }

    case WM_SIZE: {
        RECT rc;
        GetClientRect(hwnd, &rc);
        int w = rc.right - rc.left;
        int h = rc.bottom - rc.top;
        int margin = 10;
        int btnH = 35;
        int statusH = 25;
        int textH = h - btnH - statusH - margin * 4;

        MoveWindow(g_hTextArea, margin, margin, w - margin * 2, textH, TRUE);
        MoveWindow(g_hPlayBtn, margin, margin + textH + margin, 100, btnH, TRUE);
        MoveWindow(g_hStopBtn, margin + 110, margin + textH + margin, 100, btnH, TRUE);
        MoveWindow(g_hStatus, margin, margin + textH + margin + btnH + margin, w - margin * 2, statusH, TRUE);
        return 0;
    }

    case WM_COMMAND:
        if (LOWORD(wParam) == IDC_PLAY) OnPlay();
        else if (LOWORD(wParam) == IDC_STOP) OnStop();
        return 0;

    case WM_TTS_DONE:
        if (!g_cancelFlag.load()) {
            if (g_player.PlayMP3File(g_tempFile)) {
                SetStatus(L"Playing...");
            } else {
                SetStatus(L"Error: Failed to play audio.");
                EnableControls(false);
            }
        }
        return 0;

    case WM_TTS_ERROR: {
        std::wstring msg = L"Error: " + g_lastError;
        SetStatus(msg.c_str());
        EnableControls(false);
        return 0;
    }

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, g_clrText);
        SetBkColor(hdc, g_clrBg);
        return (LRESULT)g_hBrushBg;
    }

    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam;
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect(hdc, &rc, g_hBrushBg);
        return 1;
    }

    case WM_SETTINGCHANGE: {
        // Re-check dark mode when system settings change
        SetupColors();
        BOOL darkValue = g_darkMode ? TRUE : FALSE;
        DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkValue, sizeof(darkValue));
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    }

    case WM_DESTROY:
        g_cancelFlag = true;
        g_player.Stop();
        if (g_ttsThread.joinable()) g_ttsThread.join();
        // Clean up temp file
        if (!g_tempFile.empty()) DeleteFileW(g_tempFile.c_str());
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
    // Load config
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring dir(exePath);
    dir = dir.substr(0, dir.find_last_of(L'\\') + 1);
    g_config = LoadConfig(dir + L"config.json");

    // Init common controls
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    // Register window class
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ReadThisClass";
    wc.hIcon = LoadIcon(hInstance, L"IDI_APPICON");
    wc.hIconSm = LoadIcon(hInstance, L"IDI_APPICON");
    RegisterClassExW(&wc);

    // Create window
    g_hWnd = CreateWindowExW(0, L"ReadThisClass", L"ReadThis - Text to Speech",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 600, 430,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    // Message loop
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}
