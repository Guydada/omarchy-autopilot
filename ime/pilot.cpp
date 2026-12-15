// Optional Fcitx composition for supported text fields. No surrounding text.
// INVARIANT: A terminal needs an explicit one-phrase grant. Sensitive fields
// never compose. Only Fcitx receives preedit and committed text.
#include "policy.h"
#include "table.h"
#include <fcitx-utils/event.h>
#include <fcitx-utils/misc.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputcontextmanager.h>
#include <fcitx/inputcontextproperty.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/inputpanel.h>
#include <fcitx/instance.h>
#include <string_view>
using namespace fcitx;
struct Phrase : InputContextProperty {
  std::u32string pending;
  bool armed = false;
  bool bridge = false;
  std::unique_ptr<EventSourceTime> timer;
  void clear() {
    pending.clear();
    armed = bridge = false;
    if (timer)
      timer->setEnabled(false);
  }
  std::string text(bool en) const {
    std::string result;
    for (auto c : pending) {
      auto index = il.find(c);
      if (c == ' ')
        result += ' ';
      else if (en)
        result += us[index];
      else
        result += Key::keySymToUTF8(Key::keySymFromUnicode(c));
    }
    return result;
  }
  bool ready(bool &boundary) const {
    int strong = 0, total = 0, letters = 0, len = 0, word = 0, ctx = 0;
    for (auto c : pending) {
      if (c == ' ') {
        if (word <= 0 && len)
          boundary = true;
        if (word >= 36 && len >= 2)
          strong++;
        ctx = len = word = 0;
        continue;
      }
      auto pos = ctx * 30 + il.find(c) + 1;
      ctx = pos % 900;
      int value = scores[pos] - 127;
      word += value;
      total += value;
      len++;
      letters++;
    }
    if (word >= 36 && len >= 2)
      strong++;
    boundary = boundary || pending == U"אם " || pending == U"כן " ||
               pending == U"גם " || pending == U"יש " || pending == U"ועוד " ||
               pending == U"וגם ";
    return !boundary && strong >= 2 && total >= 240 && letters >= 7;
  }
};
class Pilot final : public AddonInstance {
  Instance *instance;
  SimpleInputContextPropertyFactory<Phrase> property;
  std::vector<std::unique_ptr<HandlerTableEntry<EventHandler>>> handlers;
  static bool supported(InputContext *ic) {
    auto flags = ic->capabilityFlags();
    using F = CapabilityFlag;
    constexpr CapabilityFlags skip = {F::PasswordOrSensitive,
                                      F::Disable,
                                      F::Url,
                                      F::Email,
                                      F::Number,
                                      F::Digit,
                                      F::Dialable};
    return ic->hasFocus() && flags.testAny(F::Preedit) && !flags.testAny(skip);
  }
  static void show(InputContext *ic, const std::string &text) {
    Text t(text);
    t.setCursor(text.size());
    ic->inputPanel().setClientPreedit(t);
    ic->updatePreedit();
  }
  static void finish(InputContext *ic, Phrase *p, bool keep) {
    auto text = p->text(false);
    p->clear();
    if (text.empty())
      return;
    show(ic, "");
    if (keep && supported(ic))
      ic->commitString(text);
  }
  void expire(InputContext *ic, Phrase *p, uint64_t usec) {
    if (!p->timer)
      p->timer = instance->eventLoop().addTimeEvent(
          CLOCK_MONOTONIC, now(CLOCK_MONOTONIC) + usec, 1000,
          [ic, p](EventSourceTime *, uint64_t) {
            finish(ic, p, true);
            return true;
          });
    else
      p->timer->setNextInterval(usec);
    p->timer->setOneShot();
  }
  void key(KeyEvent &e) {
    auto ic = e.inputContext();
    if (e.isRelease() || !supported(ic))
      return;
    auto p = ic->propertyFor(&property);
    const auto k = e.key();
    if (k.isModifier())
      return;
    const bool terminal =
        ic->capabilityFlags().testAny(CapabilityFlag::Terminal) ||
        ic->program() == "org.omarchy.agent" || ic->program() == "foot";
    const auto mods = k.states() & KeyState::SimpleMask;
    const bool hotkey =
        terminal && mods == KeyState::Ctrl_Alt &&
        (k.sym() == FcitxKey_i || k.sym() == FcitxKey_I || k.code() == 31 ||
         Key::keySymToUnicode(k.sym()) == U'ן');
    if (terminal && !p->armed && !p->bridge && !hotkey)
      return;
    if (hotkey) {
      if (!Policy::read(ic->program()).allowed ||
          !instance->inputMethod(ic).starts_with("keyboard-"))
        return;
      e.filterAndAccept();
      if (p->armed) {
        finish(ic, p, true);
        return;
      }
      p->clear();
      p->armed = true;
      expire(ic, p, 5000000);
      return;
    }
    const char32_t c = Key::keySymToUnicode(k.sym());
    const bool mapped = il.find(c) != il.npos;
    if (p->bridge) {
      if (mapped && !mods &&
          (c >= 0x5d0 || (k.code() != 48 && k.code() != 61))) {
        auto ch = us[il.find(c)];
        e.filterAndAccept();
        ic->commitString(std::string(1, ch));
        return;
      }
      if (c != ' ')
        p->clear();
      return;
    }
    if (p->pending.empty()) {
      if (mods || !mapped || (c < 0x5d0 && k.code() != 24 && k.code() != 25)) {
        p->clear();
        return;
      }
      if (!ic->inputPanel().clientPreedit().empty() ||
          !instance->inputMethod(ic).starts_with("keyboard-") ||
          !Policy::read(ic->program()).allowed) {
        p->clear();
        return;
      }
    }
    if (!mods && (mapped || c == ' ')) {
      p->pending += c;
      e.filterAndAccept();
      bool boundary = false;
      if (p->ready(boundary)) {
        auto policy = Policy::read(ic->program());
        if (!policy.allowed) {
          finish(ic, p, true);
          return;
        }
        auto text = p->text(true);
        p->clear();
        p->bridge = true;
        expire(ic, p, 500000);
        show(ic, "");
        ic->commitString(text);
        startProcess({"/usr/bin/timeout", "1",
                      std::string(root) + "/scripts/layout", "us"});
        if (policy.sound)
          startProcess({"/usr/bin/timeout", "1", "/usr/bin/pw-play",
                        std::string(root) + "/assets/chirp.wav"});
      } else if (boundary || p->pending.size() >= 48)
        finish(ic, p, true);
      else {
        show(ic, p->text(false));
        expire(ic, p, 1600000);
      }
      return;
    }
    if (!mods && k.sym() == FcitxKey_BackSpace) {
      e.filterAndAccept();
      p->pending.pop_back();
      show(ic, p->text(false));
      if (p->pending.empty())
        p->clear();
      return;
    }
    bool cancel = k.sym() == FcitxKey_Escape;
    if (cancel || k.sym() == FcitxKey_Return || k.sym() == FcitxKey_KP_Enter)
      e.filterAndAccept();
    finish(ic, p, !cancel);
  }

public:
  explicit Pilot(Instance *i) : instance(i) {
    i->inputContextManager().registerProperty("autopilot", &property);
    handlers.push_back(i->watchEvent<EventType::InputContextKeyEvent>(
        EventWatcherPhase::PreInputMethod,
        [this](KeyEvent &event) { key(event); }));
    for (auto type :
         {EventType::InputContextFocusOut, EventType::InputContextReset,
          EventType::InputContextCapabilityAboutToChange,
          EventType::InputContextSwitchInputMethod})
      handlers.push_back(i->watchEvent(
          type, EventWatcherPhase::PreInputMethod, [this](Event &event) {
            auto ic = static_cast<InputContextEvent &>(event).inputContext();
            auto p = ic->propertyFor(&property);
            if (p && (p->armed || p->bridge || !p->pending.empty()))
              finish(ic, p, false);
          }));
  }
};
class Factory : public AddonFactory {
  AddonInstance *create(AddonManager *m) override {
    return new Pilot(m->instance());
  }
};
FCITX_ADDON_FACTORY_V2(autopilot, Factory)
