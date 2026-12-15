# אוטוPilot

Read [README](README.md) and [decisions](DECISIONS.md). [BarWidget.qml](BarWidget.qml) owns the shell interface and audio. [PilotEdit.qml](PilotEdit.qml) owns the edit boundary and [Pilot.js](Pilot.js) scores candidates. [scripts/layout](scripts/layout) applies and verifies explicit layout requests.

## Verification

```sh
scripts/check-docs.sh
scripts/check-private.sh
scripts/check-invariants.py --self-test
omarchy plugin validate .
scripts/test
python3 scripts/evaluate.py
python3 scripts/measure.py
omarchy agent look plugin .
```

The optional evaluation needs the Hebrew WebKitGTK 4.1 translation catalog. The benchmark compares equal append workloads inside fresh Qt processes. Report process peak RSS and CPU separately from the running shell. Test audible output interactively.

Use synthetic input for tests. Check the panel with both US and Israeli layouts. For a deliberate refresh of the bundled weights and tone run `python3 scripts/build.py` on a system with Hebrew gettext catalogs, then rerun verification.

Use `tests/ime` for the optional [Fcitx module](ime/pilot.cpp). It runs synthetic drafts on isolated Sway displays with Foot, tmux, Codex CLI and GTK. It needs a private D-Bus socket and a writable temporary directory. Do not run these inputs against the live desktop.
