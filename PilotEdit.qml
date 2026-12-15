// All edits are synchronous and confined to this plain text surface.
// INVARIANT: Only an uninterrupted tail typed here can be changed.
// Edits invalidate corrections. Focus loss stops remapping but keeps explicit undo.
import QtQuick
import "Pilot.js" as Pilot
import "Model.js" as Model

TextEdit {
    id: field
    textFormat: TextEdit.PlainText
    wrapMode: TextEdit.Wrap
    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhSensitiveData
    property string mode: "auto"
    property bool english: false
    property bool canRevert: false
    property bool ready: false
    property bool awaitingWord: false
    property int start: 0
    property bool writing: false
    property int since: 12
    signal alert()
    signal layoutRequested(string target)
    property bool nativeEnglish: false

    function layoutChanged(target) {
        if (!canRevert) return
        if (target === "us") nativeEnglish = true
        else if (nativeEnglish) nativeEnglish = english = false
    }

    Timer {
        id: idle
        interval: 5000
        onTriggered: {
            // Keep only the range for explicit undo until the next edit.
            if (field.canRevert) field.english = false
            else field.resetRun()
        }
    }
    Timer { id: quiet; interval: 1000 }

    function resetRun() {
        idle.stop()
        start = length
        nativeEnglish = canRevert = english = awaitingWord = ready = false
        since = 12
    }
    // TextEdit.clear() is itself undoable. Assigning text clears Qt's history.
    function discard() {
        // Qt ignores a same-value assignment after the last character is deleted.
        if (!length && (canUndo || canRedo)) text = " "
        text = ""
        resetAll()
    }
    function resetAll() {
        resetRun()
        quiet.stop()
    }
    onModeChanged: resetAll()
    onTextChanged: if (!writing) resetRun()
    onCursorPositionChanged: if (!writing) resetRun()
    onSelectedTextChanged: if (!writing) resetRun()
    onActiveFocusChanged: if (!activeFocus) {
        if (canRevert) english = false
        else resetAll()
    }

    function eligible() {
        return activeFocus && !readOnly && !inputMethodComposing &&
               cursorPosition === length && selectionStart === selectionEnd
    }
    function replaceTail(inverse) {
        if (!eligible() || start >= length) return false
        const next = Pilot.map(getText(start,length),inverse)
        writing = true
        remove(start,length)
        insert(start,next)
        cursorPosition = length
        writing = false
        ready = false
        nativeEnglish = false
        canRevert = english = !inverse
        layoutRequested(inverse ? "il" : "us")
        idle.restart()
        return true
    }
    function correct() { return ready && replaceTail(false) }
    function revert() {
        if (!canRevert || !replaceTail(true)) return false
        resetRun()
        return true
    }

    // Hyprland notifications and Qt key events travel independently. For
    // shared punctuation, prefer physical XKB keycodes (or evdev minus 8).
    function isUS(c, scan) {
        if (!english) return false
        if (c === "'") {
            if (scan === 25 || scan === 17) return false // W
            if (scan === 48 || scan === 40) return true  // apostrophe
        }
        if (c === ",") {
            if (scan === 59 || scan === 51) return true  // comma
            if (scan === 48 || scan === 40) return false
        }
        if (c === "/") {
            if (scan === 24 || scan === 16) return false // Q
            if (scan === 61 || scan === 53) return true  // slash
        }
        return nativeEnglish && /^[ -~]$/.test(c)
    }
    function handle(c, scan) {
        if (!english && canRevert) resetRun()
        // US characters may reach Qt before the compositor event.
        if (english && /^[a-z]$/.test(c)) nativeEnglish = true
        const native = isUS(c,scan)
        const neutral = english && /^[A-Z0-9!?@#$%&*()_,+-]$/.test(c)
        if (!eligible() || c.length !== 1 || (c !== " " && !native && !neutral && !Model.il.includes(c))) {
            resetRun()
            return false
        }
        // Keep the editor responsive even for long, unbroken streams.
        if (!english && length - start >= 96) resetRun()
        writing = true
        insert(length, english && !native ? Pilot.map(c,false) : c)
        cursorPosition = length
        writing = false
        idle.restart()
        if (english) return true
        since++
        const tail = getText(start,length)
        if (c === " ") {
            const context = Pilot.context(tail)
            awaitingWord = context.waiting
            if (context.start || awaitingWord) ready = false
            start += context.start
            return true
        }
        if (awaitingWord) return true
        const evidence = Pilot.candidate(tail)
        ready = mode !== "alert" && evidence.ready
        const converted = mode === "auto" && correct()
        const suspicious = evidence.warn && (mode !== "auto" || tail.length >= 14)
        if ((converted || (suspicious && since >= 12)) && !quiet.running) {
            quiet.start()
            since = 0
            alert()
        }
        return true
    }

    Keys.onPressed: event => {
        if (event.matches(StandardKey.Undo) && revert()) { event.accepted = true; return }
        if (event.key === Qt.Key_Return && (event.modifiers & Qt.ControlModifier)) {
            correct()
            event.accepted = true
            return
        }
        if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)) return
        if (event.text.length && handle(event.text,event.nativeScanCode)) event.accepted = true
    }
}
