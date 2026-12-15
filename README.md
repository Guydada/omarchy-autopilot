<h1><img src="assets/banner.svg" width="820" alt="אוטוPilot — Hebrew to English for Omarchy"></h1>

[![Omarchy 4.6.1](https://img.shields.io/badge/Omarchy-4.6.1-81a1c1)](https://omarchy.org/) [![GPL 3.0 or later](https://img.shields.io/badge/license-GPL--3.0--or--later-a3be8c)](LICENSE)

**אוטוPilot** catches English typed with the standard Israeli keyboard layout inside a temporary Omarchy writing panel. A correction switches Hyprland to US English, including the next app you type in. A short chirp signals the change. While Undo is available, Ctrl+Z restores the original keystrokes and switches back to Hebrew.

<img src="assets/panel.png" width="510" alt="Muted Auto mode after converting hello how are you. Undo is available.">

## Install

Tested with Omarchy 4.6.1 on ARM64 Linux. Sound uses PipeWire’s `pw-play` and GNU `timeout`.

```sh
omarchy plugin add https://github.com/Guydada/omarchy-autopilot.git
omarchy plugin enable guydada.autopilot --after omarchy.keyboard-layout
```

## Start here

Click the keyboard icon or run `omarchy-shell guydada.autopilot toggle`. Select Hebrew and type `hello how are you` using the English keys. Pasting bypasses detection.

| Mode | What happens |
| --- | --- |
| Auto | Converts a likely English phrase after evidence from two words. Switches the desktop to English. |
| Assist | Signals a likely mistake. Use Ctrl+Enter when Convert appears. |
| Alert | Signals while suspicious typing continues. Keeps the text and layout unchanged. |

**Closing the panel clears the draft.** Copy anything you want to keep first. Mute suppresses audio. Clear resets the text and undo history. Preferences last for the current shell session.

## Scope and limits

Detection and text edits stay inside this plain-text panel. A confirmed correction changes the desktop layout. All keyboards must share the same US and Israeli layout pair in either order. If the switch fails, the panel reports it and keeps the local correction. There is no global keyboard listener, automatic clipboard access, network service or saved typing history. See [privacy](SECURITY.md).

Use lowercase English prose with the standard US and Israeli layouts. The detector looks at typing at the end of the draft. Cursor movement, other edits, a focus change or a five-second pause end local translation. The desktop layout persists until changed. The Undo button shows when the converted range is still reversible.

Short words can be ambiguous. A leading `גם` can mean Hebrew “also” or the English keys for “do”. The detector preserves it. Names, punctuation and mixed-language text can yield missed or partial corrections. Try Assist for mixed writing.

## Verify or update

Use `omarchy plugin update guydada.autopilot` to update or `omarchy plugin disable guydada.autopilot` to turn it off.

See [tests and measurements](AGENTS.md), [design decisions](DECISIONS.md) and the [model builder](scripts/build.py). The bundled weights are aggregate trigram scores from installed English and Hebrew gettext catalogs. Regeneration varies by distribution. The evaluation excludes WebKit catalogs from training. Its interface strings do not measure everyday conversation.
