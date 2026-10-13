# ReadThis - Roadmap

## v0.1 - Minimum Viable Product
- [x] Basic Win32 window with text area, Play, and Stop buttons
- [x] Optional configuration for English/Korean voices, rate, and pitch (no API key)
- [x] Microsoft Edge TTS integration via WinHTTP WebSocket
- [x] MP3 playback via MCI and Stop functionality
- [x] Sequential text chunk synthesis for long content
- [x] Unicode input, including Korean, with explicit UTF-8 network encoding
- [x] Migrate the Edge TTS host, path, and client-key parameter after the legacy endpoint began returning HTTP 403

## v0.2 - Quality of Life
- [ ] Voice selection controls
- [ ] Speed and pitch controls
- [x] Basic status text during generation/playback
- [ ] Remember window position/size

## v0.3 - Advanced
- [ ] Streaming playback (play while downloading)
- [ ] File open/save for text
- [ ] Highlight currently-speaking chunk
- [ ] Keyboard shortcuts (Ctrl+Enter to play, Escape to stop)

## Future Ideas
- Clipboard monitoring mode (auto-read copied text)
- System tray operation
- Multiple voice profiles
- Cost tracking / usage stats
