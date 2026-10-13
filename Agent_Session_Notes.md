# Agent Session Notes - ReadThis

## General Rules
- Always update session notes and docs when significant decisions are made
- Keep design docs in sync with actual implementation
- Commit working states before attempting risky changes
- Prefer simplicity over cleverness in first iterations
- Document API keys/secrets handling - never commit secrets to source
- Test on target platforms before marking features complete
- When resuming sessions, read this file first for context

## Project Summary
**ReadThis** - A simple Win32 desktop application that reads text aloud using Microsoft Edge's online TTS service, with no API key.

## Key Decisions
| Date | Decision | Rationale |
|------|----------|-----------|
| 2026-05-05 | Use Edge TTS (free, no API key) | No account/payment needed, high quality, Korean support |
| 2026-05-05 | Target Win32 C++ | User preference, native platform |
| 2026-05-05 | Support Korean language | User requirement |

## Current State
- Phase: Implemented Win32 Edge TTS client; investigating cross-machine HTTP 403 WebSocket handshake failures
- Next Step: If the cross-machine HTTP 403 recurs, continue investigating the Edge TTS handshake; the app currently reports the status code without extra response text

## Recent Findings
- 2026-10-13: The Edge TTS request uses the same `speech.platform.bing.com` endpoint, trusted token, and Edge 143 Sec-MS-GEC version currently used by upstream `edge-tts`; an obsolete version pin is not an evident explanation for the reported 403.
- 2026-10-13: Handshake failures report HTTP status only. A 403 can have multiple remote causes; the current app does not expose response details.

## User and Language Preferences
- Accept Unicode input for speech, including Korean. Preserve text through the Windows UI and convert explicitly to UTF-8 for the TTS network protocol; never substitute characters based on the active Windows code page.
- The user's friend 금자 collaborates by exchanging notes. Treat her notes as useful input alongside repository evidence and the user's direction. Preserve her name in Korean UTF-8; she/her pronouns are welcome.

## Environment Notes
- Should work across multiple Windows machines; Edge TTS access is independent of a GitHub Copilot account.
- Platform: Windows (Win32)
