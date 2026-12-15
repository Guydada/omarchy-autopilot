#!/usr/bin/env python3
"""Check public identity, localization, bounded audio and bundled data.
Each rule has a negative control. The behavioral suite tests Qt separately.
Run with --scope to isolate one rule and --json for automation.
"""
import argparse
import json
from pathlib import Path
import wave

root = Path(__file__).resolve().parents[1]
manifest = json.loads((root/"manifest.json").read_text())
widget = (root/"BarWidget.qml").read_text()
edit = (root/"PilotEdit.qml").read_text()
model = (root/"Model.js").read_text().split('"')
catalogs = [json.loads(p.read_text()) for p in sorted((root/"i18n").glob("*.json"))]
with wave.open(str(root/"assets/chirp.wav")) as tone:
    duration = tone.getnframes()/tone.getframerate()

rules = {
    "name": (lambda names: all(name == "אוטוPilot" for name in names),
             [manifest["name"], manifest["barWidget"]["displayName"], widget.split('tooltipText: "\\u200e')[1].split('"')[0]], ["Pilot"]),
    "translations": (lambda rows: len(rows) >= 2 and all(row.keys() == rows[0].keys() for row in rows),
                     catalogs, [{"x": "A"}, {}]),
    "sound": (lambda seconds: 0 < seconds < .25, duration, 4),
    "model": (lambda data: len(bytes.fromhex(data)) == (len(model[1])+1)**3, model[5], "00"),
    "editor": (lambda code: "textFormat: TextEdit.PlainText" in code and
               all(term not in code for term in ["Process {","XMLHttpRequest","console.","clipboard"]),
               edit, edit+"\nconsole.log(text)")
}
parser = argparse.ArgumentParser()
parser.add_argument("--scope", choices=rules)
parser.add_argument("--json", action="store_true")
parser.add_argument("--self-test", action="store_true")
args = parser.parse_args()
checks = {k: test(data) and (not args.self_test or not test(bad))
          for k,(test,data,bad) in rules.items() if not args.scope or args.scope == k}
print(json.dumps(checks) if args.json else checks)
raise SystemExit(not all(checks.values()))
