// What names link to: a reference and the target of its name in the document.

#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "restructuredtext/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<restructuredtext::RestructuredtextServices,
                       restructuredtext::RestructuredtextSharedServices>
      language = cursiv::createLspLanguage<
          restructuredtext::RestructuredtextServices,
          restructuredtext::RestructuredtextSharedServices,
          restructuredtext::install_core_module,
          restructuredtext::install_lsp_module>();
  const restructuredtext::RestructuredtextServices& services =
      language.language;
};

void references_reach_their_target() {
  const World world;
  ct::expectGoToDefinition(
      world.services,
      {.text = ".. <|_docs:|> https://example.org/\n\nSee Do<|>cs_.\n"});
  ct::expectGoToDefinition(
      world.services,
      {.text = ".. <|_The manual:|> x.html\n\nSee `the Man<|>ual`_.\n"});
  ct::expectGoToDefinition(world.services,
                           {.text = "A <|_`spot`|> and a sp<|>ot_.\n"});
  ct::expectGoToDefinition(world.services,
                           {.text = "Read `two\nwo<|>rds`_ first.\n\n- item\n\n"
                                    "  .. <|_two words:|>\n\n  text\n"});
  ct::expectFindReferences(
      world.services,
      {.text = ".. <|_a<|>a:|> x\n\n<|aa_|>, <|`AA`_|> and\n<|Aa_|>.\n",
       .includeDeclaration = true});
}

// The alias of `text <name_>`_, the spelling of a declared name, and letters
// of other scripts.
void names_are_read_as_docutils_reads_them() {
  const World world;
  for (const auto* const text :
       {".. <|_JSON-GET:|> x\n\nSee `GET <JSON-GET_>`_ and `GET "
        "<JSON<|>-GET_>`__.\n",
        ".. <|_two words:|> x\n\nSee `a <two\nwo<|>rds_>`_.\n",
        ".. <|_N3276 :|> x\n\nSee N32<|>76_.\n",
        ".. <|_big  name:|> x\n\nSee `big na<|>me`_.\n",
        ".. <|_One\\: \"Days\":|> x\n\nSee `One: \"Da<|>ys\"`_.\n",
        ".. <|_a\\:b:|> x\n\nSee `a\\:<|>b`_.\n",
        // Neither is an alias: no blank before `<`, and an escaped `_`.
        ".. <|_a<b_>:|> x\n\nSee `a<<|>b_>`_.\n",
        ".. <|_c <d_>:|> x\n\nSee `c <<|>d\\_>`_.\n",
        "An <|_`inline\ntarget`|>.\n\nSee `inline tar<|>get`_.\n",
        ".. <|_gr\xc3\xb6\xc3\x9f"
        "e:|> x\n\nSee gr\xc3\xb6<|>\xc3\x9f"
        "e_.\n",
        // Punctuation before a name, and a digit that is not ASCII.
        ".. <|_\xc3\xa9t\xc3\xa9:|> x\n\n(\xc3\xa9t<|>\xc3\xa9_).\n",
        ".. <|_n\xc2\xb2:|> x\n\nSee n<|>\xc2\xb2_.\n",
        // An alias alone, after two backslashes, and a `_>` with no `<`.
        ".. <|_a:|> x\n\nSee `<a<|>_>`_.\n",
        ".. <|_d\\\\:|> x\n\nSee `c <<|>d\\\\_>`_.\n",
        ".. <|_a_>:|> x\n\nSee `a<|>_>`_.\n"})
    ct::expectGoToDefinition(world.services, {.text = text});
  ct::expectFindReferences(world.services,
                           {.text = ".. <|_a<|>a:|> x\n\n<|`t <aa_>`_|>.\n",
                            .includeDeclaration = true});
  // No reference where a letter or a digit follows the `_`.
  ct::expectFindReferences(
      world.services,
      {.text = ".. <|_a<|>b:|> x\n\n<|ab_|>, ab_\xc3\xa9 and ab_1.\n",
       .includeDeclaration = true});
}

// Titles, footnotes and directives declare names too, so none is reported.
void unknown_names_stay_quiet() {
  const World world;
  CHECK(ct::validationHelper(world.services,
                             "Title\n=====\n\nSee title_ and `no where`_.\n")
            .diagnostics.empty());
}

// A use in a directive or a footnote is plain text, which a rename would miss.
void there_is_no_rename() {
  const World world;
  CHECK(!world.services.renameProvider);
}

// A new reference is written whole; inside one, the name alone.
void completion_offers_targets() {
  const World world;
  const auto offers = [&](std::string text, std::string_view name,
                          std::string_view written) {
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text = std::move(text),
            .assertion = [&](const cursiv::lsp::CompletionList& list) {
              CHECK(ct::offers(list, name));
              for (const auto& item : list.items) {
                if (item.label != name) continue;
                const auto* const edit =
                    std::get_if<cursiv::TextEdit>(&*item.textEdit);
                CHECK(edit && edit->newText == written);
                CHECK(edit && edit->range.start.line == edit->range.end.line);
              }
            }});
  };
  const std::string targets = ".. _docs: x\n\nA _`big spot`.\n\n";
  offers(targets + "See <|>", "docs", "docs_");
  offers(targets + "See <|>", "big spot", "`big spot`_");
  offers(targets + "See do<|>cs_.\n", "docs", "docs");
  // An open backtick is replaced too.
  for (const auto* const typed : {"`big s<|>", "`b<|> there."})
    offers(targets + "See " + typed, "big spot", "`big spot`_");
  offers(targets + "See `the\nbig s<|>", "big spot", "`big spot`_");
  // The alias of `text <name_>`_ takes no backticks.
  for (const auto* const typed : {"`the text <<|>", "`the text <big s<|>",
                                  "`the\ntext <big s<|>", "`<big s<|>"})
    offers(targets + "See " + typed, "big spot", "big spot_");
  offers(targets + "See `the text <do<|>", "docs", "docs_");
  // A `<` that follows a word opens no alias.
  offers(targets + "See `big<<|>", "big spot", "`big spot`_");
  // No backtick is open: each is closed, or opens no name.
  for (const auto* const before :
       {"`a`_ and ", "`a.` and ", "`big\nspot`_ and ", "Don`t ", "``a "})
    offers(targets + before + "do<|>", "docs", "docs_");
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = targets + "A ``x`` `a`_ and `big <|>",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            for (const auto& item : list.items) {
              const auto& edit =
                  std::get<cursiv::TextEdit>(item.textEdit.value());
              CHECK(edit.range.start.character == 17);
              CHECK(item.filterText == "`" + item.label);
            }
            CHECK(!list.items.empty());
          }});
}

void the_examples_link() {
  const World world;
  auto text = ct::readFile(CURSIV_EXAMPLE_DIR "/pep-0257.rst");
  text.replace(text.find("Docutils_ "), 9, "Docu<|>tils_");
  text.replace(text.find("_Docutils:"), 10, "<|_Docutils:|>");
  ct::expectGoToDefinition(world.services, {.text = text});
}

}  // namespace

int main() {
  ct::countExpectations();
  references_reach_their_target();
  names_are_read_as_docutils_reads_them();
  unknown_names_stay_quiet();
  there_is_no_rename();
  completion_offers_targets();
  the_examples_link();
  return ct::report("restructuredtext_references_test");
}
