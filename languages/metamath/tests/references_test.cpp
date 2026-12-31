// How names link: symbols to `$c` and `$v`, proof steps to the statements
// before them, within their `${ $}` blocks.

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
#include "metamath/LspModule.hpp"
#include "metamath/ast.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<metamath::MetamathServices,
                       metamath::MetamathSharedServices>
      language = cursiv::createLspLanguage<
          metamath::MetamathServices, metamath::MetamathSharedServices,
          metamath::install_core_module, metamath::install_lsp_module>();
  const metamath::MetamathServices& services = language.language;
  const metamath::MetamathSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unresolved(std::string_view type, std::string_view name) {
  return "Could not resolve reference to " + std::string(type) + " named '" +
         std::string(name) + "'.";
}
std::string label(std::string_view name) {
  return unresolved("LabeledStatement or ProofStep", name);
}

const std::string kHead =
    "$c wff |- $.\n$v ph $.\nwph $f wff ph $.\nax $a |- ph $.\n";

void each_kind_of_name_links() {
  const World world;
  for (const auto& text : {
           std::string("$c <|wff|> $.\nax $a <|>wff $.\n"),
           std::string("${ $v <|x|> $. a $a <|>x $. $}\n"),
           std::string("$c t $.\n<|l|> $a t $.\nth $p t $= <|>l $.\n"),
           std::string("$c t $.\n<|l|> $a t $.\nth $p t $= ( <|>l ) A $.\n"),
           std::string("$c t $.\nl $a t $.\nth $p t $= <|g|>:l <|>g $.\n"),
           std::string("$c t $.\n<|l|> $a t $.\nth $p t $= th=<|>l $.\n"),
           std::string("$c t $.\nl $a t $.\n<|th|> $p t $= <|>th=l $.\n"),
           std::string("$c t $.\n${ <|h|> $e t $. a $a t $. $}\nl $a t $.\n"
                       "th $p t $= <|>h=l th=a $.\n"),
       })
    ct::expectGoToDefinition(world.services, {.text = text});
}

void references_and_rename_follow_the_links() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = "$c <|<|>wff|> $.\nax $a <|wff|> $.\nby $a <|wff|> $.\n",
       .includeDeclaration = true});
  ct::expectRename(world.services, {.text = "$c t $.\n<|<|>ax|> $a t $.\n"
                                            "th $p t $= <|ax|> $.\n"
                                            "to $p t $= ( <|ax|> ) A $.\n",
                                    .newName = "base"});
  ct::expectRename(world.services,
                   {.text = "$c wff $.\n$v ph $.\n<|<|>wph|> $f wff ph $.\n"
                            "ax $a wff ph $.\n"
                            "th $p wff ph $= <|wph|>=<|wph|> th=ax $.\n",
                    .newName = "new"});
}

// A name is used after its declaration and, when a block declares it, before
// the block ends. An axiom stays usable.
void names_follow_blocks_and_order() {
  const World world;
  for (const auto* source :
       {"$c t t $.", "$c t $. $v t $.", "$v x $. $v x $.",
        "${ $v x $. $} $c x $.", "$v x $. ${ $v x $. $}", "$v x y $. $d x x $.",
        "$v x y $. $d x y x $.", "$c t $. $v x $. $d t x $.",
        "$c t $. $v x $. h $f t t $.", "$v x y $. h $f x y $."}) {
    const auto result = ct::validationHelper(world.services, source);
    CHECK(result.diagnostics.size() == 1);
  }
  for (const auto* source :
       {"${ $v x $. $} $v x $.", "$c t $. $v x $. h $f t x $.",
        "$v x y z $. $d x y z $. $d z y $.",
        "$v x $. ${ $v y $. $d x y $. $} ${ $v y $. $d y x $. $}"})
    CHECK(ct::validationHelper(world.services, source).diagnostics.empty());
  for (const auto& [text, message] : {
           std::pair{std::string("a $a wff $.\n$c wff $."),
                     unresolved("Symbol", "wff")},
           std::pair{std::string("${ $v x $. $}\na $a x $."),
                     unresolved("Symbol", "x")},
           std::pair{kHead + "th $p |- ph $= later $.\nlater $a |- ph $.",
                     label("later")},
           std::pair{kHead + "th $p |- ph $= th $.", label("th")},
           std::pair{kHead + "${ e $e |- ph $. $}\nth $p |- ph $= e $.",
                     label("e")},
           std::pair{kHead + "${ e $e |- ph $. ${ $} $}\nth $p |- ph $= e $.",
                     label("e")},
           std::pair{kHead + "${ f $f wff ph $. $}\nth $p |- ph $= f $.",
                     label("f")},
           std::pair{kHead + "th $p |- ph $= g g:ax $.", label("g")},
           std::pair{kHead + "one $p |- ph $= g:ax $.\n"
                             "two $p |- ph $= g $.",
                     label("g")},
           std::pair{kHead + "th $p |- ph $= ( no ) A $.", label("no")},
           std::pair{kHead + "th $p |- ph $= no=wph th=ax $.",
                     unresolved("LabeledStatement", "no")},
           std::pair{kHead + "th $p |- ph $= to=wph th=ax $.\n"
                             "to $p |- ph $= wph ax $.",
                     unresolved("LabeledStatement", "to")},
       }) {
    const auto result = ct::validationHelper(world.services, text);
    ct::expectError(result, message);
    CHECK(result.diagnostics.size() == 1);
  }
  for (const auto& text : {
           kHead + "${ a $a |- ph $. $}\nth $p |- ph $= a $.",
           kHead + "${ e $e |- ph $. th $p |- ph $= e $. $}",
           kHead + "${ ${ $} e $e |- ph $. $}\nth $p |- ph $= ? $.",
       })
    CHECK(ct::validationHelper(world.services, text).diagnostics.empty());
}

void an_include_may_declare_any_name() {
  const World world;
  CHECK(ct::validationHelper(world.services,
                             "$[ base.mm $]\nth $p |- ph $= wph ax $.")
            .diagnostics.empty());
}

// An include is textual: the files on both sides share their names.
void an_included_file_may_use_any_name() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///main.mm", "$[ base.mm $] $[ lib/ax.mm $]"},
               {"file:///base.mm", "$c t $."},
               {"file:///ax.mm", "a $a t $."},
               {"file:///other.mm", "b $a t $."}},
              cursiv::kNoCancel, {.validation = true});
  CHECK(files.at("file:///ax.mm").document->diagnostics.empty());
  ct::expectIssue(*files.at("file:///other.mm").document,
                  {.message = unresolved("Symbol", "t")});
}

// The label check alone reports a malformed label.
void a_malformed_label_is_reported_once() {
  const World world;
  const auto result =
      ct::validationHelper(world.services, kHead + "th $p |- ph $= a*b $.");
  ct::expectError(
      result, "A proof label must contain letters, digits, '.', '_' or '-'");
  CHECK(result.diagnostics.size() == 1);
}

void completion_offers_the_names_in_scope() {
  const World world;
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = kHead + "${ gone $e |- ph $. $}\nth $p |- ph $= <|> $.\n"
                          "after $a |- ph $.",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "wph"));
            CHECK(ct::offers(list, "ax"));
            CHECK(!ct::offers(list, "gone"));
            CHECK(!ct::offers(list, "after"));
            CHECK(!ct::offers(list, "wff"));
          }});
  // A tag set further in the proof is not in scope yet.
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = kHead + "th $p |- ph $= g:ax ax <|> h:ax $.",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "g"));
            CHECK(!ct::offers(list, "h"));
          }});
}

void a_file_ignores_the_names_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.mm", "$c t $."}, {"file:///two.mm", "a $a t $."}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.mm").document,
                  {.message = unresolved("Symbol", "t")});
}

// example2.mm is an excerpt: it uses symbols that it does not declare.
void the_examples_link() {
  const World world;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto result = ct::validationHelper(
        world.services, ct::readFile(entry.path().string()));
    CHECK(result.diagnostics.empty() ==
          (entry.path().filename() != "example2.mm"));
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  each_kind_of_name_links();
  references_and_rename_follow_the_links();
  names_follow_blocks_and_order();
  an_include_may_declare_any_name();
  an_included_file_may_use_any_name();
  a_malformed_label_is_reported_once();
  completion_offers_the_names_in_scope();
  a_file_ignores_the_names_of_other_files();
  the_examples_link();
  return ct::report("metamath_references_test");
}
