"""Exercise the real Qt editor with synthetic input and no sound.
Compare equal-length append workloads in fresh processes, alternating order.
CPU includes startup. Peak RSS belongs to the whole offscreen runner.
"""
import os
from pathlib import Path
import resource
import shutil
from statistics import median
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
RUNNER = "/usr/lib/qt6/bin/qmltestrunner"
phrase = "יקךךם ים' שרק טםו גםןמע אםגשט "
loops = 100

def measure(folder, mode):
    call = "edit.insert(edit.length,c)" if mode == "baseline" else "edit.handle(c)"
    (folder/"tests/tst_Bench.qml").write_text(f"""
import QtQuick
import QtTest
import ".."
TestCase {{
    name: "Bench"
    visible: true
    when: windowShown
    PilotEdit {{ id: edit; width: 550; mode: "{mode}" }}
    function test_run() {{
        edit.forceActiveFocus()
        for (let i = 0; i < {loops}; i++) {{
            edit.discard()
            for (let c of "{phrase}") {{ {call} }}
            compare(edit.length, {len(phrase)})
            compare(edit.english, modeIsAuto())
        }}
    }}
    function modeIsAuto() {{ return edit.mode === "auto" }}
}}
""")
    proc = subprocess.Popen([RUNNER, "-input", "tests"], cwd=folder,
                            env=dict(os.environ, QT_QPA_PLATFORM="offscreen"),
                            stdout=subprocess.PIPE)
    output = proc.stdout.read()
    _, status, stats = os.wait4(proc.pid, 0)
    proc.returncode = os.waitstatus_to_exitcode(status)
    if proc.returncode or b"0 skipped" not in output:
        raise SystemExit(output.decode())
    return (stats.ru_utime + stats.ru_stime)*1e6/(loops*len(phrase)), stats.ru_maxrss/1024

with tempfile.TemporaryDirectory() as tmp:
    folder = Path(tmp)
    (folder/"tests").mkdir()
    for name in ("PilotEdit.qml", "Model.js", "Pilot.js", "Openings.js"):
        shutil.copy(ROOT/name, folder)
    runs = {m: [] for m in ("baseline", "auto", "alert")}
    for i in range(5):
        for m in (list(runs) if i % 2 == 0 else reversed(runs)):
            runs[m].append(measure(folder, m))
    for name, samples in runs.items():
        cpu, rss = map(median, zip(*samples))
        print(f"{name:9s} {cpu:.1f} CPU us/character, {rss:.1f} MiB peak RSS")
