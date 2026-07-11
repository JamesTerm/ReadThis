# ReadThis

A simple Windows desktop app that reads text aloud using Microsoft Edge's text-to-speech engine. Free, no API key required, supports English and Korean.

## Usage

1. Run `ReadThis.exe`
2. Paste or type text into the text area
3. Click **Play** to hear it read aloud
4. Click **Stop** to halt playback
5. Edit the text and play again as needed

The app auto-detects Korean text and switches to a Korean voice automatically.

## Configuration

Optionally place a `config.json` file in the same folder as `ReadThis.exe` to customize voice and speech settings.

### Example config.json

```json
{
  "voice_english": "en-US-AriaNeural",
  "voice_korean": "ko-KR-SunHiNeural",
  "rate": "+0%",
  "pitch": "+0Hz"
}
```

All fields are optional. If the file is missing or a field is omitted, defaults are used.

### Settings Reference

| Setting | Default | Description |
|---------|---------|-------------|
| `voice_english` | `en-US-AriaNeural` | Voice used for English text |
| `voice_korean` | `ko-KR-SunHiNeural` | Voice used for Korean text |
| `rate` | `+0%` | Speech speed adjustment |
| `pitch` | `+0Hz` | Voice pitch adjustment |

### Rate Examples

| Value | Effect |
|-------|--------|
| `+0%` | Normal speed |
| `+25%` | 25% faster |
| `+50%` | 50% faster |
| `-25%` | 25% slower |
| `-50%` | 50% slower |

### Pitch Examples

| Value | Effect |
|-------|--------|
| `+0Hz` | Normal pitch |
| `+50Hz` | Higher pitch |
| `-50Hz` | Lower pitch |

### Available English Voices

| Voice | Description |
|-------|-------------|
| `en-US-AriaNeural` | Female, conversational (default) |
| `en-US-JennyNeural` | Female, friendly |
| `en-US-GuyNeural` | Male, casual |
| `en-US-ChristopherNeural` | Male, clear |
| `en-US-EmmaMultilingualNeural` | Female, multilingual |
| `en-GB-SoniaNeural` | Female, British |
| `en-AU-NatashaNeural` | Female, Australian |

### Available Korean Voices

| Voice | Description |
|-------|-------------|
| `ko-KR-SunHiNeural` | Female (default) |
| `ko-KR-InJoonNeural` | Male |

## Portability

Just copy `ReadThis.exe` (and optionally `config.json`) to any Windows machine. No installation or accounts needed.

## Building from Source

Requires Visual Studio 2022 with C++ and CMake:

```
cmake -S . -B build
cmake --build build --config Release
```

Output: `build\Release\ReadThis.exe`
