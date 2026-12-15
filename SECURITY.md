# Privacy and security

Omarchy loads the panel into its unsandboxed shell. The optional native module runs inside Fcitx 5. Read [the field checks](ime/pilot.cpp) and [scope parser](ime/policy.h) before installing.

The module processes supported input-method events for focused fields. It does not request surrounding text, inspect the clipboard, log drafts or send data over a network. The picker lists Hyprland app classes. It saves scope, selected IDs and sound under `~/.config/omarchy/autopilot.json`. Only fixed commands for switching to US English and playing the bundled tone run on correction.

Field type and app identity depend on client metadata. A browser, remote desktop, embedded shell or custom password form can report ordinary text. Terminal composition is opt-in when the client identifies a terminal. Avoid activating composition for secrets. Use Panel only for sensitive work. Removing the module with `scripts/ime remove` unloads it by restarting the user input service.

Pending text is held in memory. Secure erasure is not guaranteed. Send reports with synthetic examples and omit personal data, logs and desktop captures.
