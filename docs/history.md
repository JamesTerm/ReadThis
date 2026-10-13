# ReadThis - Project History

## 2026-05-05 - Project Inception
- Created project structure and documentation
- Started with GitHub Copilot/OpenAI TTS; selected Microsoft Edge TTS on 2026-05-05 for free service without an API key
- Requirements: text area, play/stop, Korean support, portable across machines
- Design document completed

## 2026-10-13 - Edge TTS Endpoint Migration
- Updated the WebSocket host, path, and client-token query parameter to the current Edge TTS endpoint; retained the existing Sec-MS-GEC v1 algorithm, SSML messages, and audio handling.
- Verified with the production WinHTTP synthesis code: seven sequential Korean chunks synthesized, combined into an MP3, and played to completion.
- The user confirmed that the endpoint migration fixed the reported issue.
- This service is undocumented and may change; the probe confirms current behavior, not a supported compatibility guarantee.
- Investigation details: [Edge TTS HTTP 403 and Endpoint Migration](journal/2026-10-13-edge-tts-endpoint-403.md).
