// The settings view accepts app IDs only. No free text from window titles.
// An invalid scope or invalid configuration must never enable the module.
// Keep the allowlist when switching scopes.
import QtQuick
import QtTest
import "../Scope.js" as Scope

TestCase {
    name: "Scope"
    function test_settings() {
        compare(Scope.load("bad").scope, "panel")
        compare(Scope.load('{"scope":"everywhere"}').scope, "panel")
        const policy = Scope.load('{"scope":"apps","apps":["brave-origin","<img src=x>","brave-origin","org.omarchy.agent"],"sound":false}')
        compare(policy.apps, ["brave-origin", "org.omarchy.agent"])
        compare(policy.sound,false)
        compare(Scope.toggle(policy.apps,"brave-origin"),["org.omarchy.agent"])
        compare(Scope.toggle(policy.apps,"com.t3tools.T3Code").length,3)
        compare(Scope.toggle(policy.apps,"danger\n").length,2)
    }
}
