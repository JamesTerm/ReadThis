# Edge TTS HTTP 403 and Endpoint Migration

**Date:** 2026-10-13
**Status:** Minimal endpoint migration implemented and verified in a WinHTTP smoke run; the user confirmed the fix.

## Symptom

ReadThis began returning `HTTP status 403 (expected 101)` while opening its Edge TTS WebSocket. The user reported the same failure on multiple machines, with no corresponding local code changes.

On 2026-10-10, users of `edge-tts` reported the same 403 on the legacy service. The [community issue #490](https://github.com/rany2/edge-tts/issues/490) includes Edge 155 network captures showing a different host, path, client-key query parameter, Sec-MS-GEC version, and token format. This is evidence of an undocumented service change, not an official Microsoft compatibility notice.

## ReadThis Before the Change

`src/edge_tts.cpp` used:

- Host: `speech.platform.bing.com`
- Path: `/consumer/speech/synthesize/readaloud/edge/v1`
- Client-key parameter: `TrustedClientToken`
- Sec-MS-GEC version: `1-143.0.3650.75`
- Sec-MS-GEC: uppercase SHA-256 of the five-minute-rounded Windows file time plus the public trusted client token
- WinHTTP WebSocket upgrade, an Edge-like user agent, MUID cookie, and the existing speech configuration and SSML messages

`DoTTS` in `src/main.cpp` processes `ChunkText` output sequentially. Each call to `EdgeTTSSynthesize` opens a new WebSocket and closes it after that chunk. The default chunk limit is 3,000 wide characters.

## Controlled Experiments

### Endpoint and parameter comparison

A standalone .NET `ClientWebSocket` probe first compared the two service endpoints. The legacy endpoint returned HTTP 403. Changing to `api.msedgeservices.com/tts/cognitiveservices/websocket/v1` and renaming the key parameter to `Ocp-Apim-Subscription-Key`, while retaining the old Sec-MS-GEC algorithm and `1-143.0.3650.75`, returned HTTP 101. Sending ReadThis's existing speech configuration and SSML produced 16,128 audio payload bytes and a `turn.end` message.

This established a promising minimal variant, but the .NET client alone could not verify ReadThis's WinHTTP implementation.

### WinHTTP synthesis and playback

A temporary diagnostic executable compiled the production `EdgeTTSSynthesize`, `ChunkText`, and `AudioPlayer` sources. It used the migrated endpoint with the existing v1 token, headers, SSML, and binary-frame handling. The test text was Korean and was split into seven short chunks using the production chunking function with a smaller test limit. All seven sequential requests returned audio, yielding 146,016 combined bytes. MCI started playback of the concatenated MP3 and reported that playback completed.

The first run inside the sandbox stopped at `WinHttpSendRequest` with error 12029. The same probe succeeded when rerun with network access. This was an execution-environment network restriction, not a response from the TTS service.

The normal Debug application build also succeeded. Its post-build step printed that `pwsh.exe` was unavailable, but the build command returned success and produced `build/Debug/ReadThis.exe`. The subsequent Release build also succeeded and produced `build/Release/ReadThis.exe`; its post-build step printed the same `pwsh.exe` warning.

## Change Made

Only the host, WebSocket path, and client-key parameter changed in `src/edge_tts.cpp`:

- Host: `api.msedgeservices.com`
- Path: `/tts/cognitiveservices/websocket/v1`
- Client-key parameter: `Ocp-Apim-Subscription-Key`

The v1 Sec-MS-GEC generation and version, request headers, SSML, audio framing, chunk size, and sequential connection lifecycle were left unchanged. No 403 retries, 429 retry logic, connection pooling, or permanent diagnostic logging were added.

## Limits and Follow-up

- The successful WinHTTP run confirms current compatibility from this environment; Microsoft has not documented this endpoint as a supported contract, and other service regions may behave differently.
- Community reports describe a newer `2-155...` Sec-MS-GEC version and a `<16 hex>-<64 hex>` token. The v1 request succeeded in the controlled run, so the v2 token algorithm was not added without evidence that it is required.
- A new WebSocket is opened for every text chunk. The multi-chunk smoke run succeeded, but it does not establish a rate limit or test a long production-sized input.
- No 429 response has been observed in ReadThis. If one is observed, record the status and `Retry-After`; consider a bounded retry for 429 only. Do not blindly retry 403, which may represent an access-policy rejection.
- The temporary probe source and build directory were removed after verification. The controlled integration check is not a permanent automated test because it depends on the external service and Windows audio playback.
- The user confirmed the fix after testing. No additional per-machine results were recorded.
