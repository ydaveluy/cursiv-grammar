#pragma once

#include <functional>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/workspace/Document.hpp"
#include "sgf/CoreServices.hpp"

namespace code_audit {
namespace ast = sgf::ast;
inline void run() {
  auto language =
      cursiv::createLanguage<sgf::SgfCoreServices, sgf::SgfSharedCoreServices,
                             sgf::install_core_module>();

  auto parse = [&](std::string_view source) {
    auto r = cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* root = r.valueAs<ast::Collection>();
    CHECK(root != nullptr);
    std::function<void(const ast::GameTree*)> walk = [&](const auto* t) {
      for (const auto* n : t->nodes) {
        CHECK(n->parent == t);
        for (const auto* p : n->properties) CHECK(p->parent == n);
      }
      for (const auto* c : t->children) {
        CHECK(c->parent == t);
        walk(c);
      }
    };
    if (root) {
      for (const auto* t : root->trees) {
        CHECK(t->parent == root);
        walk(t);
      }
    }
    return r;
  };
  {
    const auto r = parse("(;B[]KO[]DD[]FG[]TB[]TW[]XX[][x][];W[])");
    const auto* root = r.valueAs<ast::Collection>();
    CHECK(root && root->trees.size() == 1 && root->trees[0]->nodes.size() == 2);
    if (root && root->trees.size() == 1 && root->trees[0]->nodes.size() == 2) {
      const auto& ps = root->trees[0]->nodes[0]->properties;
      CHECK(ps.size() == 7);
      if (ps.size() == 7) {
        for (unsigned i = 0; i < 6; ++i)
          CHECK(ps[i]->values.size() == 1 && ps[i]->values[0].empty());
        CHECK(ps[6]->values.size() == 3 && ps[6]->values[0].empty() &&
              ps[6]->values[1] == "x" && ps[6]->values[2].empty());
      }
    }
  }
  for (unsigned count = 1; count <= 8; ++count) {
    const std::string value =
        "a" + std::string(count, '\\') + (count % 2 ? "]b" : "");
    const std::string source = "(;C[" + value + "]N[next])";
    const auto r = parse(source);
    const auto* root = r.valueAs<ast::Collection>();
    if (root && !root->trees.empty() && !root->trees[0]->nodes.empty()) {
      const auto& ps = root->trees[0]->nodes[0]->properties;
      CHECK(ps.size() == 2 && ps[0]->values.size() == 1 &&
            ps[0]->values[0] == value && ps[1]->id == "N" &&
            ps[1]->values.size() == 1 && ps[1]->values[0] == "next");
    }
  }
  {
    const auto r = parse("(;FileFormat[4]AddBlack[aa][bb]Comment[legacy])");
    const auto* root = r.valueAs<ast::Collection>();
    if (root && !root->trees.empty() && !root->trees[0]->nodes.empty()) {
      const auto& ps = root->trees[0]->nodes[0]->properties;
      CHECK(ps.size() == 3 && ps[0]->id == "FF" && ps[1]->id == "AB" &&
            ps[1]->values.size() == 2 && ps[2]->id == "C");
    }
  }
  {
    const auto r = parse(
        "(;GM[1];B[aa](;W[bb];B[])(;W[cc](;B[dd])(;B[ee])))"
        "(;GM[2]SZ[8];B[a1])");
    const auto* root = r.valueAs<ast::Collection>();
    CHECK(root && root->trees.size() == 2 &&
          root->trees[0]->nodes.size() == 2 &&
          root->trees[0]->children.size() == 2 &&
          root->trees[0]->children[0]->nodes.size() == 2 &&
          root->trees[0]->children[1]->children.size() == 2 &&
          root->trees[1]->nodes.size() == 2);
  }
  {
    const std::string bytes = std::string("caf\xe9\0", 5) + "\\\r\ntext\t";
    const std::string source = "(\f;\vCA[ISO-8859-1]C[" + bytes + "])";
    const auto r = parse(source);
    const auto* root = r.valueAs<ast::Collection>();
    if (root && !root->trees.empty() && !root->trees[0]->nodes.empty()) {
      const auto& ps = root->trees[0]->nodes[0]->properties;
      CHECK(ps.size() == 2 && ps[1]->values.size() == 1 &&
            ps[1]->values[0] == bytes);
    }
  }
  {
    const std::string id(80, 'X');
    const std::string source = "(;" + id + "[v])";
    const auto r = parse(source);
    const auto* root = r.valueAs<ast::Collection>();
    CHECK(root && !root->trees.empty() && !root->trees[0]->nodes.empty() &&
          root->trees[0]->nodes[0]->properties.size() == 1 &&
          root->trees[0]->nodes[0]->properties[0]->id == id);
  }
  {
    const std::string source =
        "(;FF[4][3]KO[x]XX XX[v]lower[v]FileFormat[4])";
    cursiv::Document doc(
        cursiv::TextDocument::create("memory:sgf", "sgf", 0, source));
    doc.parseResult = parse(source);
    unsigned errors = 0;
    auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
    cursiv::ValidationAcceptor accept(sink, doc, source);
    const auto* root = doc.parseResult.valueAs<ast::Collection>();
    if (root && !root->trees.empty() && !root->trees[0]->nodes.empty()) {
      const auto* n = root->trees[0]->nodes[0];
      language.language.validator->checkNode(*n, accept);
      for (const auto* p : n->properties)
        language.language.validator->checkProperty(*p, accept);
    }
    CHECK(errors == 6);
  }
}
}  // namespace code_audit
