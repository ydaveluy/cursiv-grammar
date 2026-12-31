#include <string>
#include <string_view>
#include <variant>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "gc_cases.hpp"
#include "modern_cases.hpp"
#include "wat/CoreServices.hpp"
#include "wat/ast.hpp"

namespace {

namespace ast = wat::ast;

template <class T>
const T* as(const cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(n)
             : nullptr;
}

ast::Module* module_of(const ast::Cmd& c) {
  const ast::Module* const* m = std::get_if<ast::Module*>(&c);
  return m != nullptr ? const_cast<ast::Module*>(*m) : nullptr;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<wat::WatCoreServices, wat::WatSharedCoreServices,
                             wat::install_core_module>();
  wat_gc_audit::run(language);

  wat_audit::modern_cases(language);
  for (const char* path :
       {CURSIV_EXAMPLE_DIR "/maze.wat", CURSIV_EXAMPLE_DIR "/snake.wat"}) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }
  const std::string corpusPath =
      std::string(CURSIV_EXAMPLE_DIR) + "/shared1.wat";
  const std::string corpusText = cursiv::test::readFile(corpusPath);
  REQUIRE(!corpusText.empty());

  const cursiv::ParseResult corpus = cursiv::test::expectCleanParse(
      *language.language.parser, corpusText, corpusPath);

  const ast::Script* const script = as<ast::Script>(corpus.value);
  REQUIRE(script != nullptr);
  REQUIRE(script->cmds.size() == 1);
  ast::Module* const mod = module_of(script->cmds[0]);
  REQUIRE(mod != nullptr);
  REQUIRE(mod->fields.size() == 4);

  ast::Import* const memImport = std::get<ast::Import*>(mod->fields[0]);
  REQUIRE(memImport != nullptr);
  CHECK(memImport->kind == "memory");
  CHECK(memImport->module_ == "js");
  CHECK(memImport->name == "memory");
  CHECK(memImport->min == "1");
  ast::Import* const tableImport = std::get<ast::Import*>(mod->fields[1]);
  REQUIRE(tableImport != nullptr);
  CHECK(tableImport->kind == "table");
  CHECK(tableImport->elemType == "funcref");
  ast::TypeDef* const typeDef = std::get<ast::TypeDef*>(mod->fields[2]);
  REQUIRE(typeDef != nullptr);
  CHECK(typeDef->name == "$void_to_i32");
  REQUIRE(typeDef->results.size() == 1);
  CHECK(typeDef->results[0] == "i32");
  ast::Func* const doIt = std::get<ast::Func*>(mod->fields[3]);
  REQUIRE(doIt != nullptr);
  REQUIRE(doIt->exports.size() == 1);
  CHECK(doIt->exports[0] == "doIt");
  REQUIRE(doIt->body.size() == 5);
  CHECK(doIt->body[0]->op == "i32.const");
  REQUIRE(doIt->body[0]->args.size() == 1);
  CHECK(std::get<std::string>(doIt->body[0]->args[0]) == "0");
  CHECK(doIt->body[2]->op == "i32.store");
  CHECK(doIt->body[4]->op == "call_indirect");
  REQUIRE(doIt->body[4]->args.size() == 1);
  REQUIRE(std::get_if<ast::Instr*>(&doIt->body[4]->args[0]) != nullptr);
  CHECK(std::get<ast::Instr*>(doIt->body[4]->args[0])->op == "type");
  REQUIRE(std::get<ast::Instr*>(doIt->body[4]->args[0])->args.size() == 1);
  CHECK(std::get<ast::Use*>(
            std::get<ast::Instr*>(doIt->body[4]->args[0])->args[0])
            ->target.refText == "$void_to_i32");

  const std::string instrText = cursiv::test::readFile(
      std::string(CURSIV_TEST_DIR) + "/instructions.wat");
  REQUIRE(!instrText.empty());
  const cursiv::ParseResult instr =
      cursiv::test::expectCleanParse(*language.language.parser, instrText);

  const ast::Script* const instrScript = as<ast::Script>(instr.value);
  ast::Module* const instrMod =
      instrScript != nullptr && instrScript->cmds.size() == 1
          ? module_of(instrScript->cmds[0])
          : nullptr;
  REQUIRE(instrMod != nullptr);
  REQUIRE(instrMod->fields.size() == 18);
  ast::Global* mutGlobal = nullptr;
  ast::Table* table = nullptr;
  ast::Memory* memory = nullptr;
  ast::Elem* elem = nullptr;
  ast::Data* data = nullptr;
  ast::Start* start = nullptr;
  int funcCount = 0;
  for (const ast::ModuleField& f : instrMod->fields) {
    if (ast::Global* const* g = std::get_if<ast::Global*>(&f);
        g != nullptr && *g != nullptr && (*g)->name == "$g")
      mutGlobal = *g;
    else if (ast::Table* const* t = std::get_if<ast::Table*>(&f); t != nullptr)
      table = *t;
    else if (ast::Memory* const* m = std::get_if<ast::Memory*>(&f);
             m != nullptr)
      memory = *m;
    else if (ast::Elem* const* e = std::get_if<ast::Elem*>(&f); e != nullptr)
      elem = *e;
    else if (ast::Data* const* d = std::get_if<ast::Data*>(&f); d != nullptr)
      data = *d;
    else if (ast::Start* const* s = std::get_if<ast::Start*>(&f); s != nullptr)
      start = *s;
    else if (std::holds_alternative<ast::Func*>(f))
      ++funcCount;
  }
  REQUIRE(mutGlobal != nullptr);
  REQUIRE(mutGlobal->mutable_);
  CHECK(mutGlobal->valueType == "i32");
  REQUIRE(table != nullptr);
  CHECK(table->min == "2");
  CHECK(table->max == "10");
  CHECK(table->elemType == "funcref");
  REQUIRE(memory != nullptr);
  REQUIRE(memory->exports.size() == 1);
  CHECK(memory->exports[0] == "mem");
  CHECK(memory->min == "1");
  CHECK(memory->max == "4");
  REQUIRE(elem != nullptr);
  REQUIRE(elem->funcVars.size() == 2);
  REQUIRE(data != nullptr);
  REQUIRE(data->strings.size() == 1);
  CHECK(data->strings[0] == "hi");
  REQUIRE(start != nullptr);
  CHECK(std::get<ast::Use*>(start->func)->target.refText == "$init");
  CHECK(funcCount == 9);

  const std::string headerlessText =
      cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/headerless.wat");
  const cursiv::ParseResult headerless =
      cursiv::test::expectCleanParse(*language.language.parser, headerlessText);

  const ast::Script* const headerlessScript = as<ast::Script>(headerless.value);
  REQUIRE(headerlessScript != nullptr);
  CHECK(headerlessScript->cmds.empty());
  REQUIRE(headerlessScript->fields.size() == 3);

  const std::string scriptText =
      cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/script.wat");
  const cursiv::ParseResult scr =
      cursiv::test::expectCleanParse(*language.language.parser, scriptText);

  const ast::Script* const scrRoot = as<ast::Script>(scr.value);
  REQUIRE(scrRoot != nullptr);
  REQUIRE(scrRoot->cmds.size() == 11);
  REQUIRE(module_of(scrRoot->cmds[0]) != nullptr);
  const ast::Assertion* const ret =
      std::get_if<ast::Assertion*>(&scrRoot->cmds[2]) != nullptr
          ? *std::get_if<ast::Assertion*>(&scrRoot->cmds[2])
          : nullptr;
  REQUIRE(ret != nullptr);
  CHECK(ret->kind == "assert_return");
  REQUIRE(ret->results.size() == 1);
  bool sawRegister = false, sawBinQuote = false;
  for (const ast::Cmd& c : scrRoot->cmds) {
    if (std::holds_alternative<ast::Register*>(c)) sawRegister = true;
    if (const ast::Assertion* const* a = std::get_if<ast::Assertion*>(&c);
        a != nullptr && *a != nullptr &&
        std::holds_alternative<ast::BinQuoteModule*>((*a)->module_))
      sawBinQuote = true;
  }
  REQUIRE(sawRegister);
  REQUIRE(sawBinQuote);

  const std::string_view bad = "(module (func $f)";
  const cursiv::ParseResult badResult =
      language.language.parser->parse(bad, cursiv::kNoCancel);
  CHECK(badResult.cst().recovered());
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("wat_grammar_test");
}
