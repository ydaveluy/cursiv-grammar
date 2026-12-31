// How `$name`s link: functions and globals in their module, parameters and
// locals in their function, labels in their block.

#include <filesystem>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/WorkspaceManager.hpp"
#include "wat/LspModule.hpp"
#include "wat/ast.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<wat::WatServices, wat::WatSharedServices> language =
      cursiv::createLspLanguage<wat::WatServices, wat::WatSharedServices,
                                wat::install_core_module,
                                wat::install_lsp_module>();
  const wat::WatServices& services = language.language;
  const wat::WatSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Declaration named '" +
         std::string(name) + "'.";
}

void each_kind_of_name_links() {
  const World world;
  for (const auto* const text : {
           "(module (func <|$f|>) (func (call <|>$f)))",
           "(module (func <|$f|>) (func return_call <|>$f))",
           "(module (func <|$f|>) (func (ref.func <|>$f) drop))",
           "(module (import \"a\" \"b\" (func <|$f|>)) (start <|>$f))",
           "(module (func <|$f|>) (export \"f\" (func <|>$f)))",
           "(module (func <|$f|>) (table funcref (elem <|>$f)))",
           "(module (func <|$f|>) (elem declare func <|>$f))",
           "(module (global <|$g|> i32 (i32.const 0))"
           " (func (global.get <|>$g) drop))",
           "(module (global <|$g|> i32 (i32.const 0))"
           " (export \"g\" (global <|>$g)))",
           "(module (import \"a\" \"b\" (global <|$g|> i32))"
           " (func global.get <|>$g drop))",
           "(module (func (param <|$x|> i32) local.get <|>$x drop))",
           "(module (func (local <|$x|> i32) (local.set <|>$x (i32.const 1))))",
           // A label covers its block, the nearest one first.
           "(module (func (block <|$l|> (br <|>$l))))",
           "(module (func block <|$l|> br <|>$l end))",
           "(module (func block <|$l|> end <|>$l))",
           "(module (func (block <|$l|> (br_on_null <|>$l))))",
           "(module (func (block <|$l|> (br_on_cast_desc_eq <|>$l anyref"
           " (ref null $s)))))",
           "(module (func (block <|$l|> (try (do (rethrow <|>$l))))))",
           "(module (func (block <|$l|> (try_table (catch_ref $t <|>$l)))))",
           "(module (func loop <|$l|> i32.const 0 br_if <|>$l end))",
           "(module (func (block $l (block <|$l|> (br_table <|>$l 0)))))",
           "(module (func (if <|$l|> (i32.const 0) (then br <|>$l))))",
           "(module (func (block <|$l|> (try_table (catch $t <|>$l)))))",
           // One name space per kind.
           "(module (func $x) (global <|$x|> i32 (i32.const 0))"
           " (func (param $x i32) (global.get <|>$x) drop))",
       })
    ct::expectGoToDefinition(world.services, {.text = text});
}

void references_and_rename_follow_the_links() {
  const World world;
  const std::string text =
      "(module (func <|<|>$f|>) (func call <|$f|> (call <|$f|>))\n"
      " (export \"f\" (func <|$f|>)) (start <|$f|>))\n";
  ct::expectFindReferences(world.services,
                           {.text = text, .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = "(module (func block <|<|>$out|> br <|$out|>"
                            " end <|$out|>))",
                    .newName = "$done"});
}

void an_unknown_name_is_an_error() {
  const World world;
  for (const auto* const text : {
           "(module (func (call $no)))",
           "(module (func (global.get $no) drop))",
           "(module (func (local.get $no) drop))",
           "(module (func br $no))",
           "(module (start $no))",
           // Outside its function or its block.
           "(module (func (local $no i32)) (func (local.get $no) drop))",
           "(module (func block $no end br $no))",
           "(module (func (block $no) (br $no)))",
           // The name of another kind.
           "(module (global $no i32 (i32.const 0)) (func (call $no)))",
           "(module (import \"a\" \"b\" (global $no i32)) (func (call $no)))",
           // The handlers of a block do not see its label.
           "(module (func (try_table $no (catch_all $no))))",
           "(module (func try $no delegate $no))",
       }) {
    const auto result = ct::validationHelper(world.services, text);
    ct::expectError(result, unresolved("$no"));
    CHECK(result.diagnostics.size() == 1);
  }
}

void the_other_names_stay_text() {
  const World world;
  for (const auto* const text : {
           "(module (func (param $p (ref $t)) (struct.new $t) drop))",
           "(module (func (call_indirect $tab (type $t))))",
           "(module (func (throw $tag)))",
           "(module (export \"m\" (memory $m)))",
           // The tag of a `catch` comes before its label.
           "(module (func (block $l (try_table (catch $t $l)))))",
       }) {
    const auto result = ct::validationHelper(world.services, text);
    CHECK(result.diagnostics.empty());
  }
  const auto label =
      ct::validationHelper(world.services, "(module (func block $a end $b))");
  CHECK(label.diagnostics.size() == 1);
}

void completion_offers_the_names_of_one_kind() {
  const World world;
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "(module (global $g i32 (i32.const 0)) (func $f)\n"
                  " (func (param $p i32) (local $x i32) local.get <|>))",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "$p"));
            CHECK(ct::offers(list, "$x"));
            CHECK(!ct::offers(list, "$g"));
            CHECK(!ct::offers(list, "$f"));
          }});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "(module (func $f) (func (param $p i32)\n"
                  "  (local.get )\n  (local.get <|>$p)))",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "$p"));
            CHECK(!ct::offers(list, "$f"));
          }});
}

void a_file_ignores_the_names_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.wat", "(func $f)"},
               {"file:///two.wat", "(module (func (call $f)))"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.wat").document,
                  {.message = unresolved("$f")});
}

void the_examples_link() {
  const World world;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto result = ct::validationHelper(
        world.services, ct::readFile(entry.path().string()));
    CHECK(result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  each_kind_of_name_links();
  references_and_rename_follow_the_links();
  an_unknown_name_is_an_error();
  the_other_names_stay_text();
  completion_offers_the_names_of_one_kind();
  a_file_ignores_the_names_of_other_files();
  the_examples_link();
  return ct::report("wat_references_test");
}
