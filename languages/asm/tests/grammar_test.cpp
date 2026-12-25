// The smoke test of the language: every file in example/ parses clean (no
// repair, no diagnostic) into a Program, and hello_64.asm's own values come
// back out of the tree the way the source spells them.

#include <filesystem>
#include <string>
#include <unordered_map>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "lexical_names.hpp"
#include "nasm/CoreServices.hpp"
#include "nasm/ast.hpp"

namespace {

namespace ast = nasm::ast;

template <class T>
const T* as(const cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(n)
             : nullptr;
}

// Reads a handful of real values back out of hello_64.asm's own tree: an
// `extern` directive's name, a `db` initializer's string and trailing zero,
// a bare label, and a plain register-to-register instruction.
void check_hello_values(const auto& language,
                        const std::filesystem::path& example_dir) {
  const std::filesystem::path path = example_dir / "hello_64.asm";

  const std::string text = cursiv::test::readFile(path.string());
  CHECK(!text.empty());

  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const ast::Program* const program = as<ast::Program>(result.value);
  REQUIRE(program != nullptr);

  bool sawExtern = false, sawMsg = false, sawMainLabel = false,
       sawPushRbp = false;
  for (const ast::Line* const line : program->lines) {
    if (line == nullptr) continue;

    if (const ast::Directive* const d = as<ast::Directive>(line->stmt);
        d != nullptr && d->kind == "extern") {
      sawExtern = d->names.size() == 1 && d->names[0] == "printf";
    }

    if (line->label == "msg") {
      if (const ast::DataDecl* const dd = as<ast::DataDecl>(line->stmt);
          dd != nullptr && dd->kind == "db" && dd->values.size() == 2) {
        const ast::StringLit* const s =
            dd->values[0] != nullptr ? as<ast::StringLit>(dd->values[0]->atom)
                                     : nullptr;
        const ast::IntegerLit* const z =
            dd->values[1] != nullptr ? as<ast::IntegerLit>(dd->values[1]->atom)
                                     : nullptr;
        sawMsg = s != nullptr && s->value == "Hello world" && z != nullptr &&
                 z->text == "0";
      }
    }

    if (line->label == "main" && line->stmt == nullptr) sawMainLabel = true;

    if (const ast::Instruction* const in = as<ast::Instruction>(line->stmt);
        in != nullptr && in->mnemonic == "push" && in->operands.size() == 1) {
      const ast::RegisterRef* const r =
          as<ast::RegisterRef>(in->operands[0]->value);
      sawPushRbp = r != nullptr && r->name == "rbp";
    }
  }

  CHECK(sawExtern);
  CHECK(sawMsg);
  CHECK(sawMainLabel);
  CHECK(sawPushRbp);
  CHECK(sawExtern && sawMsg && sawMainLabel && sawPushRbp);
}

// Renders an expression fully parenthesised, e.g. `(2+(3*4))`, so a probe's
// shape can be asserted as one string.
std::string render(const cursiv::AstNode* n) {
  if (const ast::BinaryExpr* const b = as<ast::BinaryExpr>(n); b != nullptr)
    return "(" + render(b->left) + std::string(b->op) + render(b->right) + ")";
  if (const ast::IntegerLit* const i = as<ast::IntegerLit>(n); i != nullptr)
    return std::string(i->text);
  return "?";
}

// The expression ladder's ten levels (NASM manual section 3.5), tightest to
// loosest: */,//,%,%% ; +,- ; shifts ; & ; ^ ; | ; the nine comparisons
// (one level) ; && ; ^^ ; ||. One equ per adjacent pair proves the order;
// `andCompare` is the pair a swapped bitwise/comparison order gets backwards.
void check_precedence(const auto& language,
                      const std::filesystem::path& test_dir) {
  const std::filesystem::path path = test_dir / "precedence.asm";

  const std::string text = cursiv::test::readFile(path.string());
  CHECK(!text.empty());

  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const ast::Program* const program = as<ast::Program>(result.value);
  REQUIRE(program != nullptr);

  std::unordered_map<std::string_view, std::string> got;
  for (const ast::Line* const line : program->lines) {
    if (line == nullptr) continue;
    if (const ast::EquDecl* const eq = as<ast::EquDecl>(line->stmt);
        eq != nullptr && !eq->label.empty()) {
      got[eq->label] = render(eq->value);
    }
  }

  struct Probe {
    const char* label;
    const char* want;
  };
  static constexpr Probe probes[] = {
      {"mulAdd", "(2+(3*4))"},
      {"addShift", "((1+2)<<3)"},
      {"shiftAnd", "((1<<2)&3)"},
      {"andXor", "((1&2)^3)"},
      {"xorOr", "((1^2)|3)"},
      {"orCompare", "((1|2)<3)"},
      {"andCompare", "((1&2)==3)"},
      {"compareBoolAnd", "((1<2)&&3)"},
      {"boolAndBoolXor", "((1&&2)^^3)"},
      {"boolXorBoolOr", "((1^^2)||3)"},
  };

  for (const Probe& p : probes) {
    const auto it = got.find(p.label);
    REQUIRE(it != got.end());
    CHECK(it->second == p.want);
  }
}

// A lone `?` in a value position is the reserve marker (NASM manual, `db ?`);
// `?foo` stays a name.
void check_reserve_marker(const auto& language) {
  const std::string text = "hole: db ?\nlst: dd 1, ?, 2\nnm: dd ?foo\n";
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);
  const ast::Program* const program = as<ast::Program>(result.value);

  REQUIRE(program != nullptr);
  REQUIRE(program->lines.size() == 3);
  const auto atom_of = [&](std::size_t line,
                           std::size_t value) -> const cursiv::AstNode* {
    const ast::DataDecl* const dd =
        as<ast::DataDecl>(program->lines[line]->stmt);
    return dd != nullptr && value < dd->values.size() ? dd->values[value]->atom
                                                      : nullptr;
  };
  CHECK(as<ast::QuestionLit>(atom_of(0, 0)) != nullptr &&
        as<ast::IntegerLit>(atom_of(1, 0)) != nullptr &&
        as<ast::QuestionLit>(atom_of(1, 1)) != nullptr &&
        as<ast::NameRef>(atom_of(2, 0)) != nullptr);
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<nasm::NasmCoreServices,
                                               nasm::NasmSharedCoreServices,
                                               nasm::install_core_module>();
  nasm_lexical::run(language.language);
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "dq 18446744073709551615123456\n");

    bool exact = false;
    for (const auto* node : result.nodes())
      if (const auto* number = cursiv::ast_cast<nasm::ast::IntegerLit>(node))
        exact |= number->text == "18446744073709551615123456";
    REQUIRE(exact);
    const auto valid = cursiv::test::validationHelper(
        language.language, "first:\n.loop:\n nop\nsecond:\n.loop:\n nop\n");
    const auto invalid = cursiv::test::validationHelper(
        language.language, "first:\n.loop:\n.loop:\n nop\n");
    CHECK(valid.diagnostics.empty());
    CHECK(invalid.diagnostics.size() == 2);
  }

  // Fresh NASM 2.16.01 oracle cases: constant-expression operands and
  // real spellings are independent of the host's floating-point formats.
  for (const char* text :
       {"db 1 ? 2+3 : 4\n", "x equ 3\ndb 1 ? x : 4\n", "db 1 ? 0 ? 2 : 3 : 4\n",
        "resb 2+3\n", "db 1b,1h,0AFh\n", "[bits 64]\nnop\n", "nop"}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
  }
  for (const char* literal : {"1.", "1.e+10", "1.222_222", "1.e+4000", "0x1p+2",
                              "0x1.8p+2", "0x1p-2", "0b1.1p+2", "0o1.4p+2"}) {
    const std::string text = std::string("do ") + literal + "\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    unsigned exact = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* f = cursiv::ast_cast<ast::FloatLit>(node)) {
        CHECK(f->text == literal);
        ++exact;
      }
    }

    CHECK(exact == 1);
  }
  {
    const auto result = language.language.parser->parse(
        "db 1 ? 2+3 : 4\nresb 2+3\n", cursiv::kNoCancel);
    const ast::ConditionalExpr* ternary = nullptr;
    const ast::ReserveDecl* reserve = nullptr;
    for (const auto* node : result.nodes()) {
      if (const auto* t = cursiv::ast_cast<ast::ConditionalExpr>(node))
        ternary = t;
      if (const auto* r = cursiv::ast_cast<ast::ReserveDecl>(node)) reserve = r;
    }
    REQUIRE(ternary);
    REQUIRE(as<ast::BinaryExpr>(ternary->then_));
    REQUIRE(reserve);
    CHECK(as<ast::BinaryExpr>(reserve->count));
  }
  // A list in parentheses or a size word alone tells a macro call from an
  // instruction.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "foo\nfoo \"a\", b\nfoo (a)\nfoo (a), b\n"
        "foo a, byte [b]\nfoo ()\nfoo (a, \"b\")\ntimes 2 foo (1, 2.5, c)\n"
        "foo a, byte\nfoo \"x\", WORD, b\nx: foo 1, strict, dword\n");
    std::string shapes;
    for (const auto* node : result.nodes()) {
      if (const auto* i = cursiv::ast_cast<ast::Instruction>(node))
        shapes += "instruction " + std::to_string(i->operands.size()) + ", ";
      if (const auto* m = cursiv::ast_cast<ast::MacroCall>(node)) {
        shapes += "macro " + std::to_string(m->args.size());
        for (const auto* arg : m->args)
          if (const auto* name = as<ast::NameRef>(arg))
            shapes += " " + std::string(name->name);
        shapes += ", ";
      }
    }
    CHECK(shapes ==
          "instruction 0, instruction 2, instruction 1, instruction 2, "
          "instruction 2, macro 0, macro 2 a, macro 3 c, macro 2 a byte, "
          "macro 3 WORD b, macro 3 strict dword, ");
  }

  const std::filesystem::path example_dir = CURSIV_EXAMPLE_DIR;

  int total = 0;

  for (const auto& entry : std::filesystem::directory_iterator(example_dir)) {
    if (!entry.is_regular_file()) continue;
    ++total;
    const std::filesystem::path path = entry.path();

    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    CHECK(as<ast::Program>(result.value) != nullptr);
  }

  REQUIRE(total != 0);

  check_hello_values(language, example_dir);
  check_precedence(language, CURSIV_TEST_DIR);
  check_reserve_marker(language);

  // Documents of my own, exercising constructs the upstream corpus never
  // reaches (dup/list initializers, times, incbin, segment-qualified
  // registers, `>=`, the directive shapes beyond section/extern/global's
  // bare form). Never counted in `total`: only `example/` is the corpus.
  int testDocs = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR)) {
    if (!entry.is_regular_file()) continue;
    ++testDocs;
    const std::filesystem::path path = entry.path();

    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    CHECK(as<ast::Program>(result.value) != nullptr);
  }
  CHECK(testDocs != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("nasm_grammar_test");
}
