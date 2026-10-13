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
- Phase: Edge TTS endpoint migrated; user confirmed the fix works
- Next Step: No follow-up required unless the service fails again; keep v2 authentication and connection pooling out unless evidence establishes a need

## Recent Findings
- 2026-10-13: Migrated the Edge TTS host/path/client-key parameter while retaining v1 token generation. WinHTTP synthesized seven sequential Korean chunks and MCI completed playback; the user then confirmed the fix. Details and limitations are in [`docs/journal/2026-10-13-edge-tts-endpoint-403.md`](docs/journal/2026-10-13-edge-tts-endpoint-403.md).
- ReadThis opens one fresh WebSocket per `ChunkText` chunk (default maximum 3,000 wide characters), and chunks are synthesized sequentially. No 429 behavior has been observed in ReadThis.

## User and Language Preferences
- Accept Unicode input for speech, including Korean. Preserve text through the Windows UI and convert explicitly to UTF-8 for the TTS network protocol; never substitute characters based on the active Windows code page.
- 금자 collaborates by exchanging notes. Treat her notes as useful input alongside repository evidence and the user's direction. Preserve her name in Korean UTF-8; she/her pronouns are welcome.

## Environment Notes
- Should work across multiple Windows machines; Edge TTS access is independent of a GitHub Copilot account.
- Platform: Windows (Win32)
