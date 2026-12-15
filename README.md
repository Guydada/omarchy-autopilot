<h1><img src="assets/banner.svg" width="820" alt="אוטוPilot — Hebrew to English for Omarchy"></h1>

[![Omarchy 4.6.1](https://img.shields.io/badge/Omarchy-4.6.1-81a1c1)](https://omarchy.org/) [![GPL 3.0 or later](https://img.shields.io/badge/license-GPL--3.0--or--later-a3be8c)](LICENSE)

**אוטוPilot** catches English typed on the standard Israeli keyboard layout. It uses a local statistical model. A correction switches compatible Hyprland keyboards to US English and plays a short optional chirp.

<img src="assets/panel.png" width="475" alt="System-wide scope and the temporary writing panel">

## Start here

Click the keyboard icon or run `omarchy-shell guydada.autopilot toggle`. Scope and sound preferences persist. The panel works by itself. Other apps require the optional Fcitx module below.

| Scope | Where correction runs |
| --- | --- |
| Panel only | Only the panel draft. This is the default. |
| Selected apps | Choose from open app IDs. Click a checked ID to remove it. A browser rule covers the whole browser. |
| System-wide | Supported Fcitx fields, excluding fields marked sensitive, password, URL, email, numeric or input-method disabled. |

**Text fields.** Hebrew appears immediately without an input-method underline. A likely mistake is replaced only if the field reports the exact expected text at the cursor and there is no selection. A changed range cancels correction. The detector keeps up to five seconds of continuity between keystrokes. For ambiguous openings such as `גם` (“also” or the keys for “do”), it checks the next word before including the opening. Without surrounding-text support, the plugin can signal and switch layouts only.

**Codex CLI.** In Omarchy’s dedicated Foot agent window, automatic detection signals and switches to English for subsequent keystrokes. It leaves the terminal draft intact. The [foreground check](scripts/codex-switch) requires the packaged Codex binary running directly under Foot. It excludes tmux, wrappers and ordinary shells.

**One-phrase correction.** In a supported terminal, press **Ctrl+Alt+I** before typing. Start within five seconds. This explicit mode uses temporary composition, which the terminal may underline. Escape cancels, Return commits without submitting and a pause commits the original. Never arm it for a secret or shell command.

<img src="assets/apps.png" width="365" alt="Selected apps with an example terminal checked">

**Panel draft** has separate Auto, Assist and Alert modes. Ctrl+Enter accepts a suggestion and Ctrl+Z restores a reversible correction and Hebrew. Copy anything you wish to keep before closing. Closing clears this draft.

## Install

```sh
omarchy plugin add https://github.com/Guydada/omarchy-autopilot.git
omarchy plugin enable guydada.autopilot --after omarchy.keyboard-layout
```

For app scopes, review [the module](ime/pilot.cpp) and [privacy notes](SECURITY.md). Requires Omarchy's Fcitx 5 service, g++, pkg-config, Python 3 and json-c. The command builds locally and restarts the user input service. Finish any pending composition first.

```sh
cd ~/.config/omarchy/plugins/guydada.autopilot
scripts/ime install
```

Update with `omarchy plugin update guydada.autopilot`. Rebuild the optional module with `scripts/ime install` after updates. Run `omarchy restart shell` to refresh cached widgets. Run `scripts/ime remove` before removing the plugin.

## Limits

Tested under Omarchy 4.6.1 on ARM64. Clients must send supported input-method events. App IDs can differ from window classes. An app that omits or mislabels field metadata can defeat field exclusions. Embedded terminals may look like ordinary text fields. Choose Selected apps to limit exposure.

Short words, names and punctuation can be ambiguous. The model can miss a correction or translate part of a mixed phrase. The desktop switch requires all keyboards to share the US and Israeli pair. See [verification](AGENTS.md), [tradeoffs](DECISIONS.md) and [model generation](scripts/build.py).
