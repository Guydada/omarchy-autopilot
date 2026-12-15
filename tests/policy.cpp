// Load isolated configuration fixtures through the production parser.
// A malformed scope must never expand the set of allowed applications.
#include "../ime/policy.h"
#include <cassert>
int main(int argc, char **argv) {
  assert(argc == 2);
  setenv("XDG_CONFIG_HOME", argv[1], 1);
  auto allowed = [&](const char *settings) {
    std::ofstream(std::string(argv[1]) + "/omarchy/autopilot.json") << settings;
    return Policy::read("demo").allowed;
  };
  assert(allowed(R"({"scope":"system"})"));
  assert(allowed(R"({"scope":"apps","apps":["demo"]})"));
  assert(!allowed(R"({"scope":"panel"})"));
  assert(!allowed(R"({"scope":"apps","apps":["other"]})"));
  assert(!allowed(R"({"scope":"system"}corrupt)"));
  assert(!allowed(R"({"scope":"system\u0000wrong"})"));
  assert(!allowed(R"({"scope":"apps","apps":["demo\u0000wrong"]})"));
}
