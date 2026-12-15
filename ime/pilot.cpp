// Hebrew goes straight to ordinary fields. Before replacing, verify the exact
// contiguous suffix at an unselected caret in the same input context.
// INVARIANT: Automatic terminal detection cannot rewrite or submit input.
// The explicit one-phrase shortcut uses Fcitx composition in the terminal.
#include "policy.h"
#include "table.h"
#include <algorithm>
#include <fcitx-utils/event.h>
#include <fcitx-utils/misc.h>
#include <fcitx-utils/utf8.h>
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
// An unarmed agent window keeps numeric evidence only. The two preceding
// symbol indices select the next trigram. No terminal draft is retrieved.
struct Evidence {
  int strong = 0, total = 0, letters = 0, len = 0, word = 0, ctx = 0;
  bool push(char32_t c) {
    if (c == ' ') {
      if (word <= 0 && len) {
        *this = {};
        return false;
      }
      if (word >= 36 && len >= 2)
        strong++;
      ctx = len = word = 0;
    } else {
      const auto slot = ctx * 30 + il.find(c) + 1;
      ctx = slot % 900;
      const int value = scores[slot] - 127;
      word += value;
      total += value;
      len++;
      letters++;
    }
    return strong + (word >= 36 && len >= 2) >= 2 && total >= 240 &&
           letters >= 7;
  }
};
struct Phrase : InputContextProperty {
  std::u32string pending;
  Evidence evidence;
  bool tracking = false;
  bool armed = false;
  bool composing = false;
  bool bridge = false;
  std::unique_ptr<EventSourceTime> timer;
  void clear() {
    pending.clear();
    tracking = false;
    evidence = {};
    composing = armed = bridge = false;
    if (timer)
      timer->setEnabled(false);
  }
  std::string text(bool en, size_t length = std::u32string_view::npos) const {
    std::string result;
    for (auto c : std::u32string_view(pending).substr(0, length)) {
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
  // Preserve an ambiguous opening until the next complete word decides
  // whether it belongs to the conversion. Never reach outside this run.
  bool ready(size_t &skip) const {
    Evidence review;
    std::u32string_view run(pending);
    size_t start = 0;
    bool likely = false;
    for (size_t i = 0; i < run.size(); ++i) {
      if (run[i] == ' ' && i == skip)
        ++skip;
      if (run[i] == ' ' && i > start) {
        auto word = run.substr(start, i - start);
        bool first = start == skip;
        bool drop =
            (first && std::ranges::find(protect, word) != std::end(protect)) ||
            (review.word <= 0 &&
             std::ranges::find(soft, word) == std::end(soft));
        if (first || review.word <= 0) {
          auto next = run.find_first_not_of(U' ', i + 1);
          auto after = run.find(U' ', next);
          for (const auto &pair : links) {
            if (pair[0] != word)
              continue;
            if (after == run.npos)
              return false;
            drop = pair[1] != run.substr(next, after - next);
            if (!drop)
              break;
          }
        }
        if (drop) {
          skip = i + 1;
          review = {};
        }
      }
      if (run[i] == ' ')
        start = i + 1;
      likely = review.push(run[i]);
    }
    return likely;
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
  static bool matches(const SurroundingText &field, std::string_view suffix) {
    if (!field.isValid() || field.anchor() != field.cursor() || !field.cursor())
      return false;
    const auto &content = field.text();
    if (content.empty())
      return false;
    const auto size = utf8::lengthValidated(content);
    if (size == utf8::INVALID_LENGTH || size < field.cursor())
      return false;
    auto end = utf8::ncharByteLength(content.begin(), field.cursor());
    return std::string_view(content).substr(0, end).ends_with(suffix);
  }

  static void finish(InputContext *ic, Phrase *p, bool keep) {
    if (!p->composing) {
      p->clear();
      return;
    }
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
  static void switchEnglish(const Policy &policy) {
    startProcess(
        {"/usr/bin/timeout", "1", std::string(root) + "/scripts/layout", "us"});
    if (policy.sound)
      startProcess({"/usr/bin/timeout", "1", "/usr/bin/pw-play",
                    std::string(root) + "/assets/chirp.wav"});
  }
  void agent(InputContext *ic, Phrase *p, const Key &key) {
    if (key.states().testAny(KeyState::SimpleMask)) {
      p->clear();
      return;
    }
    const char32_t c = Key::keySymToUnicode(key.sym());
    if (il.find(c) == il.npos && c != ' ') {
      p->clear();
      return;
    }
    if (!p->tracking) {
      if (c < 0x5d0 && key.code() != 24 && key.code() != 25)
        return;
      if (!Policy::read(ic->program()).allowed ||
          !instance->inputMethod(ic).starts_with("keyboard-"))
        return;
      p->tracking = true;
    }
    if (p->evidence.push(c)) {
      p->clear();
      auto policy = Policy::read(ic->program());
      if (policy.allowed)
        startProcess({"/usr/bin/timeout", "1",
                      std::string(root) + "/scripts/codex-switch",
                      policy.sound ? "sound" : "quiet"});
    } else if (p->evidence.letters >= 48 || !p->evidence.letters)
      p->clear();
    else
      expire(ic, p, 1600000);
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
    if (terminal && !p->armed && !p->bridge && !hotkey) {
      if (ic->program() == "org.omarchy.agent")
        agent(ic, p, k);
      return;
    }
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
      p->composing = terminal;
      if (terminal)
        e.filterAndAccept();
      size_t skip = 0;
      bool ready = p->ready(skip);
      if (skip == p->pending.size()) {
        finish(ic, p, true);
        return;
      }
      if (skip) {
        if (terminal) {
          show(ic, "");
          ic->commitString(p->text(false, skip));
        }
        p->pending.erase(0, skip);
      }
      if (ready) {
        auto policy = Policy::read(ic->program());
        if (!policy.allowed) {
          finish(ic, p, true);
          return;
        }
        const auto text = p->text(true);
        int previous = p->pending.size() - 1;
        if (!terminal) {
          p->pending.pop_back();
          if (!ic->capabilityFlags().testAny(CapabilityFlag::SurroundingText) ||
              !ic->surroundingText().isValid()) {
            // No dependable edit range. Preserve the draft and switch only.
            p->clear();
            switchEnglish(policy);
            return;
          }
          if (!matches(ic->surroundingText(), p->text(false))) {
            p->clear();
            return;
          }
          e.filterAndAccept();
        }
        p->clear();
        p->bridge = true;
        expire(ic, p, 500000);
        if (terminal)
          show(ic, "");
        else
          ic->deleteSurroundingText(-previous, previous);
        ic->commitString(text);
        switchEnglish(policy);
      } else if (p->pending.size() >= 48)
        finish(ic, p, true);
      else {
        if (terminal)
          show(ic, p->text(false));
        // Committed app text can wait as long as the panel. A terminal
        // preedit must still flush promptly so it never delays a command.
        expire(ic, p, terminal ? 1600000 : 5000000);
      }
      return;
    }
    if (!terminal) {
      p->clear();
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
            if (p &&
                (p->armed || p->tracking || p->bridge || !p->pending.empty()))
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
