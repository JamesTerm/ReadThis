#pragma once
#include <string>

class AudioPlayer {
public:
    bool PlayMP3File(const std::wstring& filePath);
    void Stop();
    bool IsPlaying() const;
    ~AudioPlayer();
private:
    bool m_playing = false;
    std::wstring m_alias = L"ReadThisAudio";
};
