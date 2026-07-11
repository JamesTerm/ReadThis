#include "audio_player.h"
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

bool AudioPlayer::PlayMP3File(const std::wstring& filePath) {
    Stop(); // Stop any current playback

    std::wstring cmd = L"open \"" + filePath + L"\" type mpegvideo alias " + m_alias;
    MCIERROR err = mciSendStringW(cmd.c_str(), nullptr, 0, nullptr);
    if (err != 0) return false;

    cmd = L"play " + m_alias;
    err = mciSendStringW(cmd.c_str(), nullptr, 0, nullptr);
    if (err != 0) {
        mciSendStringW((L"close " + m_alias).c_str(), nullptr, 0, nullptr);
        return false;
    }
    m_playing = true;
    return true;
}

void AudioPlayer::Stop() {
    if (m_playing) {
        mciSendStringW((L"stop " + m_alias).c_str(), nullptr, 0, nullptr);
        mciSendStringW((L"close " + m_alias).c_str(), nullptr, 0, nullptr);
        m_playing = false;
    }
}

bool AudioPlayer::IsPlaying() const {
    if (!m_playing) return false;
    wchar_t status[64] = {};
    std::wstring cmd = L"status " + m_alias + L" mode";
    MCIERROR err = mciSendStringW(cmd.c_str(), status, 64, nullptr);
    if (err != 0) return false;
    return wcscmp(status, L"playing") == 0;
}

AudioPlayer::~AudioPlayer() {
    Stop();
}
