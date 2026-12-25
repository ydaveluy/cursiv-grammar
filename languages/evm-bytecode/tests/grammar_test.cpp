// The grammar's end-to-end check: every document under example/ (the
// upstream corpus) parses clean, and tests/coverage.evm -- this port's own
// document, exercising every mnemonic the language declares -- reads back
// real field values, not just a structural shape.

#include <filesystem>
#include <string>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "evmbytecode/CoreServices.hpp"
#include "evmbytecode/ast.hpp"

namespace {

namespace ast = evmbytecode::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void the_examples_parse() {
  {
    const auto language =
        cursiv::createLanguage<evmbytecode::EvmBytecodeCoreServices,
                               evmbytecode::EvmBytecodeSharedCoreServices,
                               evmbytecode::install_core_module>();
    const auto truncated =
        cursiv::test::validationHelper(language.language, "PUSH2 0x12 STOP");
    const auto good = cursiv::test::validationHelper(language.language,
                                                     "PUSH0 PUSH2 0x1234 STOP");
    REQUIRE(!truncated.diagnostics.empty());
    CHECK(good.diagnostics.empty());
  }

  {
    const auto audit_language =
        cursiv::createLanguage<evmbytecode::EvmBytecodeCoreServices,
                               evmbytecode::EvmBytecodeSharedCoreServices,
                               evmbytecode::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser, "PUSH0 PUSH2 0x12 STOP");

    const auto* program = audit_result.valueAs<evmbytecode::ast::Program>();
    REQUIRE(program);
    REQUIRE(program->opcodes.size() == 3);
    const auto* push =
        cursiv::ast_cast<evmbytecode::ast::Push>(program->opcodes[1]);
    REQUIRE(push);
    CHECK(push->mnemonic == "PUSH2");
    CHECK(push->data == "0x12");
  }

  {
    const auto language =
        cursiv::createLanguage<evmbytecode::EvmBytecodeCoreServices,
                               evmbytecode::EvmBytecodeSharedCoreServices,
                               evmbytecode::install_core_module>();
    for (const char* source :
         {"RJUMP 0x0000", "RJUMPI 0xffff", "DATALOADN 0x0010", "CALLF 0x0001",
          "JUMPF 0x0001", "EOFCREATE 0x00", "RETURNCODE 0x01",
          "RETURNCONTRACT 0x01", "RJUMPV 0x000000", "RJUMPV 0x010000ffff"}) {
      const auto checked =
          cursiv::test::validationHelper(language.language, source);
      CHECK(checked.diagnostics.empty());
    }
    for (const char* source :
         {"RJUMP", "RJUMP 0x00", "RJUMPI 0x000000", "DATALOADN 0x00",
          "CALLF 0x00", "JUMPF", "EOFCREATE 0x0000", "RETURNCODE",
          "RJUMPV 0x00", "RJUMPV 0x010000", "RJUMPV 0x0000000000"}) {
      const auto checked =
          cursiv::test::validationHelper(language.language, source);
      CHECK(!checked.diagnostics.empty());
    }
  }

  namespace fs = std::filesystem;

  const auto language =
      cursiv::createLanguage<evmbytecode::EvmBytecodeCoreServices,
                             evmbytecode::EvmBytecodeSharedCoreServices,
                             evmbytecode::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;

  {
    const std::string source =
        "KECCAK256 PREVRANDAO BLOBHASH BLOBBASEFEE TLOAD TSTORE MCOPY "
        "CLZ SLOTNUM DUPN 0x80 SWAPN 0x00 EXCHANGE 0x00 CALLF 0x0010 PUSH2 "
        "0x12";
    const auto parsed = cursiv::test::expectCleanParse(parser, source, source);
    const auto* program = cursiv::ast_cast<ast::Program>(parsed.value);
    REQUIRE(program);

    REQUIRE(program->opcodes.size() == 14);
    const auto* dup = cursiv::ast_cast<ast::Instr>(program->opcodes[9]);
    const auto* call = cursiv::ast_cast<ast::Instr>(program->opcodes[12]);
    REQUIRE(dup);
    CHECK(dup->mnemonic == "DUPN");
    CHECK(dup->data == "0x80");
    REQUIRE(call);
    CHECK(call->mnemonic == "CALLF");
    CHECK(call->data == "0x0010");
    const auto valid =
        cursiv::test::validationHelper(language.language, source);
    CHECK(valid.diagnostics.empty());
    const auto empty = cursiv::test::expectCleanParse(parser, "");
    const auto* emptyProgram = cursiv::ast_cast<ast::Program>(empty.value);
    REQUIRE(emptyProgram);
    CHECK(emptyProgram->opcodes.empty());

    for (const auto& [text, code] :
         {std::pair{"BOGUS", "evmbytecode.opcode"},
          std::pair{"PUSH01 0x00", "evmbytecode.pushWidth"},
          std::pair{"DUPN 0x5b", "evmbytecode.operand"},
          std::pair{"STOP 0x12", "evmbytecode.immediate"},
          std::pair{"DUPN STOP", "evmbytecode.immediate"}}) {
      cursiv::test::expectCleanParse(parser, text, text);

      const auto validation =
          cursiv::test::validationHelper(language.language, text);
      bool found = false;
      for (const auto& diagnostic : validation.diagnostics)
        found |= diagnostic.code && diagnostic.code->isString() &&
                 diagnostic.code->string() == code;
      CHECK(found);
    }
  }

  // Only `PUSH` and a number alone is a push; any longer or other word is a
  // mnemonic of its own.
  {
    const std::string source =
        "PUSH1 0x80 PUSH12A 0x80 PUSH1_ PUSH PUSHA1 PUSH_1 xPUSH1 PUSH01";
    const auto parsed = cursiv::test::expectCleanParse(parser, source, source);
    const auto* program = cursiv::ast_cast<ast::Program>(parsed.value);
    REQUIRE(program);
    std::string words;
    for (const auto* opcode : program->opcodes) {
      if (const auto* push = as<ast::Push>(opcode))
        words += "push " + std::string(push->mnemonic) + ";";
      else if (const auto* instr = as<ast::Instr>(opcode))
        words += std::string(instr->mnemonic) + ";";
    }
    CHECK(words ==
          "push PUSH1;PUSH12A;PUSH1_;PUSH;PUSHA1;PUSH_1;xPUSH1;push PUSH01;");
  }

  // The upstream corpus: one clean document, checked structurally and for a
  // handful of real values -- the PUSH immediates and the one unresolved
  // byte no mnemonic names.
  int count = 0;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    const fs::path path = entry.path();

    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text, path.filename().string());

    const auto* program = as<ast::Program>(result.value);
    REQUIRE(program != nullptr);
    REQUIRE(program->opcodes.size() == 914);

    const auto* first = as<ast::Push>(program->opcodes[0]);
    REQUIRE(first != nullptr);
    CHECK(first->mnemonic == "PUSH1");
    CHECK(first->data == "0x80");

    const auto* third = as<ast::Instr>(program->opcodes[2]);
    REQUIRE(third != nullptr);
    CHECK(third->mnemonic == "MSTORE");

    const auto* unknown = as<ast::Unknown>(program->opcodes[893]);
    REQUIRE(unknown != nullptr);
    CHECK(unknown->data == "fe");

    const auto* last = as<ast::Push>(program->opcodes[913]);
    REQUIRE(last != nullptr);
    CHECK(last->mnemonic == "PUSH2");
    CHECK(last->data == "0x6464");

    ++count;
  }
  REQUIRE(count != 0);

  // This port's own coverage document: every plain mnemonic, PUSH1..PUSH32,
  // and the UNKNOW form (with and without the optional space).
  {
    const std::string text = cursiv::test::readFile(
        (fs::path(CURSIV_TEST_DIR) / "coverage.evm").string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* program = as<ast::Program>(result.value);
    REQUIRE(program != nullptr);
    REQUIRE(program->opcodes.size() == 160);

    const auto* first = as<ast::Instr>(program->opcodes[0]);
    REQUIRE(first != nullptr);
    CHECK(first->mnemonic == "STOP");

    // Opcode 125 (0-indexed) is PUSH1, the first of the 32 PUSH entries.
    const auto* push1 = as<ast::Push>(program->opcodes[125]);
    /* "0xHH" */
    REQUIRE(push1 != nullptr);
    CHECK(push1->mnemonic == "PUSH1");
    REQUIRE(push1->data.size() == 4);

    const auto* push32 = as<ast::Push>(program->opcodes[156]);
    /* "0x" + 64 hex digits */
    REQUIRE(push32 != nullptr);
    CHECK(push32->mnemonic == "PUSH32");
    REQUIRE(push32->data.size() == 66);

    const auto* unknown1 = as<ast::Unknown>(program->opcodes[157]);
    REQUIRE(unknown1 != nullptr);
    CHECK(unknown1->data == "ab");

    const auto* unknown2 = as<ast::Unknown>(program->opcodes[158]);
    REQUIRE(unknown2 != nullptr);
    CHECK(unknown2->data == "FF");

    const auto* unknown3 = as<ast::Unknown>(program->opcodes[159]);
    REQUIRE(unknown3 != nullptr);
    CHECK(unknown3->data == "12");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("evmbytecode_grammar_test");
}
