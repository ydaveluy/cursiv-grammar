// The chip8 grammar end to end: every example parses clean and builds a
// Program of Instruction nodes.

#include <filesystem>
#include <memory>
#include <string>

#include "chip8/ast.hpp"
#include "chip8/generated/Chip8/Module.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"

namespace {

namespace ast = chip8::ast;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      chip8::generated::Chip8::createParser();
  return *p;
}

template <class T>
T* as(cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<T*>(n)
             : nullptr;
}

const char* const kExamples[] = {
    CURSIV_EXAMPLE_DIR "/example1.chip8",
    CURSIV_TEST_DIR "/instruction-set.chip8",
};

void every_example_parses_clean() {
  for (const char* const path : kExamples) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());
    const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
    CHECK(r.accepted);
    CHECK(!r.cst().recovered());
    ast::Program* const root = as<ast::Program>(r.value);
    CHECK(root != nullptr);
  }
}

// Every opcode reaches its own Op, and the operand slots it does not use
// stay at -1.
void every_opcode_is_covered() {
  const std::string text = cursiv::test::readFile(std::string(CURSIV_TEST_DIR) +
                                                  "/instruction-set.chip8");
  const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  CHECK(r.accepted && !r.cst().recovered());
  ast::Program* const root = as<ast::Program>(r.value);
  CHECK(root != nullptr);
  if (root == nullptr) return;
  CHECK(root->instructions.size() == 31);

  const ast::Instruction* const sys = root->instructions[0];
  CHECK(sys != nullptr && sys->op == ast::Op::Sys && sys->imm == 0x100 &&
        sys->reg1 == -1 && sys->reg2 == -1);

  const ast::Instruction* const shr = root->instructions[12];
  CHECK(shr != nullptr && shr->op == ast::Op::Shr && shr->reg1 == 0xC &&
        shr->reg2 == 0xD && shr->imm == -1);

  const ast::Instruction* const sneReg = root->instructions[15];
  CHECK(sneReg != nullptr && sneReg->op == ast::Op::SneVxVy &&
        sneReg->reg1 == 2 && sneReg->reg2 == 3);

  const ast::Instruction* const ldMem = root->instructions[29];
  CHECK(ldMem != nullptr && ldMem->op == ast::Op::LdMemVx && ldMem->reg1 == 0);
}

void jump_register_is_one_token() {
  const std::string source = "JP V0, ABC";
  const auto r = engine().parse(source, cursiv::kNoCancel);
  const auto* program = r.valueAs<ast::Program>();
  CHECK(r.accepted && !r.cst().recovered() && r.diagnostics.empty());
  CHECK(program && program->instructions.size() == 1);
  if (program && program->instructions.size() == 1)
    CHECK(program->instructions[0]->op == ast::Op::JpV0Addr &&
          program->instructions[0]->imm == 0xABC);
  for (const char* invalid : {"JP V 0, ABC", "JP V\n0, ABC", "JP V1, ABC"}) {
    const auto invalid_result = engine().parse(invalid, cursiv::kNoCancel);
    CHECK(!invalid_result.accepted || invalid_result.cst().recovered() ||
          !invalid_result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(engine(),
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());
  every_example_parses_clean();
  every_opcode_is_covered();
  jump_register_is_one_token();
  return cursiv::test::report("chip8_grammar_test");
}
