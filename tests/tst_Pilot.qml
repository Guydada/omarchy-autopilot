// Synthetic key streams exercise the same TextEdit and undo path as the panel.
// Tests never invoke sound or send input to desktop applications.
// Include adversarial mixes of Hebrew, Latin, cursor motion and pasted content.
import QtQuick
import QtTest
import ".."

TestCase {
    name: "Pilot"
    when: windowShown
    width: 600; height: 300
    visible: true
    PilotEdit { id: edit; anchors.fill: parent }
    SignalSpy { id: bell; target: edit; signalName: "alert" }
    SignalSpy { id: requests; target: edit; signalName: "layoutRequested" }
    function init() {
        requests.clear()
        edit.discard()
        edit.mode = "auto"
        edit.forceActiveFocus()
        bell.clear()
    }
    function raw(s) {
        const us = "qwertyuiopasdfghjkl;zxcvbnm,."
        const il = "/'קראטוןםפשדגכעיחלךףזסבהנמצתץ"
        return Array.from(s, c => us.includes(c) ? il[us.indexOf(c)] : c).join("")
    }
    function type(s) {
        for (let c of s) {
            if (!edit.handle(c)) edit.insert(edit.cursorPosition, c)
        }
    }
    function test_continuous() {
        const s = "hello how are you doing today i am still typing in english"
        type(raw(s))
        compare(edit.text,s)
        compare(bell.count,1)
        verify(edit.english)
        keyClick(Qt.Key_Z, Qt.ControlModifier)
        compare(edit.text,raw(s))
        verify(!edit.english)
    }
    function test_ambiguous() {
        for (const s of ["אם", "שלום מה שלומך היום", "אני רוצה לכתוב בעברית", raw("hello"), "עוד רגע אני בדרך", "אוטוPilot"]) {
            edit.discard()
            type(s)
            compare(edit.text,s)
            compare(bell.count,0)
        }
    }
    function test_protectedPrefix() {
        const prefix = "שלום לכולם "
        type(prefix + raw("hello how are you"))
        compare(edit.text,prefix+"hello how are you")
        verify(edit.revert())
        compare(edit.text,prefix+raw("hello how are you"))
    }
    function test_assist() {
        edit.mode="assist"
        type(raw("hello how are you"))
        compare(edit.text,raw("hello how are you"))
        verify(edit.correct())
        compare(edit.text,"hello how are you")
    }
    function test_alerts() {
        edit.mode="alert"
        const s=raw("hello how are you doing today")
        type(s)
        compare(edit.text,s)
        compare(bell.count,1)
        wait(1050)
        compare(bell.count,1)
        type(raw(" still typing this sentence"))
        compare(bell.count,2)
    }
    function test_editInvalidates() {
        type(raw("hello how are you"))
        edit.cursorPosition=0
        verify(!edit.revert())
        verify(!edit.english)
        compare(edit.text,"hello how are you")
    }
    function test_paste() {
        const s=raw("hello how are you")
        edit.insert(0,s)
        compare(edit.text,s)
        verify(!edit.correct())
        compare(bell.count,0)
    }
    function test_noSplice() {
        type(raw("hello "))
        edit.insert(edit.length,"זה ")
        type(raw("how"))
        verify(!edit.english)
        edit.discard()
        type(raw("hello how are you"))
        edit.select(0,4)
        verify(!edit.revert())
    }
    function test_mixedAmbiguity() {
        for (let prefix of [" כן ", "שלום  גם ", "כן ", "גם ", "אם ", "יש "]) {
            edit.discard()
            type(prefix + raw("hello how are you"))
            compare(edit.text,prefix+"hello how are you")
        }
    }
    function test_longRun() {
        const s = "hello how are you ".repeat(32)
        type(raw(s))
        compare(edit.text,s)
        verify(edit.revert())
        compare(edit.text,raw(s))
    }
    function test_clearForgets() {
        type(raw("hello how are you"))
        edit.discard()
        keyClick(Qt.Key_Z,Qt.ControlModifier)
        compare(edit.text,"")
    }
    function test_modifierAndMarkup() {
        const fragment = "<img src='offline'> "
        edit.insert(0,fragment)
        type(raw("hello how are you"))
        compare(edit.text,fragment+"hello how are you")
        compare(edit.textFormat,TextEdit.PlainText)
    }
    function test_oneWordRepeatedAlert() {
        edit.mode = "alert"
        type(raw("helloworldhelloworld"))
        compare(bell.count,1)
        wait(1020)
        type(raw("helloworldhelloworld"))
        compare(bell.count,2)
    }
    function test_multipart() {
        const s = "i want to know what"
        type(raw(s))
        compare(edit.text,s)
    }
    function test_clearEmpty(){
        type(raw("hello how are you"))
        edit.selectAll()
        keyClick(Qt.Key_Backspace)
        edit.discard()
        keyClick(Qt.Key_Z,Qt.ControlModifier)
        compare(edit.text,"")
    }
    function test_nativeUndo(){
        type(raw("hello how are you"))
        wait(6000)
        compare(edit.english,false)
        keyClick(Qt.Key_Z,Qt.ControlModifier)
        compare(edit.text,raw("hello how are you"))
    }
    function test_digit(){
        type(raw("hello how are you 2"))
        type(raw("day"))
        compare(edit.text,"hello how are you 2day")
    }
    function test_capital(){
        type(raw("hello how are you "))
        type(raw("Sam"))
        compare(edit.text,"hello how are you Sam")
    }
    function test_contraction() {
        type(raw("hello how are you i") + "," + raw("m doing well"))
        compare(edit.text,"hello how are you i'm doing well")
    }
    function test_alertonly() {
        edit.mode="alert"
        type(raw("hello how are you"))
        keyClick(Qt.Key_Return,Qt.ControlModifier)
        compare(edit.text,raw("hello how are you"))
    }
    function test_longWord() {
        type(raw("helloworld".repeat(38)))
        verify(bell.count > 0)
    }
    function test_doubleSpaces() {
        type(raw("hello  how  are  you"))
        compare(edit.text,"hello  how  are  you")
    }
    function test_leadingCapital() {
        type(raw("I am writing in english"))
        compare(edit.text, "I am writing in english")
    }
    function test_undoAfterFocus() {
        type(raw("hello how are you"))
        edit.focus = false
        edit.forceActiveFocus()
        keyClick(Qt.Key_Z,Qt.ControlModifier)
        compare(edit.text,raw("hello how are you"))
    }
    function test_desktopSwitch() {
        type(raw("hello how are"))
        compare(requests.signalArguments.map(args => args[0]),["us"])
        edit.layoutChanged("us")
        type(" you, what's new?")
        compare(edit.text,"hello how are you, what's new?")
        keyClick(Qt.Key_Z,Qt.ControlModifier)
        compare(requests.signalArguments.map(args => args[0]),["us","il"])
        compare(edit.text,raw("hello how are you, what")+","+raw("s new?"))
    }
    function test_switchOnlyAfterConfirm() {
        edit.mode="alert"
        type(raw("hello how are you"))
        compare(requests.count,0)
        edit.discard()
        edit.mode="assist"
        type(raw("hello how are you"))
        compare(requests.count,0)
        verify(edit.correct())
        compare(requests.signalArguments.map(args => args[0]),["us"])
    }
    function test_manualLayoutWins() {
        type(raw("hello how are you"))
        edit.layoutChanged("us")
        edit.layoutChanged("il")
        type(" שלום")
        compare(edit.text,"hello how are you שלום")
        compare(requests.count,1)
    }
    function test_manualAfterFocus() {
        type(raw("hello how are you"))
        edit.layoutChanged("us")
        edit.focus = false
        edit.forceActiveFocus()
        edit.layoutChanged("il")
        verify(!edit.nativeEnglish)
    }
    function test_firstEnglishComma(){
        type(raw("hello how"))
        verify(edit.handle(",", 59))
        edit.layoutChanged("us")
        type(" are you")
        compare(edit.text,"hello how, are you")
    }
    function test_queuedHebrewW(){
        type(raw("hello ho"))
        verify(edit.english)
        edit.layoutChanged("us")
        verify(edit.handle(raw("w"), 25))
        compare(edit.text,"hello how")
    }
    function test_manualUndo(){
        type(raw("hello how are you"))
        edit.layoutChanged("us")
        edit.layoutChanged("il")
        keyClick(Qt.Key_Z,Qt.ControlModifier)
        compare(edit.text,raw("hello how are you"))
    }
    function test_context_data() {
        return ["do  you think", "go  to the settings", "hey can you help", "oh hey how are you", "do you think",
                "to be honest", "can we go to the store", "go to the settings"].map(s => ({tag:s, phrase:s}))
    }
    function test_context(data) {
        const original = raw(data.phrase)
        type(original)
        compare(edit.text, data.phrase)
        verify(edit.revert())
        compare(edit.text, original)
    }
}
