#pragma once

#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"

namespace quadratic_header_cases {
inline void run(const mps::MpsCoreServices& services) {
  const std::string prefix =
      "NAME Q\nROWS\n N COST\n L LIMIT\nCOLUMNS\n X COST 1 LIMIT 2\nRHS\n R "
      "LIMIT 4\n";
  struct Case {
    const char* header;
    const char* kind;
    bool row;
    bool valid;
  };
  const Case cases[] = {
      {"QUADOBJ", "QUADOBJ", false, true},
      {"qmatrix", "qmatrix", false, true},
      {"QSECTION COST", "QSECTION", true, true},
      {"qsection COST", "qsection", true, true},
      {"QCMATRIX COST", "QCMATRIX", true, true},
      {"qcmatrix COST", "qcmatrix", true, true},
      {"QSECTION", "QSECTION", false, false},
      {"qsection", "qsection", false, false},
      {"QcSeCtIoN", "QcSeCtIoN", false, false},
      {"QCMATRIX", "QCMATRIX", false, false},
      {"qcmatrix", "qcmatrix", false, false},
      {"QcMaTrIx", "QcMaTrIx", false, false},
  };
  for (const auto& test : cases) {
    const std::string source = prefix + test.header + "\n X X 2\nENDATA\n";
    const auto v = cursiv::test::validationHelper(services, source);
    const auto& r = v.document->parseResult;
    const bool clean =
        r.accepted && !r.cst().recovered() && v.diagnostics.empty();
    CHECK(clean == test.valid);
    if (!clean) continue;
    const auto* root = r.valueAs<mps::ast::Model>();
    const auto* q =
        root && root->quadratic.size() == 1 ? root->quadratic[0] : nullptr;
    REQUIRE(root);
    CHECK(root->parent == v.document.get());
    REQUIRE(q);
    CHECK(q->kind == test.kind);
    CHECK(q->row.has_value() == test.row);
    REQUIRE(!test.row || q->row->refText == "COST");
    REQUIRE(q->cards.size() == 1);
    CHECK(q->cards[0]->name == "X");
    REQUIRE(q->cards[0]->entries.size() == 1);
    const auto* entry =
        cursiv::ast_cast<mps::ast::ColumnEntry>(q->cards[0]->entries[0]);
    CHECK((entry && entry->column == "X"));
    CHECK(q->cards[0]->entries[0]->value == "2");
    std::unordered_set<const cursiv::AstNode*> seen;
    bool owned = true;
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
  }
}
}  // namespace quadratic_header_cases
