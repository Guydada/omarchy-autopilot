"""Read only this isolated GTK entry for the fixed test sentence.
The password control uses the identical harmless sample.
Never print the field contents.
"""
import os
from pathlib import Path
import gi
gi.require_version("Gtk", "3.0")
from gi.repository import Gtk, GLib
window = Gtk.Window()
entry = Gtk.Entry()
if os.environ["CLIENT"] == "password":
    entry.set_input_purpose(Gtk.InputPurpose.PASSWORD)
    entry.set_visibility(False)
window.add(entry)
window.connect("focus-in-event", lambda *_: Path("focused").touch())
window.show_all()
entry.grab_focus()
def verify():
    if entry.get_text() == os.environ["EXPECTED"]:
        Path("result").write_text("PASS")
    Gtk.main_quit()
GLib.timeout_add(3200,verify)
Gtk.main()
