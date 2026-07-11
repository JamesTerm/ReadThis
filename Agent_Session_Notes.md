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
**ReadThis** - A simple Win32 desktop application that reads text aloud using AI text-to-speech via the GitHub Copilot / OpenAI TTS API.

## Key Decisions
| Date | Decision | Rationale |
|------|----------|-----------|
| 2026-05-05 | Use Edge TTS (free, no API key) | No account/payment needed, high quality, Korean support |
| 2026-05-05 | Target Win32 C++ | User preference, native platform |
| 2026-05-05 | Support Korean language | User requirement |

## Current State
- Phase: Design
- Next Step: Finalize design document, then implement

## Environment Notes
- Must work across multiple machines sharing the same GitHub Copilot account
- Platform: Windows (Win32)
