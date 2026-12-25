#pragma once
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
inline void checkNativeCases(const auto& language) {
  {
    const std::string source = "root\n    'a'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "a");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "\nroot\n    'a'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "a");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = " \t\nroot\n    'a'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "a");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = " root\n    'a'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "a");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    'a'\nnext\n    root\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 2);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "a");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    const auto* p1 = document->rules[1];
    CHECK(p1->name == "next");
    REQUIRE(p1->alternatives.size() == 1);
    const auto* a1_0 = p1->alternatives[0];
    REQUIRE(a1_0->items.size() == 1);
    const auto* x1_0_0 =
        std::get_if<mckeemanform::ast::RuleRef*>(&a1_0->items[0]);
    REQUIRE(x1_0_0);
    CHECK((*x1_0_0)->target.refText == "root");
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    'a'\n\nnext\n    root\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 2);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "a");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    const auto* p1 = document->rules[1];
    CHECK(p1->name == "next");
    REQUIRE(p1->alternatives.size() == 1);
    const auto* a1_0 = p1->alternatives[0];
    REQUIRE(a1_0->items.size() == 1);
    const auto* x1_0_0 =
        std::get_if<mckeemanform::ast::RuleRef*>(&a1_0->items[0]);
    REQUIRE(x1_0_0);
    CHECK((*x1_0_0)->target.refText == "root");
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    'a'\n\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "a");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    'é'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "é");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    '中'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "中");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    '''\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "'");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source =
        "root\n    '0000' . '10FFFF' - 'a' - 'b' . 'd'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "0000");
    CHECK(bool(rx0_0_0->to) == true);
    REQUIRE(rx0_0_0->excludes.size() == 2);
    CHECK(*rx0_0_0->to == "10FFFF");
    CHECK(rx0_0_0->excludes[0]->from == "a");
    CHECK(bool(rx0_0_0->excludes[0]->to) == false);
    REQUIRE(rx0_0_0->excludes[0]->excludes.size() == 0);
    CHECK(rx0_0_0->excludes[1]->from == "b");
    CHECK(bool(rx0_0_0->excludes[1]->to) == true);
    REQUIRE(rx0_0_0->excludes[1]->excludes.size() == 0);
    CHECK(*rx0_0_0->excludes[1]->to == "d");
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    \"a b é\" root\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 2);
    const auto* x0_0_0 = std::get_if<std::string_view>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    CHECK(*x0_0_0 == "a b é");
    const auto* x0_0_1 =
        std::get_if<mckeemanform::ast::RuleRef*>(&a0_0->items[1]);
    REQUIRE(x0_0_1);
    CHECK((*x0_0_1)->target.refText == "root");
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    \"\"\n    'a'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 2);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 = std::get_if<std::string_view>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    CHECK(*x0_0_0 == "");
    const auto* a0_1 = p0->alternatives[1];
    REQUIRE(a0_1->items.size() == 1);
    const auto* x0_1_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_1->items[0]);
    REQUIRE(x0_1_0);
    const auto* rx0_1_0 = *x0_1_0;
    CHECK(rx0_1_0->from == "a");
    CHECK(bool(rx0_1_0->to) == false);
    REQUIRE(rx0_1_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    'a'\n    'b'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 2);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "a");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    const auto* a0_1 = p0->alternatives[1];
    REQUIRE(a0_1->items.size() == 1);
    const auto* x0_1_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_1->items[0]);
    REQUIRE(x0_1_0);
    const auto* rx0_1_0 = *x0_1_0;
    CHECK(rx0_1_0->from == "b");
    CHECK(bool(rx0_1_0->to) == false);
    REQUIRE(rx0_1_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    '0041'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "0041");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    'GGGG'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "GGGG");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    bool found = false;
    for (const auto& d : validation.diagnostics)
      found |= d.code && d.code->isString() &&
               d.code->string() == "mckeemanform.codepoint";
    CHECK(found);
  }
  {
    const std::string source = "root\n    'D800'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "D800");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    'z' . 'a'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "z");
    CHECK(bool(rx0_0_0->to) == true);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    CHECK(*rx0_0_0->to == "a");
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    bool found = false;
    for (const auto& d : validation.diagnostics)
      found |= d.code && d.code->isString() &&
               d.code->string() == "mckeemanform.range-order";
    CHECK(found);
  }
  {
    const std::string source = "root\n    'a' 'b'\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 2);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "a");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    const auto* x0_0_1 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[1]);
    REQUIRE(x0_0_1);
    const auto* rx0_0_1 = *x0_0_1;
    CHECK(rx0_0_1->from == "b");
    CHECK(bool(rx0_0_1->to) == false);
    REQUIRE(rx0_0_1->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
  {
    const std::string source = "root\n    'a' \n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* document =
        cursiv::ast_cast<mckeemanform::ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->rules.size() == 1);
    const auto* p0 = document->rules[0];
    CHECK(p0->name == "root");
    REQUIRE(p0->alternatives.size() == 1);
    const auto* a0_0 = p0->alternatives[0];
    REQUIRE(a0_0->items.size() == 1);
    const auto* x0_0_0 =
        std::get_if<mckeemanform::ast::Range*>(&a0_0->items[0]);
    REQUIRE(x0_0_0);
    const auto* rx0_0_0 = *x0_0_0;
    CHECK(rx0_0_0->from == "a");
    CHECK(bool(rx0_0_0->to) == false);
    REQUIRE(rx0_0_0->excludes.size() == 0);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.empty());
  }
}
