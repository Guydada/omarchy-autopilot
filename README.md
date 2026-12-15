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

In an enabled terminal such as Foot, press **Ctrl+Alt+I** before the next phrase. Start within five seconds. Try typing `hello how are you` in a Codex prompt with Hebrew active. The terminal requires a new shortcut after each phrase. Never arm it for a secret or shell command.

<img src="assets/apps.png" width="365" alt="Selected apps with an example terminal checked">

Outside the panel the input method composes a short phrase inline. Backspace edits the pending text, Escape cancels and Return commits pending text without submitting it. A pause commits the original after 1.6 seconds. Once committed, editing belongs to the app.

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
