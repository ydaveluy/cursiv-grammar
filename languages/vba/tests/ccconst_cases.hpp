#pragma once
#include <string_view>
#include <unordered_set>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "vba/CoreServices.hpp"
#include "vba/ast.hpp"
namespace vba_ccconst {
inline void run(const vba::VbaCoreServices& services,
                const vba::VbaSharedCoreServices& shared) {
  namespace ast = vba::ast;
  struct Case {
    const char* id;
    const char* source;
    const char* name;
    const char* suffix;
    const void* parentType;
    const void* valueType;
  };
  const Case cases[] = {
      {"module-first", "#Const Build = 1\nDim ordinary As Integer\n", "Build",
       "", &cursiv::kAstTypeTag<ast::Module>,
       &cursiv::kAstTypeTag<ast::IntLit>},
      {"module-between",
       "Dim first As Integer\n#Const Build = 1\nDim last As Integer\n", "Build",
       "", &cursiv::kAstTypeTag<ast::Module>,
       &cursiv::kAstTypeTag<ast::IntLit>},
      {"procedure",
       "Sub M()\n#Const Build = 1\nDim ordinary As Integer\nEnd Sub\n", "Build",
       "", &cursiv::kAstTypeTag<ast::Procedure>,
       &cursiv::kAstTypeTag<ast::IntLit>},
      {"block-context",
       "Sub M()\nIf True Then\n#Const Build = 1\nEnd If\nEnd Sub\n", "Build",
       "", &cursiv::kAstTypeTag<ast::IfStmt>,
       &cursiv::kAstTypeTag<ast::IntLit>},
      {"typed-name", "#Const Build% = 1\n", "Build", "%",
       &cursiv::kAstTypeTag<ast::Module>, &cursiv::kAstTypeTag<ast::IntLit>},
      {"case-insensitive", "#cOnSt Build = 1\n", "Build", "",
       &cursiv::kAstTypeTag<ast::Module>, &cursiv::kAstTypeTag<ast::IntLit>},
      {"prefix-name", "#Const ConstValue = 1\n", "ConstValue", "",
       &cursiv::kAstTypeTag<ast::Module>, &cursiv::kAstTypeTag<ast::IntLit>},
      {"quoted-name", "#Const [Build Flag] = 1\n", "[Build Flag]", "",
       &cursiv::kAstTypeTag<ast::Module>, &cursiv::kAstTypeTag<ast::IntLit>},
      {"intrinsic-call", "#Const Build = CInt(1)\n", "Build", "",
       &cursiv::kAstTypeTag<ast::Module>, &cursiv::kAstTypeTag<ast::IndexExpr>},
      {"constant-reference", "#Const Build = OtherConstant\n", "Build", "",
       &cursiv::kAstTypeTag<ast::Module>, &cursiv::kAstTypeTag<ast::NameExpr>},
      {"date-expression", "#Const Build = #1/1/2000#\n", "Build", "",
       &cursiv::kAstTypeTag<ast::Module>, &cursiv::kAstTypeTag<ast::DateLit>},
      {"arithmetic", "#Const Build = (1 + 2) * 3\n", "Build", "",
       &cursiv::kAstTypeTag<ast::Module>,
       &cursiv::kAstTypeTag<ast::BinaryExpr>},
      {"string", "#Const Build = \"Rem is text\"\n", "Build", "",
       &cursiv::kAstTypeTag<ast::Module>, &cursiv::kAstTypeTag<ast::StringLit>},
      {"single-quote-comment",
       "#Const Build = 1 ' Rem is ordinary comment text\n", "Build", "",
       &cursiv::kAstTypeTag<ast::Module>, &cursiv::kAstTypeTag<ast::IntLit>},
      {"continued-expression", "#Const Build = 1 + _\n 2\n", "Build", "",
       &cursiv::kAstTypeTag<ast::Module>,
       &cursiv::kAstTypeTag<ast::BinaryExpr>},
      {"continued-tail", "#Const Build = 1 _\n ' trailing comment\n", "Build",
       "", &cursiv::kAstTypeTag<ast::Module>,
       &cursiv::kAstTypeTag<ast::IntLit>},
      {"unicode-line-end", "#Const Build = 1 Dim ordinary As Integer ",
       "Build", "", &cursiv::kAstTypeTag<ast::Module>,
       &cursiv::kAstTypeTag<ast::IntLit>},
      {"unicode-indent", "　#Const Build = 1\n", "Build", "",
       &cursiv::kAstTypeTag<ast::Module>, &cursiv::kAstTypeTag<ast::IntLit>},
      {"eof-profile", "#Const Build = 1", "Build", "",
       &cursiv::kAstTypeTag<ast::Module>, &cursiv::kAstTypeTag<ast::IntLit>},
  };
  for (const auto& test : cases) {
    auto document = shared.documentFactory->fromString(
        test.source, "file:///ccconst.bas", cursiv::kNoCancel);
    const auto& r = document->parseResult;
    const auto diagnostics = services.documentValidator->validateDocument(
        *document, cursiv::kNoCancel);

    REQUIRE(r.accepted);
    REQUIRE(!r.cst().recovered());
    CHECK(r.diagnostics.empty());
    CHECK(diagnostics.empty());
    std::unordered_set<const cursiv::AstNode*> seen;
    const ast::CompilationConst* directive = nullptr;
    std::size_t count = 0;
    CHECK(cursiv::ast_cast<ast::Module>(r.value));
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      const bool unseen = seen.insert(&node).second;
      CHECK(unseen);
      if (!unseen) return;
      if (const auto* n = cursiv::ast_cast<ast::CompilationConst>(&node)) {
        directive = n;
        ++count;
      }
      services.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            CHECK(child.parent == &node);
            CHECK(r.cst().contains(node.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    if (r.value) walk(walk, *r.value);
    REQUIRE(seen.size() == r.nodes().size());
    REQUIRE(count == 1);
    REQUIRE(directive);
    CHECK(directive->name == test.name);
    REQUIRE(directive->parent);
    CHECK(directive->parent->type == test.parentType);
    REQUIRE(directive->value);
    CHECK(directive->value->type == test.valueType);
    CHECK((directive->typeChar ? *directive->typeChar : std::string_view{}) ==
          test.suffix);
  }
  struct Invalid {
    const char* id;
    const char* source;
    const char* localCode;
  };
  for (const auto& test : {
           Invalid{"missing-name", "#Const = 1\n", ""},
           Invalid{"missing-equals", "#Const Build 1\n", ""},
           Invalid{"missing-value", "#Const Build =\n", ""},
           Invalid{"keyword-prefix", "#ConstBuild = 1\n", ""},
           Invalid{"as-type", "#Const Build As Integer = 1\n", ""},
           Invalid{"two-bindings", "#Const Build = 1, Other = 2\n", ""},
           Invalid{"trailing-colon", "#Const Build = 1: Dim x\n", ""},
           Invalid{"after-statement", "Dim x: #Const Build = 1\n",
                   "vba.cc-line-start"},
           Invalid{"after-label", "Sub M()\nL: #Const Build = 1\nEnd Sub\n",
                   "vba.cc-line-start"},
           Invalid{"after-line-number",
                   "Sub M()\n10 #Const Build = 1\nEnd Sub\n",
                   "vba.cc-line-start"},
           Invalid{"trailing-rem", "#Const Build = 1 Rem comment\n",
                   "vba.cc-line-end"},
       }) {
    auto document = shared.documentFactory->fromString(
        test.source, "file:///bad-ccconst.bas", cursiv::kNoCancel);
    const auto& r = document->parseResult;
    const auto diagnostics = services.documentValidator->validateDocument(
        *document, cursiv::kNoCancel);
    const bool parsed =
        r.accepted && !r.cst().recovered() && r.diagnostics.empty();
    bool precise = false;
    for (const auto& d : diagnostics)
      precise |=
          d.code && d.code->isString() && d.code->string() == test.localCode;
    REQUIRE(!parsed || !diagnostics.empty());
    CHECK(!parsed || !std::string_view(test.localCode).size() || precise);
  }
}
}  // namespace vba_ccconst
