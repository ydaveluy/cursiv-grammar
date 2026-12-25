#include "audit_regressions.hpp"
#include "ccconst_cases.hpp"
#include "native_followup.hpp"
// The grammar end to end: every document under example/ parses clean (no
// recovery, no diagnostics, a Module root), and one document's AST is read
// back field by field.

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "vba/CoreServices.hpp"
#include "vba/ast.hpp"

namespace {

namespace fs = std::filesystem;

using Language = decltype(cursiv::createLanguage<vba::VbaCoreServices,
                                                 vba::VbaSharedCoreServices,
                                                 vba::install_core_module>());

const vba::ast::Module* parse_module(const Language& language,
                                     const fs::path& path, std::string& text,
                                     cursiv::ParseResult* out) {
  text = cursiv::test::readFile(path.string());
  *out = cursiv::test::expectCleanParse(*language.language.parser, text,
                                        path.string());
  const auto* const root = out->valueAs<vba::ast::Module>();
  CHECK(root);
  return root;
}

void corpus(const Language& language) {
  const fs::path dir = CURSIV_EXAMPLE_DIR;
  int count = 0;
  int invalidCount = 0;
  for (const fs::directory_entry& e : fs::recursive_directory_iterator(dir)) {
    if (!e.is_regular_file()) continue;
    const fs::path& path = e.path();
    const std::string ext = path.extension().string();
    if (ext != ".bas" && ext != ".cls" && ext != ".frm") continue;
    ++count;
    std::string text;
    cursiv::ParseResult result;
    const auto relative = path.lexically_relative(dir).generic_string();
    const std::string_view invalidHeader =
        relative == "snips/test_function.bas"
            ? "Private Function Module As Boolean Static"
        : relative == "snips/test_sub.bas" ? "Private Sub Module() Static"
                                           : "";
    if (!invalidHeader.empty()) {
      // These upstream fixtures put STATIC after the signature. Microsoft
      // places it before FUNCTION/SUB; keep the originals as rejection tests:
      // https://learn.microsoft.com/en-us/office/vba/language/reference/user-interface-help/function-statement
      // https://learn.microsoft.com/en-us/office/vba/language/reference/user-interface-help/sub-statement
      ++invalidCount;
      text = cursiv::test::readFile(path.string());
      REQUIRE(text.find(invalidHeader) != std::string::npos);
      result = language.language.parser->parse(text, cursiv::kNoCancel);
      bool syntaxDiagnostic = false;
      for (const auto& diagnostic : result.diagnostics)
        syntaxDiagnostic |= diagnostic.isSyntax();
      CHECK(syntaxDiagnostic);
    } else {
      parse_module(language, path, text, &result);
    }
  }
  CHECK(count != 0);
  CHECK(invalidCount == 2);
}

// The constructs no upstream corpus example exercises: also
// required to parse clean.
void own_examples(const Language& language) {
  const fs::path dir = fs::path(CURSIV_TEST_DIR) / "own";
  int count = 0;
  for (const fs::directory_entry& e : fs::recursive_directory_iterator(dir)) {
    if (!e.is_regular_file()) continue;
    ++count;
    std::string text;
    cursiv::ParseResult result;
    parse_module(language, e.path(), text, &result);
  }
  CHECK(count != 0);
}

// Field-level readback: SQLHelperFunctions.bas declares four public
// functions, the first being `toUnix`, whose body assigns to its own name
// and calls `DateDiff` with three string/name arguments.
void field_readback(const Language& language) {
  const fs::path path = fs::path(CURSIV_EXAMPLE_DIR) / "SQLHelperFunctions.bas";
  std::string text;
  cursiv::ParseResult result;
  const vba::ast::Module* const module =
      parse_module(language, path, text, &result);
  REQUIRE(module != nullptr);
  const vba::ast::Attribute* attr = nullptr;
  const vba::ast::Procedure* firstProc = nullptr;
  for (vba::ast::Item* item : module->body) {
    if (attr == nullptr &&
        item->type == &cursiv::kAstTypeTag<vba::ast::Attribute>)
      attr = static_cast<const vba::ast::Attribute*>(item);
    if (firstProc == nullptr &&
        item->type == &cursiv::kAstTypeTag<vba::ast::Procedure>)
      firstProc = static_cast<const vba::ast::Procedure*>(item);
  }
  CHECK(attr != nullptr && attr->value == "SQLHelperFunctions");
  CHECK(firstProc != nullptr && firstProc->name == "toUnix" &&
        firstProc->kind == "Function");
  if (firstProc != nullptr) {
    bool sawAssign = false;
    for (vba::ast::Item* stmt : firstProc->body) {
      if (stmt->type != &cursiv::kAstTypeTag<vba::ast::AssignStmt>) continue;
      const auto* const assign = static_cast<const vba::ast::AssignStmt*>(stmt);
      const auto* const call =
          assign->value->type == &cursiv::kAstTypeTag<vba::ast::IndexExpr>
              ? static_cast<const vba::ast::IndexExpr*>(assign->value)
              : nullptr;
      if (call == nullptr) continue;
      const auto* const callee =
          call->target->type == &cursiv::kAstTypeTag<vba::ast::NameExpr>
              ? static_cast<const vba::ast::NameExpr*>(call->target)
              : nullptr;
      if (callee != nullptr && callee->name == "DateDiff" &&
          call->args.size() == 3) {
        sawAssign = true;
      }
    }
    CHECK(sawAssign);
  }
}

template <class T>
const T* as(const cursiv::AstNode* n) {
  return n != nullptr && n->type == &cursiv::kAstTypeTag<T>
             ? static_cast<const T*>(n)
             : nullptr;
}

// Wraps `rhs` as a Sub's sole assignment and returns its value.
const vba::ast::Expr* single_expr(const Language& language,
                                  const std::string& rhs) {
  const std::string text =
      "Attribute VB_Name = \"T\"\nSub P()\nv = " + rhs + "\nEnd Sub\n";
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  const auto* const module = result.valueAs<vba::ast::Module>();
  CHECK(module != nullptr);
  if (module == nullptr) return nullptr;
  const vba::ast::Procedure* proc = nullptr;
  for (const vba::ast::Item* item : module->body)
    if (proc == nullptr) proc = as<vba::ast::Procedure>(item);
  CHECK(proc != nullptr && proc->body.size() == 1);
  if (proc == nullptr || proc->body.size() != 1) return nullptr;
  const auto* const assign = as<vba::ast::AssignStmt>(proc->body[0]);
  CHECK(assign != nullptr);
  if (assign == nullptr) return nullptr;
  return assign->value;
}

const vba::ast::BinaryExpr* bin(const vba::ast::Expr* e, std::string_view op) {
  const auto* const b = as<vba::ast::BinaryExpr>(e);
  return (b != nullptr && b->op == op) ? b : nullptr;
}

const vba::ast::UnaryExpr* un(const vba::ast::Expr* e, std::string_view op) {
  const auto* const u = as<vba::ast::UnaryExpr>(e);
  return (u != nullptr && u->op == op) ? u : nullptr;
}

// The operator table: `*`/`/`, `\`, `Mod`, `+`/`-` each their
// own level; negation between `^` and `*`/`/`, `^` left-associative and
// still reachable as a negated right operand; `Not` between Comparison and
// `And`; `And`/`Or`/`Xor`/`Eqv`/`Imp` each their own level.
void precedence_probes(const Language& language) {
  const auto* const negPow = un(single_expr(language, "-2 ^ 2"), "-");
  CHECK(negPow != nullptr && bin(negPow->operand, "^") != nullptr);

  const auto* const powNeg = bin(single_expr(language, "2 ^ -2"), "^");
  CHECK(powNeg != nullptr && un(powNeg->right, "-") != nullptr);

  const auto* const powChain = bin(single_expr(language, "2 ^ 3 ^ 2"), "^");
  CHECK(powChain != nullptr && bin(powChain->left, "^") != nullptr);

  const auto* const divInt = bin(single_expr(language, "10 / 4 \\ 2"), "\\");
  CHECK(divInt != nullptr && bin(divInt->left, "/") != nullptr);

  const auto* const intDiv = bin(single_expr(language, "10 \\ 4 / 2"), "\\");
  CHECK(intDiv != nullptr && bin(intDiv->right, "/") != nullptr);

  const auto* const notCmp = un(single_expr(language, "Not a = b"), "Not");
  CHECK(notCmp != nullptr && bin(notCmp->operand, "=") != nullptr);

  const auto* const andNot = bin(single_expr(language, "a And Not b"), "And");
  CHECK(andNot != nullptr && un(andNot->right, "Not") != nullptr);

  const auto* const andOr = bin(single_expr(language, "a And b Or c"), "Or");
  CHECK(andOr != nullptr && bin(andOr->left, "And") != nullptr);
}

// Parses `lines` as a Sub's body, which must parse cleanly and satisfy `check`;
// `what` names the failure.
template <class Check>
void sub_probe(const Language& language, const std::string& lines,
               const char* what, Check check) {
  const std::string text =
      "Attribute VB_Name = \"T\"\nSub P()\n" + lines + "\nEnd Sub\n";
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text, what);
  const auto* const module = result.valueAs<vba::ast::Module>();
  const vba::ast::Procedure* proc = nullptr;
  if (module != nullptr)
    for (const vba::ast::Item* item : module->body)
      if (proc == nullptr) proc = as<vba::ast::Procedure>(item);
  CHECK(proc);
  if (proc) CHECK(check(proc->body));
}

using Body = decltype(vba::ast::Procedure::body);

// MS-VBAL 5.4.2.9 `list-or-label`: a `:` may open the statements after
// `Then` or `Else`, and they stay the single-line `If`'s.
void single_line_if_probes(const Language& language) {
  struct Case {
    const char* line;
    std::size_t thenCount;
    std::size_t elseCount;
  };
  for (const Case& c : {Case{"If a < 3 Then: Foo = 3", 1, 0},
                        Case{"If a Then b = 1 Else: c = 2: d = 3", 1, 2}}) {
    sub_probe(
        language, c.line, "the statements after Then/Else are not the If's",
        [&](const Body& body) {
          const auto* const stmt =
              body.size() == 1 ? as<vba::ast::IfStmt>(body[0]) : nullptr;
          return stmt != nullptr && stmt->thenBody.size() == c.thenCount &&
                 stmt->elseBody.size() == c.elseCount;
        });
  }
}

// A reserved word closes or parts its block (MS-VBAL `statement-block`,
// `for-statement`, `select-case-statement`), and a line number is a label
// (`statement-label-definition`), never a call.
void block_probes(const Language& language) {
  sub_probe(language, "For i = 1 To 3: If a Then b = 1: Next",
            "the For does not close on its Next", [](const Body& body) {
              const auto* const loop =
                  body.size() == 1 ? as<vba::ast::ForStmt>(body[0]) : nullptr;
              return loop != nullptr && loop->closed && loop->body.size() == 1;
            });
  sub_probe(language, "Select Case a\nCase 1: c = 1\nCase 2: d = 1\nEnd Select",
            "a Case is read as a call", [](const Body& body) {
              const auto* const select =
                  body.size() == 1 ? as<vba::ast::SelectCaseStmt>(body[0])
                                   : nullptr;
              return select != nullptr && select->cases.size() == 2;
            });
  sub_probe(
      language,
      "Select Case a\nCase 1: If b Then c = 1: Case 2: d = 1\nEnd Select",
      "a Case after a one-line If is read as a call", [](const Body& body) {
        const auto* const select =
            body.size() == 1 ? as<vba::ast::SelectCaseStmt>(body[0]) : nullptr;
        return select != nullptr && select->cases.size() == 2;
      });
  sub_probe(language, "10: b = 1\n20 c = 2",
            "a line number is not read as a label", [](const Body& body) {
              return body.size() == 4 &&
                     as<vba::ast::LabelStmt>(body[0]) != nullptr &&
                     as<vba::ast::LabelStmt>(body[2]) != nullptr;
            });
  // MS-VBAL 5.4.1: a name and its `:` opening a line are always a label;
  // after a `:` the name is a call.
  sub_probe(language, "  Foo: b = 1\nx = 1: Bar: y = 2\n[a b]:\nElse_:",
            "a label opening a line is read as a call", [](const Body& body) {
              const auto* const foo =
                  body.size() == 7 ? as<vba::ast::LabelStmt>(body[0]) : nullptr;
              const auto* const odd =
                  foo != nullptr ? as<vba::ast::LabelStmt>(body[5]) : nullptr;
              return odd != nullptr && foo->name == "Foo" &&
                     as<vba::ast::CallStmt>(body[3]) != nullptr &&
                     odd->name == "[a b]" &&
                     as<vba::ast::LabelStmt>(body[6]) != nullptr;
            });
}

// A word that closes or opens a statement is no name (MS-VBAL 3.3.5.2): it
// closes its block after a one-line `If`, and `Input` opens its statement,
// never a call; the other reserved words are plain names. An attribute is a
// statement of a block too (MS-VBAL 5.4.1).
void reserved_word_probes(const Language& language) {
  sub_probe(language,
            "Do: If a Then b = 1: Loop\nWhile a: If b Then c = 1: Wend",
            "a Loop or a Wend is read as a call", [](const Body& body) {
              const auto* const loop =
                  body.size() == 2 ? as<vba::ast::DoStmt>(body[0]) : nullptr;
              const auto* const wend =
                  loop != nullptr ? as<vba::ast::WhileStmt>(body[1]) : nullptr;
              return wend != nullptr && loop->body.size() == 1 &&
                     wend->body.size() == 1;
            });
  sub_probe(language, "Input #1, a, b\nAttribute P.VB_Description = \"d\"",
            "Input or an attribute is read as a call", [](const Body& body) {
              return body.size() == 2 &&
                     as<vba::ast::InputStmt>(body[0]) != nullptr &&
                     as<vba::ast::Attribute>(body[1]) != nullptr;
            });
  for (const char* word : {"Next", "InputB", "GoTo", "GoSub"}) {
    const std::string source = std::string("Dim ") + word + " As Long\n";
    CHECK(!language.language.parser->parse(source, cursiv::kNoCancel)
               .diagnostics.empty());
  }
  for (const char* word : {"Int", "LenB", "CDecl", "LINEINPUT"}) {
    const std::string source = std::string("Dim ") + word + " As Long\n";
    CHECK(language.language.parser->parse(source, cursiv::kNoCancel)
              .diagnostics.empty());
  }
  sub_probe(language, "Randomize:\nx = 1", "`Randomize:` opens a label",
            [](const Body& body) {
              return body.size() == 2 &&
                     as<vba::ast::CallStmt>(body[0]) != nullptr;
            });
}

// A type suffix is glued to its name (MS-VBAL 3.3.5.3 `TYPED-NAME`): never
// across a blank, and a `!` glued on both sides is a dictionary access.
void type_suffix_probes(const Language& language) {
  sub_probe(
      language, "rs!Name = \"a\"\nWidth #1, 80\nDebug.Print D & E",
      "a suffix is read across a blank or on a dictionary `!`",
      [](const Body& body) {
        const auto* const assign =
            body.size() == 3 ? as<vba::ast::AssignStmt>(body[0]) : nullptr;
        const auto* const print =
            assign != nullptr ? as<vba::ast::PrintStmt>(body[2]) : nullptr;
        return print != nullptr &&
               as<vba::ast::DictionaryAccessExpr>(assign->target) != nullptr &&
               as<vba::ast::WidthStmt>(body[1]) != nullptr &&
               print->items.size() == 1;
      });
}

// A codepage letter spells a name (MS-VBAL 3.3.5 `codepage-identifier`):
// `ifé` is no `If`, and `Déjà!` keeps its suffix.
void codepage_name_probes(const Language& language) {
  sub_probe(
      language, "ifé = Déjà!\nÉtape:", "an accented name is not read as one",
      [](const Body& body) {
        const auto* const assign =
            body.size() == 2 ? as<vba::ast::AssignStmt>(body[0]) : nullptr;
        const auto* const name =
            assign != nullptr ? as<vba::ast::NameExpr>(assign->value) : nullptr;
        return name != nullptr && name->name == "Déjà" &&
               name->typeChar == "!" &&
               as<vba::ast::LabelStmt>(body[1]) != nullptr;
      });
}

// MS-VBAL 5.6.16.8: `argument-list = [positional-or-named-argument-list]`,
// so `f()` holds no argument; an omitted slot needs a comma beside it.
void argument_list_probes(const Language& language) {
  const auto indexArgs = [&](const std::string& rhs) -> int {
    const auto* const index =
        as<vba::ast::IndexExpr>(single_expr(language, rhs));
    return index != nullptr ? static_cast<int>(index->args.size()) : -1;
  };
  CHECK(indexArgs("f()") == 0);
  CHECK(indexArgs("f(1)") == 1);
  CHECK(indexArgs("f(, 1)") == 2);

  sub_probe(language, "Foo", "a bare call holds no argument",
            [](const Body& body) {
              const auto* const call =
                  body.size() == 1 ? as<vba::ast::CallStmt>(body[0]) : nullptr;
              return call != nullptr && call->args.empty();
            });
  sub_probe(
      language, "Foo()", "a call with empty parentheses holds none",
      [](const Body& body) {
        const auto* const call =
            body.size() == 1 ? as<vba::ast::CallStmt>(body[0]) : nullptr;
        const auto* const target =
            call != nullptr ? as<vba::ast::IndexExpr>(call->target) : nullptr;
        return target != nullptr && target->args.empty() && call->args.empty();
      });
  sub_probe(language, "Foo , 2", "an omitted first argument is kept",
            [](const Body& body) {
              const auto* const call =
                  body.size() == 1 ? as<vba::ast::CallStmt>(body[0]) : nullptr;
              return call != nullptr && call->args.size() == 2 &&
                     call->args[0]->value == nullptr;
            });
}

void the_sample_parses() {
  const auto language =
      cursiv::createLanguage<vba::VbaCoreServices, vba::VbaSharedCoreServices,
                             vba::install_core_module>();

  vba_native_followup::run(*language.language.parser);
  vba_ccconst::run(language.language, *language.shared);
  corpus(language);
  own_examples(language);
  field_readback(language);
  precedence_probes(language);
  single_line_if_probes(language);
  block_probes(language);
  reserved_word_probes(language);
  type_suffix_probes(language);
  codepage_name_probes(language);
  argument_list_probes(language);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_sample_parses();
  return cursiv::test::report("vba_grammar_test");
}
