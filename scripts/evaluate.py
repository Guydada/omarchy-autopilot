"""Replay a held-out system catalog against the actual QML editor.
Use only normalized public phrases. Report counts rather than typed text.
No live input, display, sound or networking.
"""
from gettext import GNUTranslations
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
with Path("/usr/share/locale/he/LC_MESSAGES/WebKitGTK-4.1.mo").open("rb") as f:
    catalog = GNUTranslations(f)._catalog
samples = []
for i, pattern in enumerate(("[a-z]+", "[א-ת]+")):
    rows = {" ".join(re.findall(pattern,pair[i].lower()))
            for pair in catalog.items() if isinstance(pair[i], str)}
    samples.append(sorted(s for s in rows if " " in s and 10 <= len(s) <= 96))

with tempfile.TemporaryDirectory() as tmp:
    folder = Path(tmp)
    (folder/"tests").mkdir()
    for name in ("PilotEdit.qml", "Model.js", "Pilot.js", "Openings.js"):
        shutil.copy(root/name,folder)
    (folder/"tests/tst_Catalog.qml").write_text("""
import QtQuick
import QtTest
import ".."
import "../Pilot.js" as Pilot
TestCase {
    name: "Catalog"
    visible: true
    when: windowShown
    PilotEdit { id: edit; width: 550 }
    function test_catalog() {
        edit.forceActiveFocus()
        const samples = """ + json.dumps(samples) + """
        for (let i=0; i<2; i++) {
            let converted=0, exact=0
            for (let sample of samples[i]) {
                edit.discard()
                for (let c of (i ? sample : Pilot.map(sample,true))) edit.handle(c)
                if (edit.english) converted++
                if (edit.text === sample) exact++
            }
            console.log(i?"Hebrew":"English", samples[i].length, "converted",converted,"exact",exact)
        }
    }
}
""")
    subprocess.run(["/usr/lib/qt6/bin/qmltestrunner","-input","tests"],cwd=folder,
                   env=dict(os.environ,QT_QPA_PLATFORM="offscreen"),check=True)
