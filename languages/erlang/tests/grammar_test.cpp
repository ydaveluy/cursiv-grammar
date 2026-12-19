
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <string>
#include <utility>
#include <variant>

#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "erlang/CoreServices.hpp"
#include "erlang/ErlangGrammar.hpp"
#include "erlang/ast.hpp"
#include "port_audit_cases.hpp"
#include "primary_chains.hpp"

namespace {

namespace fs = std::filesystem;

int fail(const fs::path& file, const char* what) {
  std::fprintf(stderr, "erlang: %s: %s\n", file.string().c_str(), what);
  return 1;
}

int fail(const char* what) {
  std::fprintf(stderr, "erlang: %s\n", what);
  return 1;
}

std::string read(const fs::path& file) {
  std::ifstream in(file);
  return std::string((std::istreambuf_iterator<char>(in)),
                     std::istreambuf_iterator<char>());
}

int check_right_assoc(erlang::ErlangCoreServices& language) {
  {
    const std::string text = "-module(p).\nf() -> [1,2,3]--[1]--[2].\n";
    const cursiv::ParseResult result =
        language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered() || !result.diagnostics.empty())
      return fail("'[1,2,3]--[1]--[2]' probe does not parse clean");
    const auto* const forms = result.valueAs<erlang::ast::Forms>();
    const auto* const* fn =
        std::get_if<erlang::ast::FunctionDecl*>(&forms->forms[1]);
    if (fn == nullptr) return fail("'--' probe built no function");
    const auto* const top =
        static_cast<const erlang::ast::BinaryExpr*>((*fn)->clauses[0]->body[0]);
    if (top->op != erlang::ast::Operator::list_subtract)
      return fail("'[1,2,3]--[1]--[2]' is not top-level --");
    if (top->right->type != &cursiv::kAstTypeTag<erlang::ast::BinaryExpr>)
      return fail("'[1,2,3]--[1]--[2]' right operand is not --");
    const auto* const right =
        static_cast<const erlang::ast::BinaryExpr*>(top->right);
    if (right->op != erlang::ast::Operator::list_subtract)
      return fail("'[1,2,3]--[1]--[2]' right operand is not --");
  }
  {
    const std::string text = "-module(p).\nf(A, B, C) -> A = B = C.\n";
    const cursiv::ParseResult result =
        language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered() || !result.diagnostics.empty())
      return fail("'A=B=C' probe does not parse clean");
    const auto* const forms = result.valueAs<erlang::ast::Forms>();
    const auto* const* fn =
        std::get_if<erlang::ast::FunctionDecl*>(&forms->forms[1]);
    if (fn == nullptr) return fail("'=' probe built no function");
    const auto* const top =
        static_cast<const erlang::ast::BinaryExpr*>((*fn)->clauses[0]->body[0]);
    if (top->op != erlang::ast::Operator::match)
      return fail("'A=B=C' is not top-level =");
    if (top->right->type != &cursiv::kAstTypeTag<erlang::ast::BinaryExpr>)
      return fail("'A=B=C' right operand is not =");
    const auto* const right =
        static_cast<const erlang::ast::BinaryExpr*>(top->right);
    if (right->op != erlang::ast::Operator::match)
      return fail("'A=B=C' right operand is not =");
  }
  return 0;
}

}  // namespace

int main() {
  // Atom conversion also sees recovery fragments: incomplete delimiters and
  // escapes must produce diagnostics without indexing beyond their text.
  {
    for (std::string_view text :
         {"", "'", "'unterminated", R"('\')", R"('\x')", R"('\x4')",
          R"('\xGG')", R"('\x{')", R"('\x{41')", R"('\x{}')", R"('\x{GG}')",
          R"('\x{110000}')", R"('\x{d800}')", R"('\^')", R"('\^!')", "'a'b'"})
      if (erlang::unquoteAtom(text))
        return fail("malformed atom conversion unexpectedly succeeded");
    for (const auto& [text, expected] :
         std::initializer_list<std::pair<std::string_view, std::string_view>>{
             {"bare", "bare"},
             {"''", ""},
             {R"('\x41')", "A"},
             {R"('\x{41}')", "A"},
             {R"('\377')", "ÿ"},
             {R"('\^?')", "\x7f"},
             {R"('\q')", "q"},
             {R"('\'')", "'"},
             {R"('\\')", "\\"},
             {R"('\x{0}')", std::string_view("\0", 1)},
             {R"('\x{10ffff}')", "\xf4\x8f\xbf\xbf"}}) {
      const auto converted = erlang::unquoteAtom(text);
      if (!converted || *converted.value != expected)
        return fail("native atom conversion lost its decoded value");
    }
  }
  {
    const auto audit_language =
        cursiv::createLanguage<erlang::ErlangCoreServices,
                               erlang::ErlangSharedCoreServices,
                               erlang::install_core_module>();
    const auto audit_result = audit_language.language.parser->parse(
        "-spec f() -> integer() | atom().\nf(X) -> <<X/integer-little>>.\n",
        cursiv::kNoCancel);
    if (!audit_result.accepted || audit_result.cst().recovered() ||
        !audit_result.diagnostics.empty() || audit_result.value == nullptr) {
      std::fprintf(stderr, "audit regression: clean parse expected\n");
      return 1;
    }
    bool types = false, bits = false;
    for (const auto* node : audit_result.nodes()) {
      if (const auto* t = cursiv::ast_cast<erlang::ast::TypeExpr>(node))
        types = types || (t->parts.size() == 7 &&
                          std::get<std::string>(t->parts[0]) == "integer" &&
                          std::get<std::string>(t->parts[3]) == "|" &&
                          std::get<std::string>(t->parts[4]) == "atom");
      if (const auto* b = cursiv::ast_cast<erlang::ast::BinElement>(node))
        bits = b->bitTypes == "integer-little";
    }
    if (!types || !bits) return 1;
  }

  const auto language = cursiv::createLanguage<erlang::ErlangCoreServices,
                                               erlang::ErlangSharedCoreServices,
                                               erlang::install_core_module>();
  if (!erlang_chains::run(language.language)) return 1;

  for (const char* source :
       {"f() -> fun f/0.", "-module(sample).", "-author foo, bar.",
        "f(F, X) -> F()(X).", "-spec f() -> fun((...) -> term()).",
        "else@node() -> {'else', elsewhere, after@node}.",
        "f() -> {16#a.f, 2#1.1#e-2, 10#1.5}."}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    if (!parsed.accepted || parsed.cst().recovered() ||
        !parsed.diagnostics.empty())
      return fail("native chained call, type or based float rejected");
  }
  {
    const auto parsed = language.language.parser->parse(
        R"('a\n\x{e9}\377\^A\q'() -> 'a\n\x{e9}\377\^A\q'.)",
        cursiv::kNoCancel);
    const std::string_view expected = "a\néÿ\1q";
    unsigned names = 0;
    for (const auto* node : parsed.nodes()) {
      if (const auto* f = cursiv::ast_cast<erlang::ast::FunctionClause>(node)) {
        if (f->name != expected)
          return fail("quoted function name was not decoded");
        ++names;
      }
      if (const auto* a = cursiv::ast_cast<erlang::ast::AtomLit>(node)) {
        if (a->name != expected)
          return fail("quoted atom name was not decoded");
        ++names;
      }
    }
    if (!parsed.accepted || parsed.cst().recovered() ||
        !parsed.diagnostics.empty() || names != 2)
      return fail("native quoted atom escapes rejected or lost");
  }
  {
    const auto parsed = language.language.parser->parse(
        "f(X) -> R = catch g(X), 1 + catch 2 * 3.", cursiv::kNoCancel);
    bool match = false, addition = false;
    for (const auto* node : parsed.nodes())
      if (const auto* binary =
              cursiv::ast_cast<erlang::ast::BinaryExpr>(node)) {
        const auto* caught =
            cursiv::ast_cast<erlang::ast::CatchExpr>(binary->right);
        if (binary->op == erlang::ast::Operator::match)
          match =
              caught && cursiv::ast_cast<erlang::ast::Call>(caught->operand);
        if (binary->op == erlang::ast::Operator::add) {
          const auto* product =
              caught
                  ? cursiv::ast_cast<erlang::ast::BinaryExpr>(caught->operand)
                  : nullptr;
          addition = product && product->op == erlang::ast::Operator::multiply;
        }
      }
    if (!parsed.accepted || parsed.cst().recovered() ||
        !parsed.diagnostics.empty() || !match || !addition)
      return fail("lowest-priority catch must also start binary operands");
  }
  for (const char* source :
       {"f() -> 1 < 2 < 3.", "-module foo).", "-module(foo.", "f() -> 2#2.",
        "f() -> 1#0.", "f() -> 37#0.", "f() -> 16#f_g.", "f() -> 1_.",
        "f() -> 1.0e1_.", "f() -> end.", "f() -> else.", "f() -> \'\\x\'.",
        "f() -> $\\^0.", R"(f() -> '\x{41'.)", R"(f() -> '\^'.)", "-spec",
        "-callback"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    if (parsed.accepted && !parsed.cst().recovered() &&
        parsed.diagnostics.empty()) {
      std::fprintf(stderr, "erlang invalid source accepted: %s\n", source);
      return fail(
          "invalid native numeric, keyword, attribute or comparison accepted");
    }
  }

  if (!port_audit_cases::run(*language.language.parser))
    return fail("port audit regression");

  if (const int rc = check_right_assoc(language.language); rc != 0) return rc;

  const fs::path exampleDir = fs::path(CURSIV_EXAMPLE_DIR) / "example";
  int total = 0;
  for (const fs::directory_entry& entry : fs::directory_iterator(exampleDir)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".erl")
      continue;
    ++total;
    const std::string text = read(entry.path());
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered())
      return fail(entry.path(), "does not parse clean");
    if (!result.diagnostics.empty())
      return fail(entry.path(),
                  "left diagnostics on a document with none expected");
    const cursiv::AstNode* const root = result.value;
    if (root == nullptr ||
        root->type != &cursiv::kAstTypeTag<erlang::ast::Forms>)
      return fail(entry.path(), "the parse built no forms");
  }
  if (total == 0) {
    std::fprintf(stderr, "erlang: no example found under %s\n",
                 exampleDir.string().c_str());
    return 1;
  }

  {
    const fs::path testDir = fs::path(CURSIV_TEST_DIR) / "data";
    const std::string text = read(testDir / "features.erl");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered())
      return fail(testDir / "features.erl", "does not parse clean");
    if (!result.diagnostics.empty())
      return fail(testDir / "features.erl", "left diagnostics");
    const cursiv::AstNode* const root = result.value;
    if (root == nullptr ||
        root->type != &cursiv::kAstTypeTag<erlang::ast::Forms>)
      return fail(testDir / "features.erl", "the parse built no forms");
  }

  {
    const std::string text = read(exampleDir / "fac.erl");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered() || !result.diagnostics.empty())
      return fail("fac.erl: does not parse clean");
    const auto* const forms = result.valueAs<erlang::ast::Forms>();
    if (forms == nullptr || forms->forms.empty())
      return fail("fac.erl: the parse built no forms");

    bool sawModule = false;
    bool sawFac = false;
    for (const auto& form : forms->forms) {
      if (const auto* const* attr =
              std::get_if<erlang::ast::Attribute*>(&form)) {
        if ((*attr)->name == "module") {
          sawModule = true;
          if ((*attr)->args.size() != 1)
            return fail("fac.erl: -module does not carry one argument");
          const auto* const name =
              static_cast<const erlang::ast::AtomLit*>((*attr)->args[0]);
          if (name->type != &cursiv::kAstTypeTag<erlang::ast::AtomLit> ||
              name->name != "fac")
            return fail("fac.erl: -module(fac) did not read back as fac");
        }
      } else if (const auto* const* fn =
                     std::get_if<erlang::ast::FunctionDecl*>(&form)) {
        if (!(*fn)->clauses.empty() && (*fn)->clauses[0]->name == "fac")
          sawFac = true;
      }
    }
    if (!sawModule) return fail("fac.erl: no -module attribute found");
    if (!sawFac) return fail("fac.erl: no fac/1 clause found");
  }

  {
    const std::string text = read(exampleDir / "helloword.erl");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered() || !result.diagnostics.empty())
      return fail("helloword.erl: does not parse clean");
    const auto* const forms = result.valueAs<erlang::ast::Forms>();
    bool sawString = false;
    for (const auto& form : forms->forms) {
      const auto* const* fn = std::get_if<erlang::ast::FunctionDecl*>(&form);
      if (fn == nullptr) continue;
      for (const erlang::ast::FunctionClause* const clause : (*fn)->clauses) {
        if (clause->name != "hello_world") continue;
        if (clause->body.size() != 1)
          return fail("helloword.erl: hello_world/0 body is not one expr");
        const auto* const call =
            static_cast<const erlang::ast::Call*>(clause->body[0]);
        if (call->type != &cursiv::kAstTypeTag<erlang::ast::Call>)
          return fail("helloword.erl: hello_world/0 body is not a call");
        if (call->args.size() != 1)
          return fail("helloword.erl: io:fwrite call does not take one arg");
        const auto* const str =
            static_cast<const erlang::ast::StringLit*>(call->args[0]);
        if (str->type != &cursiv::kAstTypeTag<erlang::ast::StringLit> ||
            str->parts.size() != 1 || str->parts[0] != "\"hello, world\\n\"")
          return fail("helloword.erl: the string literal did not read back");
        sawString = true;
      }
    }
    if (!sawString) return fail("helloword.erl: hello_world/0 not found");
  }

  std::printf("erlang: %d examples parse\n", total);
  return 0;
}
