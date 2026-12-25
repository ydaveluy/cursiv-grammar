#pragma once
#include <sstream>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "native_projection.hpp"
namespace native_regressions {
inline const ast::Expr* expression(const ast::Program* root) {
  if (root && !root->items.empty())
    if (auto* fn = cursiv::ast_cast<ast::FunctionDef>(root->items[0]))
      if (auto* block = cursiv::ast_cast<ast::Block>(fn->body))
        if (!block->stmts.empty())
          if (auto* stmt = cursiv::ast_cast<ast::ExprStmt>(block->stmts[0]))
            return stmt->value;
  return nullptr;
}
inline void run(const auto& language) {
  const auto read = [](const char* name) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native/" + name);
    CHECK(!source.empty());
    return source;
  };
  struct Case {
    const char* file;
    const char* tree;
  };
  const Case cases[] = {
      {"e00.b", R"B(["+",["name","a"],["*",["name","b"],["name","c"]]])B"},
      {"e01.b", R"B(["<<",["name","a"],["+",["name","b"],["name","c"]]])B"},
      {"e02.b", R"B(["<",["name","a"],["<<",["name","b"],["name","c"]]])B"},
      {"e03.b", R"B(["==",["name","a"],["<",["name","b"],["name","c"]]])B"},
      {"e04.b", R"B(["&",["name","a"],["==",["name","b"],["name","c"]]])B"},
      {"e05.b", R"B(["|",["name","a"],["&",["name","b"],["name","c"]]])B"},
      {"e06.b", R"B(["*u",["name","p"]])B"},
      {"e07.b", R"B(["*u",["+",["name","a"],["name","i"]]])B"},
      {"e08.b",
       R"B(["*u",["+",["*u",["+",["name","a"],["name","i"]]],["name","j"]]])B"},
      {"e09.b", R"B(["*u",["*u",["+",["name","p"],["name","i"]]]])B"},
      {"e10.b", R"B(["=",["*u",["name","p"]],["int","5"]])B"},
      {"e11.b",
       R"B(["=",["*u",["+",["name","a"],["name","i"]]],["int","5"]])B"},
      {"e12.b", R"B(["u++",["*u",["+",["name","a"],["name","i"]]]])B"},
      {"e13.b", R"B(["name","p"])B"},
      {"e14.b", R"B(["=",["name","p"],["&u",["name","x"]]])B"},
      {"e15.b", R"B(["=&",["name","x"],["name","y"]])B"},
      {"e16.b", R"B(["=",["name","x"],["-u",["name","p"]]])B"},
      {"e17.b", R"B(["+",["++u",["*u",["name","p"]]],["name","q"]])B"},
      {"e18.b", R"B(["+",["name","p"],["name","q"]])B"},
      {"e19.b", R"B(["u++",["*u",["name","p"]]])B"},
      {"e20.b", R"B(["call",["name","f"],[["name","x"],["name","y"]]])B"},
      {"e21.b",
       R"B(["call",["*u",["name","p"]],[["name","x"],["name","y"]]])B"},
      {"e22.b", R"B(["call",["call",["name","f"],[]],[["name","x"]]])B"},
      {"e23.b",
       R"B(["call",["?",["name","a"],[":",["name","f"],["name","g"]]],[["name","x"]]])B"},
      {"e24.b", R"B([",",["name","a"],[",",["name","b"],["name","c"]]])B"},
      {"e25.b", R"B([",",["=",["name","x"],["name","a"]],["name","b"]])B"},
      {"e26.b",
       R"B(["call",["name","f"],[["name","a"],["name","b"],["name","c"]]])B"},
      {"e27.b", R"B(["===",["name","x"],["name","y"]])B"},
      {"e28.b", R"B(["=!=",["name","x"],["name","y"]])B"},
      {"e29.b", R"B(["=<<",["name","x"],["int","1"]])B"},
      {"e30.b", R"B(["=",["name","x"],["name","y"]])B"},
      {"e31.b", R"B(["int","8"])B"},
      {"e32.b", R"B(["int","26984"])B"},
      {"e33.b", R"B(["int","10"])B"},
      {"e34.b", R"B(["int","39"])B"},
      {"e35.b", R"B(["string","a\"b"])B"},
      {"e36.b", R"B(["string","a\n\t\u0000\u0000*z"])B"},
      {"e37.b", R"B(["name","_x"])B"},
      {"e38.b", R"B(["name",".x"])B"},
      {"e39.b", R"B(["int","0"])B"},
      {"e44.b", R"B(["string","\r"])B"},
      {"e45.b", R"B(["int","17"])B"},
  };
  for (const auto& c : cases) {
    const std::string source = read(c.file);
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, c.file);
    const auto* root = cursiv::ast_cast<ast::Program>(result.value);
    std::ostringstream text;
    Projection(text).expr(expression(root));
    CHECK(root && root->parent == nullptr);
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto visit = [&](auto&& self, const cursiv::AstNode& n) {
      const bool unique = seen.insert(&n).second;
      CHECK(unique);
      if (!unique) return;
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            CHECK(child.parent == &n);
            CHECK(result.cst().contains(n.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    if (root) visit(visit, *root);
    CHECK(seen.size() == result.nodes().size());
    CHECK(text.str() == c.tree);
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  for (const auto& c :
       {std::pair{"e31.b", "010"}, std::pair{"e39.b", "18446744073709551616"},
        std::pair{"e45.b", "019"}}) {
    const std::string source = read(c.first);
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    const auto* literal = cursiv::ast_cast<ast::IntLit>(
        expression(cursiv::ast_cast<ast::Program>(result.value)));
    CHECK(literal && literal->value == c.second);
  }
  for (const auto& c : {std::pair{"p00.b", 3}, std::pair{"p01.b", 2},
                        std::pair{"p02.b", 0}, std::pair{"p03.b", 1}}) {
    const std::string source = read(c.first);
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* root = cursiv::ast_cast<ast::Program>(result.value);
    const auto* var = root && !root->items.empty()
                          ? cursiv::ast_cast<ast::VarDef>(root->items[0])
                          : nullptr;
    const bool scalar = std::string_view(c.first) == "p03.b";
    CHECK(var != nullptr);
    if (var) {
      CHECK(var->name && var->name->name == (scalar ? "x" : "v"));
      CHECK(var->bracketed != scalar);
      CHECK(var->inits.size() == std::size_t(c.second));
      if (std::string_view(c.first) == "p00.b" ||
          std::string_view(c.first) == "p02.b") {
        const auto* size = cursiv::ast_cast<ast::IntLit>(var->size);
        CHECK(size && size->value == "3");
      } else {
        CHECK(var->size == nullptr);
      }
      if (scalar) {
        const auto* value = var->inits.empty()
                                ? nullptr
                                : cursiv::ast_cast<ast::IntLit>(var->inits[0]);
        CHECK(value && value->value == "010");
      } else {
        for (std::size_t i = 0; i < var->inits.size(); ++i) {
          const auto* value = cursiv::ast_cast<ast::IntLit>(var->inits[i]);
          CHECK(value && value->value == std::to_string(i + 1));
        }
      }
    }
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  {
    const std::string source = read("p04.b");
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    const auto* root = cursiv::ast_cast<ast::Program>(result.value);
    const auto* fn = root && !root->items.empty()
                         ? cursiv::ast_cast<ast::FunctionDef>(root->items[0])
                         : nullptr;
    const auto* block = fn ? cursiv::ast_cast<ast::Block>(fn->body) : nullptr;
    const auto* vars = block && !block->stmts.empty()
                           ? cursiv::ast_cast<ast::AutoStmt>(block->stmts[0])
                           : nullptr;
    CHECK(vars && vars->vars.size() == 2);
    if (vars && vars->vars.size() == 2) {
      const auto* v = vars->vars[0];
      const auto* w = vars->vars[1];
      const auto* size = cursiv::ast_cast<ast::IntLit>(v->size);
      CHECK(v->bracketed);
      CHECK(w->bracketed);
      CHECK(v->name->name == "v");
      CHECK(w->name->name == "w");
      CHECK(size && size->value == "3");
      CHECK(!w->size);
    }
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  {
    const std::string source =
        "x 1,2; f(){auto break;break=1;default:return(break);}";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* root = cursiv::ast_cast<ast::Program>(result.value);
    const auto* var = root && root->items.size() == 2
                          ? cursiv::ast_cast<ast::VarDef>(root->items[0])
                          : nullptr;
    const auto* fn = root && root->items.size() == 2
                         ? cursiv::ast_cast<ast::FunctionDef>(root->items[1])
                         : nullptr;
    const auto* block = fn ? cursiv::ast_cast<ast::Block>(fn->body) : nullptr;
    const auto* label =
        block && block->stmts.size() == 3
            ? cursiv::ast_cast<ast::LabeledStmt>(block->stmts[2])
            : nullptr;
    CHECK(var && !var->bracketed);
    CHECK(var && var->inits.size() == 2);
    CHECK(label && label->name && label->name->name == "default");
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  for (const auto& c : {std::pair{"f(){1=2;}", "b.lvalue"},
                        std::pair{"f(a,b){++(a+b);}", "b.lvalue"},
                        std::pair{"f(){&1;}", "b.lvalue"},
                        std::pair{"f(){case 1:;}", "b.case-context"},
                        std::pair{"x[2] 1 2;", "b.initializer-separator"},
                        std::pair{"f(){auto a \"x\";}", "b.vector-size"},
                        std::pair{"f(){return(if);}", "b.keyword"}}) {
    cursiv::test::expectCleanParse(*language.language.parser, c.first, c.first);
    const auto validation =
        cursiv::test::validationHelper(language.language, c.first);
    bool found = false;
    for (const auto& d : validation.diagnostics)
      found |= d.code && d.code->isString() && d.code->string() == c.second;
    CHECK(found);
  }
}
}  // namespace native_regressions
