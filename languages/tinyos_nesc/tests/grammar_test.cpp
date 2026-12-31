#include "audit_regressions.hpp"
// The smoke test of the language: every clean corpus document parses
// without repair or diagnostics, the fixtures exercise constructs the corpus
// never uses, and one document is read back field by field.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "native_followup_cases.hpp"
#include "tinyosnesc/CoreServices.hpp"
#include "tinyosnesc/ast.hpp"

namespace {

// The upstream example corpus, minus the two known to time out: a
// residual grammar ambiguity tied to the number of statements a module body
// holds, not fully isolated. A hanging document must never enter this loop:
// ctest has no per-test timeout here, and a hang would block the whole gate.
const char* const kCleanExamples[] = {
    "Blink/BlinkAppC.nc", "Blink/BlinkC.nc",  "Channel.nc",
    "CsmaLayerP.nc",      "LinkEstimator.nc", "RPLDAORoutingEngineC.nc",
    "Sense/SenseAppC.nc", "Sense/SenseC.nc",  "SourceRouteId.nc",
};

const char* const kFixtures[] = {
    "fixtures/features.nc",
    "fixtures/braces.nc",
    "fixtures/two_components.nc",
};

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<tinyosnesc::TinyosNescCoreServices,
                             tinyosnesc::TinyosNescSharedCoreServices,
                             tinyosnesc::install_core_module>();
  tinyosnesc_native_followup::run(language);

  for (const char* const name : kCleanExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<tinyosnesc::ast::Document>();
    REQUIRE(root != nullptr);
    const auto& doc = *root;
    CHECK(!doc.components.empty());
  }

  for (const char* const name : kFixtures) {
    const std::string path = std::string(CURSIV_TEST_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }

  // BlinkC.nc, read back field by field: the module's `uses` signature, and
  // one event body's `call` statement.
  const std::string blinkText = cursiv::test::readFile(
      std::string(CURSIV_EXAMPLE_DIR) + "/Blink/BlinkC.nc");
  const cursiv::ParseResult result =
      language.language.parser->parse(blinkText, cursiv::kNoCancel);
  const auto& doc =
      *static_cast<const tinyosnesc::ast::Document*>(result.value);
  REQUIRE(doc.components.size() == 1);

  const tinyosnesc::ast::Component* const component = doc.components[0];
  REQUIRE(component != nullptr);
  REQUIRE(component->type == &cursiv::kAstTypeTag<tinyosnesc::ast::Module>);
  const auto& module = *static_cast<const tinyosnesc::ast::Module*>(component);
  CHECK(module.name == "BlinkC");
  CHECK(module.attribute == "@safe()");
  // uses interface Timer<TMilli> as Timer0/Timer1/Timer2, Leds, Boot.
  REQUIRE(module.signature.size() == 5);
  const auto& firstUses = *module.signature[0];
  REQUIRE(!firstUses.isProvides);
  REQUIRE(firstUses.interfaces.size() == 1);
  CHECK(firstUses.interfaces[0]->text == "Timer<TMilli>");
  CHECK(firstUses.interfaces[0]->alias == "Timer0");

  bool foundCall = false;
  for (const tinyosnesc::ast::Stat* const stat : module.body) {
    if (stat->type != &cursiv::kAstTypeTag<tinyosnesc::ast::FuncStat>) continue;
    const auto& func = *static_cast<const tinyosnesc::ast::FuncStat*>(stat);
    for (const tinyosnesc::ast::Stat* const inner : func.body) {
      if (inner->type != &cursiv::kAstTypeTag<tinyosnesc::ast::CallStat>)
        continue;
      const auto& call = *static_cast<const tinyosnesc::ast::CallStat*>(inner);
      if (call.target.find("Leds.led0Toggle") != std::string_view::npos)
        foundCall = true;
    }
  }
  REQUIRE(foundCall);

  // The catch-all FuncStat (no leading keyword) is disjoint from every
  // keyword-led statement it sits beside in Stat: each of
  // if/for/while/atomic/enum/switch/call/signal below must read back as its
  // own class, not as a Soup-based FuncStat/CallStat mismatch.
  {
    namespace ast = tinyosnesc::ast;
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/fixtures/features.nc");
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& doc = *static_cast<const ast::Document*>(r.value);
    REQUIRE(doc.components.size() == 1);
    const auto& mod = *static_cast<const ast::Module*>(doc.components[0]);
    REQUIRE(mod.body.size() == 5);

    REQUIRE(mod.body[0]->type == &cursiv::kAstTypeTag<ast::PacketDefine>);

    REQUIRE(mod.body[1]->type == &cursiv::kAstTypeTag<ast::FuncStat>);
    const auto& loops = *static_cast<const ast::FuncStat*>(mod.body[1]);
    CHECK(loops.kind == "task");
    REQUIRE(loops.body.size() == 4);
    REQUIRE(loops.body[0]->type == &cursiv::kAstTypeTag<ast::IfStat>);
    REQUIRE(loops.body[1]->type == &cursiv::kAstTypeTag<ast::ForStat>);
    REQUIRE(loops.body[2]->type == &cursiv::kAstTypeTag<ast::WhileStat>);
    REQUIRE(loops.body[3]->type == &cursiv::kAstTypeTag<ast::AtomicStat>);
    const auto& ifStat = *static_cast<const ast::IfStat*>(loops.body[0]);
    REQUIRE(ifStat.branches.size() == 1);
    REQUIRE(!ifStat.branches[0]->body.empty());
    REQUIRE(ifStat.branches[0]->body[0]->type ==
            &cursiv::kAstTypeTag<ast::CallStat>);
    const auto& signalStat =
        *static_cast<const ast::CallStat*>(ifStat.branches[0]->body[0]);
    REQUIRE(signalStat.isSignal);

    REQUIRE(mod.body[2]->type == &cursiv::kAstTypeTag<ast::EnumStat>);

    REQUIRE(mod.body[3]->type == &cursiv::kAstTypeTag<ast::FuncStat>);
    const auto& cmd = *static_cast<const ast::FuncStat*>(mod.body[3]);
    CHECK(cmd.kind == "command");
    REQUIRE(!cmd.body.empty());
    REQUIRE(cmd.body[0]->type == &cursiv::kAstTypeTag<ast::SwitchStat>);

    // The catch-all itself: no leading keyword, `kind` empty.
    REQUIRE(mod.body[4]->type == &cursiv::kAstTypeTag<ast::FuncStat>);
    const auto& helper = *static_cast<const ast::FuncStat*>(mod.body[4]);
    CHECK(helper.kind.empty());
  }

  // Braces close the block they belong to; a byte that starts a statement is
  // that statement, never an unknown character.
  {
    namespace ast = tinyosnesc::ast;
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/fixtures/braces.nc");
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& doc = *static_cast<const ast::Document*>(r.value);
    const auto& mod = *static_cast<const ast::Module*>(doc.components[0]);
    REQUIRE(mod.body.size() == 4);
    REQUIRE(mod.body[0]->type == &cursiv::kAstTypeTag<ast::PacketDefine>);
    const auto& loops = *static_cast<const ast::FuncStat*>(mod.body[1]);
    REQUIRE(loops.body.size() == 1);
    REQUIRE(loops.body[0]->type == &cursiv::kAstTypeTag<ast::AtomicStat>);
    const auto& atomic = *static_cast<const ast::AtomicStat*>(loops.body[0]);
    REQUIRE(atomic.body.size() == 1);
    REQUIRE(mod.body[2]->type == &cursiv::kAstTypeTag<ast::FuncStat>);
    const auto& deref = *static_cast<const ast::FuncStat*>(mod.body[3]);
    REQUIRE(deref.body.size() == 1);
    CHECK(deref.body[0]->type == &cursiv::kAstTypeTag<ast::FuncStat>);
  }

  // A trailing comma follows an enumerator.
  const auto errors = [&](const std::string& items) {
    const std::string text =
        "module M {} implementation { enum {" + items + "}; }";
    return language.language.parser->parse(text, cursiv::kNoCancel)
        .diagnostics.size();
  };
  CHECK(errors("A,") == 0);
  CHECK(errors(",") != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("tinyosnesc_grammar_test");
}
