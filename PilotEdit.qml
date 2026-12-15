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
    inputMethodHints: Qt.ImhNoPredictiveText
    property string mode: "auto"
    property bool english: false
    property bool canRevert: false
    property bool ready: false
    property int start: 0
    property bool writing: false
    property int since: 12
    signal alert()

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
        canRevert = english = ready = false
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
        canRevert = english = !inverse
        idle.restart()
        return true
    }
    function correct() { return ready && replaceTail(false) }
    function revert() {
        if (!canRevert || !replaceTail(true)) return false
        resetRun()
        return true
    }

    function handle(c) {
        if (!english && canRevert) resetRun()
        const neutral = english && /^[A-Z0-9!?@#$%&*()_,+-]$/.test(c)
        if (!eligible() || c.length !== 1 || (c !== " " && !neutral && !Model.il.includes(c))) {
            resetRun()
            return false
        }
        // Keep the editor responsive even for long, unbroken streams.
        if (!english && length - start >= 96) { start = length; ready = false }
        writing = true
        insert(length, english ? Pilot.map(c,false) : c)
        cursorPosition = length
        writing = false
        idle.restart()
        if (english) return true
        since++
        const tail = getText(start,length)
        if (c === " ") {
            const word = tail.slice(0,-1).split(" ").pop()
            if (word && Pilot.boundary(word, tail.length === word.length + 1)) {
                start = length
                ready = false
            }
            return true
        }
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
        if (event.text.length && handle(event.text)) event.accepted = true
    }
}
