// How backreferences, subroutine calls and conditions link to the named groups
// of the pattern, and what the editor makes of those links.

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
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
#include "pcre/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<pcre::PcreServices, pcre::PcreSharedServices> language =
      cursiv::createLspLanguage<pcre::PcreServices, pcre::PcreSharedServices,
                                pcre::install_core_module,
                                pcre::install_lsp_module>();
  const pcre::PcreServices& services = language.language;
  const pcre::PcreSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Group named '" + std::string(name) +
         "'.";
}

std::vector<std::string> messages(const World& world, std::string text) {
  std::vector<std::string> found;
  for (const auto& diagnostic :
       ct::validationHelper(world.services, std::move(text)).diagnostics)
    found.push_back(diagnostic.message);
  return found;
}

void every_form_links_to_its_group() {
  const World world;
  for (const auto* const use :
       {R"(\k<<|>n>)", R"(\k'<|>n')", R"(\k{<|>n})", R"(\g{<|>n})",
        R"((?P=<|>n))", R"((?&<|>n))", R"((?P><|>n))", R"(\g<<|>n>)",
        R"(\g'<|>n')", "(?(<|>n)x)", "(?(<<|>n>)x)", "(?('<|>n')x)",
        "(?(R&<|>n)x)"})
    ct::expectGoToDefinition(world.services,
                             {.text = std::string("(?<<|n|>>a)") + use});
  // A group may follow its use, and sit anywhere in the pattern.
  ct::expectGoToDefinition(world.services,
                           {.text = R"(\k<<|>n>x|(y(?<<|n|>>a)))"});
  ct::expectFindReferences(
      world.services, {.text = R"((?<<|<|>n|>>a)\k<<|n|>>(?(<|n|>)b)(?&<|n|>))",
                       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = R"((?'<|n|>'a)\k<<|<|>n|>>(?(<<|n|>>)b|\g{<|n|>}))",
                    .newName = "key"});
}

void an_unknown_group_is_an_error() {
  const World world;
  for (const auto* const use :
       {R"(\k<x>)", R"((?&x))", "(?(x)a)", "(?(<x>)a)", "(?(R&x)a)", "(?(Rx)a)",
        "(?(DEFINEx)a)", "(?(assert)a)"})
    CHECK(messages(world, std::string("(?<n>a)") + use).size() == 1);
  CHECK(messages(world, R"((?<n>a)\k<N>)") == std::vector{unresolved("N")});
}

// Numbers, `R` and `DEFINE` are not names, and `('` may open a group.
void other_conditions_are_not_names() {
  const World world;
  for (const auto* const text :
       {"(a)(?(1)b)", "(a)(?(-1)b)", "(?(+1)a)(b)", "(?(R)a)", "(?(R1)a)(b)",
        "(?(DEFINE)a)", "(?('?)X)", "(?(<?)X)", "(?(R&?)X)",
        "(?(R1x)a)(?<R1x>b)", "(?(Ry)a)(?<Ry>b)"})
    CHECK(messages(world, text).empty());
  // `R&` and a name open a recursion condition, whatever comes next.
  CHECK(!messages(world, "(?(R&n?)x)(?<n>a)").empty());
}

// With `(?J)` several groups share a name: all of them are meant.
void a_shared_name_means_every_group() {
  const World world;
  ct::expectFindReferences(
      world.services, {.text = R"((?J)(?<<|n|>>a)|(?<<|n|>>b)\k<<|<|>n|>>)",
                       .includeDeclaration = true});
}

void completion_offers_the_groups_of_the_pattern() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///other.pcre", "(?<elsewhere>a)"}}, cursiv::kNoCancel);
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = R"((?<here>a)(x(?<there>b))(c)\k<<|>>)",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "here"));
            CHECK(ct::offers(list, "there"));
            CHECK(!ct::offers(list, "elsewhere"));
            CHECK(list.items.size() == 2);
          }});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "(?<here>a)(?(R&h<|>)x)",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "here"));
          }});
}

// The files that list the syntax name groups that they do not declare.
void the_examples_link() {
  const World world;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    std::size_t unknown = 0;
    for (const auto& message :
         messages(world, ct::readFile(entry.path().string())))
      unknown += message.starts_with("Could not resolve");
    const auto file = entry.path().filename();
    CHECK(unknown == (file == "backreference.pcre"          ? 5u
                      : file == "conditional_pattern.pcre"  ? 5u
                      : file == "subroutine_reference.pcre" ? 4u
                      : file == "various.pcre"              ? 3u
                                                            : 0u));
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  every_form_links_to_its_group();
  an_unknown_group_is_an_error();
  other_conditions_are_not_names();
  a_shared_name_means_every_group();
  completion_offers_the_groups_of_the_pattern();
  the_examples_link();
  return ct::report("pcre_references_test");
}
