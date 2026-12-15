# Decisions

1. A native Omarchy panel owns a temporary Qt editor. This replaces the separate browser trial and avoids a background process, global input capture and synthetic edits to unrelated applications.
2. The panel translates subsequent characters locally. A desktop layout change could race the next keystroke or affect a newly focused application. Paste, cursor moves and external edits break the run.
3. Quantized trigram scores use public system translations. A remote model would expose drafts. Single-word evidence can trigger warnings, while automatic conversion requires two supporting words.
4. Preserve ambiguous Hebrew prefixes even at the cost of partial English conversion. Keep an offset for explicit undo. Derive the original from the unchanged range instead of retaining a second copy.
5. A short generated tone plays only on demand. A one-shot timeout bounds the player. Muting keeps the visual counter available without opening an audio stream.
6. GPL-3.0-or-later follows the Omarchy plugin ecosystem. The repository checks retain their individual MIT notices.
7. Desktop switching supersedes the local-only decision in item 2. An accepted correction selects US English across a compatible seat and undo selects Hebrew. Absolute indices prevent toggle drift. Local translation bridges the handoff without delaying input. Alert never changes layouts.
8. The optional Fcitx module composes a bounded phrase in a focused field. This avoids a global device listener, clipboard replacement and synthetic backspaces. Fields flagged as sensitive are excluded. A terminal receives a one-phrase grant because its shell and prompt share an input context.
9. The panel stores exact app IDs. Missing or malformed scope settings default to panel only. An allowlist matches the app identity reported by the input method, never window titles. No polling or extra daemon is required.
10. Pass ordinary Hebrew straight through. Replace only a verified suffix. This supersedes continuous composition in ordinary fields, which caused underlining and changed Return and Backspace behavior.
11. In the dedicated Codex window, notify and switch on strong evidence. Keep full terminal composition behind the one-phrase shortcut. Simulated Backspace duplicated a synthetic Codex draft in a Wayland test and cannot guarantee the correct edit range.
12. Separate the range eligible for correction from the words providing evidence. A weak opening can stay attached without triggering a correction. The panel and Fcitx share [opening rules](Openings.js). App fields allow the same pause as the panel while explicit terminal composition keeps its short deadline.
