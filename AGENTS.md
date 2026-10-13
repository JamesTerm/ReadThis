# AGENTS.md

Durable working conventions for ReadThis, a native Windows desktop app that reads text aloud with Microsoft Edge TTS. Keep current project state and handoff details in `Agent_Session_Notes.md`, design decisions in `docs/design.md`, planned work in `docs/roadmap.md`, completed milestones in `docs/history.md`, and deeper dated investigations in `docs/journal/`.

## Starting Work

- Read `Agent_Session_Notes.md` and this file first.
- Read `README.md` and the relevant design, roadmap, or history sections for the task.
- Treat the user's current request as authoritative. Use session notes and project docs as context; update them when a meaningful decision or handoff changes.

## Project Conventions

- This project is a Windows Win32 application using C++17, WinHTTP WebSockets, and Microsoft Edge's online TTS service.
- Keep changes focused on the app's current scope. Prefer clear control flow and ownership, RAII where appropriate, and narrow helpers over broad rewrites or speculative architecture.
- Keep platform and network behavior explicit. Do not add dependencies, credentials, or alternate services without a concrete need.
- Preserve existing English and Korean reading behavior unless the user asks for a change.

## Unicode and Korean Text

- Accept Unicode text to read, including Korean and other non-ASCII characters. Do not reject text or silently replace characters because it is not ASCII.
- Use Unicode Win32 APIs and preserve text as wide strings inside the Windows app. Convert explicitly to UTF-8 at network/protocol boundaries; do not use the active Windows code page for text conversion.
- Keep source and documentation text UTF-8. Preserve `금자` in Korean characters; do not transliterate it or introduce mojibake.
- When the user discusses `금자`, treat her notes as useful collaborator input alongside repository evidence and the user's direction. She/her pronouns are welcome.

## C++ and Comments

- Follow the C++17 standard configured in `CMakeLists.txt`.
- Prefer descriptive names, standard containers, explicit ownership, and readable code. Keep Win32 and TTS details close to the boundary that needs them.
- Comment non-obvious protocol requirements, compatibility behavior, ownership, or threading assumptions. Avoid comments that only restate the code.

## Documentation and Changes

- Keep documentation concise and consistent with the implementation. Do not create empty scaffolding or import another project's architecture and conventions without a ReadThis-specific reason.
- Use `docs/journal/` for detailed root-cause investigations, diagnostic experiments, failed attempts, and findings that would make the design or history documents hard to scan. Link relevant entries from `Agent_Session_Notes.md`, `docs/design.md`, or `docs/history.md`.
- Preserve unrelated user changes. Keep edits focused, and do not commit unless the user asks.
- Report what changed and what was verified; distinguish a successful build from runtime verification.
