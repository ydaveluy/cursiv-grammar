#pragma once

#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "pf/CoreServices.hpp"
#include "pf/ast.hpp"

namespace bandwidth_cases {
inline void run(const pf::PfCoreServices& services) {
  const auto check = [&](const std::string& source, bool valid, double value,
                         std::string_view unit, bool burst = false,
                         double burstValue = 0,
                         std::string_view burstUnit = {}) {
    const auto v = cursiv::test::validationHelper(services, source);
    const auto& r = v.document->parseResult;
    const bool clean =
        r.accepted && !r.cst().recovered() && v.diagnostics.empty();
    CHECK(clean == valid);
    if (!clean) return;
    const auto* root = r.valueAs<pf::ast::File>();
    const auto* entry = root && root->lines.size() == 1
                            ? std::get_if<pf::ast::QueueRule*>(&root->lines[0])
                            : nullptr;
    const auto* bw = entry && *entry && (*entry)->opts.size() == 1
                         ? (*entry)->opts[0]->bw
                         : nullptr;
    REQUIRE(root);
    CHECK(root->parent == v.document.get());
    REQUIRE(bw);
    CHECK(bw->value == value);
    CHECK(bw->unit == unit);
    CHECK(bw->burstValue.has_value() == burst);
    REQUIRE(!burst ||
            (*bw->burstValue == burstValue && bw->burstUnit == burstUnit &&
             bw->burstMs && *bw->burstMs == 10));
    bool owned = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      services.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            const bool parent = child.parent == &node;
            const bool contained =
                r.cst().contains(node.cstNodeId, child.cstNodeId);

            owned &= parent && contained;
            self(self, child);
          });
    };
    walk(walk, *root);
    REQUIRE(owned);
    CHECK(seen.size() == r.nodes().size());
  };
  for (const auto unit :
       {"b", "K", "KB", "KBit", "Kbit", "Kb", "M", "MB", "MBit", "Mbit", "Mb",
        "G", "GB", "GBit", "Gbit", "Gb"}) {
    check(std::string("queue root on em0 bandwidth 1") + unit + "\n", true, 1,
          unit);
  }
  struct Case {
    const char* spec;
    double value;
    const char* unit;
    bool burst;
    double burstValue;
    const char* burstUnit;
  };
  const Case cases[] = {
      {"1000", 1000, "", false, 0, ""},
      {"1.5Mbit", 1.5, "Mbit", false, 0, ""},
      {"1e3K", 1000, "K", false, 0, ""},
      {"1.M", 1, "M", false, 0, ""},
      {"1M burst 2K for 10ms", 1, "M", true, 2, "K"},
      {"1M burst 2 for 10ms", 1, "M", true, 2, ""},
      {"1M burst 2.5Kbit for 10ms", 1, "M", true, 2.5, "Kbit"},
  };
  for (const auto& c : cases) {
    check(std::string("queue root on em0 bandwidth ") + c.spec + "\n", true,
          c.value, c.unit, c.burst, c.burstValue, c.burstUnit);
  }
  for (const auto spec :
       {"1 B", "1B", "1k", "1MBitX", "1 Mbit", "1.5", "1e3", "1MK", "1M bit",
        "1M burst 2K for 10 ms", "1M burst 2K for 10MS",
        "1M burst 2.5 for 10ms", "1M burst 2 K for 10ms"}) {
    check(std::string("queue root on em0 bandwidth ") + spec + "\n", false, 0,
          "");
  }
  const char* path =
      CURSIV_TEST_DIR "/native-invalid/tables_queues_anchors-spaced-ms.pf";

  const std::string source = cursiv::test::readFile(path);
  CHECK(!source.empty());
  check(source, false, 0, "");
}
}  // namespace bandwidth_cases
