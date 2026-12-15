# Privacy and security

Omarchy loads the panel into its unsandboxed shell. The optional native module runs inside Fcitx 5. Read [the field checks](ime/pilot.cpp) and [scope parser](ime/policy.h) before installing.

The module processes supported input-method events for focused fields. For likely errors, it compares the text immediately before the cursor with the recent sequence using the field’s local Fcitx cache. It never exports surrounding text, inspects the clipboard, logs drafts or sends data over a network. The picker lists Hyprland app classes. It saves scope, selected IDs and sound under `~/.config/omarchy/autopilot.json`. Only fixed commands for switching to US English and playing the bundled tone run on correction.

Field type and app identity depend on client metadata. A browser, remote desktop, embedded shell or custom password form can report ordinary text. Terminal composition requires an explicit shortcut. Automatic detection in the Omarchy agent window keeps numeric trigram evidence only. Before switching, the helper verifies the active class, Foot executable and direct foreground Codex child. It never reads terminal contents or command arguments. Avoid activating composition for secrets. Use Panel only for sensitive work. Removing the module with `scripts/ime remove` unloads it by restarting the user input service.

Pending text is held in memory. Secure erasure is not guaranteed. Send reports with synthetic examples and omit personal data, logs and desktop captures.
