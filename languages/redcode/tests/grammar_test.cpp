// The smoke test of the language: parse every document under example/, and
// fail on a repaired parse or the wrong root type.

#include <filesystem>
#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "redcode/CoreServices.hpp"
#include "redcode/ast.hpp"

namespace {

template <class T>
const T* as(const redcode::ast::Expr* node) {
  return node != nullptr && node->type == &cursiv::kAstTypeTag<T>
             ? static_cast<const T*>(node)
             : nullptr;
}

// `text`'s first line's opcode field_a.
const redcode::ast::Expr* field_a(const cursiv::ParseResult& result) {
  const auto* file = result.valueAs<redcode::ast::File>();
  if (file == nullptr || file->lines.empty()) return nullptr;
  const auto instr = std::get_if<redcode::ast::Instruction*>(&file->lines[0]);
  return instr == nullptr || !(*instr)->field_a ? nullptr
                                                : (*instr)->field_a->value;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<redcode::RedcodeCoreServices,
                             redcode::RedcodeSharedCoreServices,
                             redcode::install_core_module>();

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "mOv.i *0,1\nSEQ.I {0,1\nSNE.I }0,1\nNOP 0\nLDP #0,1\nSTP "
        "#0,1\nORG\nEND");
    const auto* file = parsed.valueAs<redcode::ast::File>();

    REQUIRE(file);
    REQUIRE(file->lines.size() == 8);
    const auto instruction = [&](std::size_t i) {
      const auto* p = std::get_if<redcode::ast::Instruction*>(&file->lines[i]);
      return p ? *p : nullptr;
    };
    const auto *mov = instruction(0), *seq = instruction(1),
               *sne = instruction(2), *org = instruction(6),
               *end = instruction(7);
    REQUIRE(mov);
    CHECK(mov->opcode == redcode::ast::Opcode::mov);
    CHECK(mov->modifier == redcode::ast::Modifier::i);
    CHECK(mov->field_a->mode == redcode::ast::Mode::a_indirect);
    REQUIRE(seq);
    CHECK(seq->field_a->mode == redcode::ast::Mode::a_predecrement);
    REQUIRE(sne);
    CHECK(sne->field_a->mode == redcode::ast::Mode::a_postincrement);
    REQUIRE(org);
    CHECK(org->opcode == redcode::ast::Opcode::org);
    REQUIRE(!org->field_a);
    REQUIRE(end);
    CHECK(end->opcode == redcode::ast::Opcode::end);
    CHECK(!end->field_a);
  }
  for (const auto* source :
       {"DAT 1 2", "DAT 2147483648", "DAT -(1+2)", "DAT --1", "DAT !0",
        "DAT 1==1&&1<2||0", "\n", ""}) {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);

    if (std::string_view(source) == "DAT 1 2") {
      const auto* number =
          cursiv::ast_cast<redcode::ast::Number>(field_a(parsed));
      REQUIRE(number);
      CHECK(number->magnitude == "12");
    }
    if (std::string_view(source) == "DAT 2147483648") {
      const auto* number =
          cursiv::ast_cast<redcode::ast::Number>(field_a(parsed));
      REQUIRE(number);
      CHECK(number->magnitude == "2147483648");
    }
    if (std::string_view(source) == "DAT -(1+2)") {
      const auto* unary =
          cursiv::ast_cast<redcode::ast::Unary>(field_a(parsed));
      REQUIRE(unary);
      CHECK(unary->op == redcode::ast::Op::sub);
      REQUIRE(cursiv::ast_cast<redcode::ast::Paren>(unary->operand));
    }
  }
  for (const auto* source :
       {"MOV 0", "SEQ 0", "DAT 1/0", "DAT 1%0", "DAT 1/(2-2)", "ORG.A 0\nDAT 0",
        "ORG #0\nDAT 0"}) {
    CHECK(!cursiv::test::validationHelper(language.language, source)
               .diagnostics.empty());
  }
  for (const auto* source :
       {"NOP 0", "DAT 1", "JMP 0", "SPL 0", "DAT 0\nEND\nMOV 0\nDAT 1/0"}) {
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }

  int seen = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".redcode")
        continue;
      ++seen;
      const std::string path = entry.path().string();

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<redcode::ast::File>();
      CHECK(root != nullptr);
    }
  }
  REQUIRE(seen != 0);

  // `*` binds tighter than `+`: 1+2*3 is 1+(2*3), not (1+2)*3.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, "DAT 1+2*3\n");
    const auto* top = as<redcode::ast::BinaryExpr>(field_a(parsed));
    const auto* right =
        top == nullptr ? nullptr : as<redcode::ast::BinaryExpr>(top->right);
    REQUIRE(top != nullptr);
    CHECK(top->op == redcode::ast::Op::add);
    REQUIRE(right != nullptr);
    CHECK(right->op == redcode::ast::Op::mul);
  }

  // Same level, left associative: 8-3-2 is (8-3)-2, not 8-(3-2).
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, "DAT 8-3-2\n");
    const auto* top = as<redcode::ast::BinaryExpr>(field_a(parsed));
    const auto* left =
        top == nullptr ? nullptr : as<redcode::ast::BinaryExpr>(top->left);
    REQUIRE(top != nullptr);
    CHECK(top->op == redcode::ast::Op::sub);
    REQUIRE(left != nullptr);
    CHECK(left->op == redcode::ast::Op::sub);
    CHECK(as<redcode::ast::Number>(top->right) != nullptr);
  }

  // Parentheses override precedence: (1+2)*3 groups the sum first.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, "DAT (1+2)*3\n");
    const auto* top = as<redcode::ast::BinaryExpr>(field_a(parsed));
    const auto* paren =
        top == nullptr ? nullptr : as<redcode::ast::Paren>(top->left);
    const auto* inner =
        paren == nullptr ? nullptr : as<redcode::ast::BinaryExpr>(paren->inner);
    REQUIRE(top != nullptr);
    CHECK(top->op == redcode::ast::Op::mul);
    REQUIRE(inner != nullptr);
    CHECK(inner->op == redcode::ast::Op::add);
  }

  // A unary sign still reads on each term of an expression.
  {
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, "DAT -1+2\n");
    const auto* top = as<redcode::ast::BinaryExpr>(field_a(parsed));
    const auto* left =
        top == nullptr ? nullptr : as<redcode::ast::Number>(top->left);
    REQUIRE(top != nullptr);
    REQUIRE(left != nullptr);
    REQUIRE(left->negative);
    CHECK(left->magnitude == "1");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("redcode_grammar_test");
}
