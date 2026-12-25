// The grammar's smoke test: every document under example/ that is not
// expected to fail parses clean, and a few real field values read back
// correctly -- a converter that silently gave the wrong value would still
// pass a structural-only check.

#include <string>
#include <variant>

#include "clif/CoreServices.hpp"
#include "clif/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace ast = clif::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

std::string_view name_of(const ast::Term* term) {
  const auto* name = as<ast::NameTerm>(term);
  return name != nullptr ? name->value : std::string_view{};
}

void native_forms(const cursiv::Parser& parser) {
  const std::string source = R"clif(
(cl:text "urn:native"
  (cl:module "urn:module" (cl:excludes 'x')
    (P (roleset: (r a) (s b)))
    (Q (roleset:)))
  (cl:comment 'group' (R 'a\'b' "n\"m" '\u00e9') (S))
  (T (cl:comment 'term' f)))
)clif";
  const auto result = cursiv::test::expectCleanParse(parser, source);

  bool roles = false, empty_roles = false, grouped = false, term = false,
       string = false, name = false, unicode = false;
  for (const auto* node : result.nodes()) {
    if (const auto* r = cursiv::ast_cast<ast::RolesetAtom>(node)) {
      roles |= r->roles.size() == 2 && name_of(r->roles[0]->role) == "r" &&
               name_of(r->roles[0]->filler) == "a" &&
               name_of(r->roles[1]->role) == "s" &&
               name_of(r->roles[1]->filler) == "b";
      empty_roles |= r->roles.empty();
    }
    if (const auto* c = cursiv::ast_cast<ast::CommentedPhrase>(node))
      grouped |= c->comment == "group" && c->items.size() == 2;
    if (const auto* c = cursiv::ast_cast<ast::CommentedTerm>(node))
      term |= c->comment == "term" && name_of(c->body) == "f";
    if (const auto* s = cursiv::ast_cast<ast::StringTerm>(node)) {
      string |= s->value == "a'b";
      unicode |= s->value == "é";
    }
    if (const auto* n = cursiv::ast_cast<ast::NameTerm>(node))
      name |= n->value == "n\"m";
  }
  REQUIRE(roles);
  REQUIRE(empty_roles);
  REQUIRE(grouped);
  REQUIRE(term);
  REQUIRE(string);
  REQUIRE(name);
  REQUIRE(unicode);
  // A module is a phrase wherever a text is read; a named text is not.
  const auto nested = cursiv::test::expectCleanParse(
      parser,
      "(cl-module a (cl-module b) (cl-text t (cl-module c)) (P))\n"
      "(cl-comment 'x' (cl-module d) (cl-text u))");
  const auto* document = as<ast::Document>(nested.value);
  REQUIRE(document != nullptr);
  REQUIRE(document->items.size() == 2);
  const auto* outer =
      as<ast::Module>(std::get<ast::Phrase*>(document->items[0]));
  const auto* group =
      as<ast::CommentedPhrase>(std::get<ast::Phrase*>(document->items[1]));
  REQUIRE(outer != nullptr);
  REQUIRE(outer->body.size() == 3);
  const auto* inner = as<ast::Module>(std::get<ast::Phrase*>(outer->body[0]));
  CHECK(inner != nullptr && name_of(inner->name) == "b");
  const auto* text = std::get<ast::NamedText*>(outer->body[1]);
  REQUIRE(text->body != nullptr);
  REQUIRE(text->body->phrases.size() == 1);
  CHECK(as<ast::Module>(text->body->phrases[0]) != nullptr);
  CHECK(as<ast::Atom>(std::get<ast::Phrase*>(outer->body[2])) != nullptr);
  REQUIRE(group != nullptr);
  REQUIRE(group->items.size() == 2);
  CHECK(as<ast::Module>(std::get<ast::Phrase*>(group->items[0])) != nullptr);
  CHECK(name_of(std::get<ast::NamedText*>(group->items[1])->name) == "u");

  for (const char* invalid :
       {"(P and)", "(P cl:module)", "(= a =)", "(P 'bad\\q')"}) {
    const auto bad = parser.parse(invalid, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<clif::ClifCoreServices,
                                               clif::ClifSharedCoreServices,
                                               clif::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;
  native_forms(parser);

  // module.clif: colore's own sample, wrapped in one named text.
  {
    const std::string text = cursiv::test::readFile(CURSIV_MODULE_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* doc = as<ast::Document>(result.value);
    REQUIRE(doc != nullptr);
    REQUIRE(doc->items.size() == 1);
    const auto* named = std::get_if<ast::NamedText*>(&doc->items[0]);
    REQUIRE(named != nullptr);
    REQUIRE(*named != nullptr);
    REQUIRE((*named)->name != nullptr);
    CHECK(name_of((*named)->name) ==
          "http://colore.oor.net/algebra/module.clif");
    REQUIRE((*named)->body != nullptr);
    REQUIRE((*named)->body->phrases.size() == 8);
    REQUIRE(as<ast::Module>((*named)->body->phrases[0]) != nullptr);
    CHECK(as<ast::QuantSentence>((*named)->body->phrases[2]) != nullptr);
  }

  {
    const char* const path = CURSIV_EXAMPLE_DIR "/library.clif";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(parser, text, path);
  }

  // logic.clif: this port's own corpus, one of each remaining construct.
  {
    const std::string text = cursiv::test::readFile(CURSIV_LOGIC_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* doc = as<ast::Document>(result.value);
    REQUIRE(doc != nullptr);
    REQUIRE(doc->items.size() == 3);

    const auto* module = std::get_if<ast::Phrase*>(&doc->items[0]);
    const auto* geometry =
        module != nullptr ? as<ast::Module>(*module) : nullptr;
    REQUIRE(geometry != nullptr);
    REQUIRE(geometry->name != nullptr);
    CHECK(name_of(geometry->name) == "geometry");
    REQUIRE(geometry->excludes.size() == 4);
    REQUIRE(as<ast::NumeralTerm>(geometry->excludes[2]) != nullptr);
    CHECK(as<ast::NumeralTerm>(geometry->excludes[2])->value == "7");
    REQUIRE(as<ast::StringTerm>(geometry->excludes[1]) != nullptr);
    CHECK(as<ast::StringTerm>(geometry->excludes[1])->value ==
          "excluded shape");

    const auto* named = std::get_if<ast::NamedText*>(&doc->items[1]);
    REQUIRE(named != nullptr);
    REQUIRE(*named != nullptr);
    CHECK(name_of((*named)->name) == "worked examples");

    bool found = false;
    for (const ast::Phrase* phrase : (*named)->body->phrases) {
      const auto* q = as<ast::QuantSentence>(phrase);
      if (q == nullptr || q->isExists || q->boundName != nullptr) continue;
      found = true;
      REQUIRE(q->bounds != nullptr);
      REQUIRE(q->bounds->items.size() == 2);
      REQUIRE(q->bounds->items[0]->sort != nullptr);
      CHECK(as<ast::SeqMarkTerm>(q->bounds->items[1]->name) != nullptr);
    }
    CHECK(found);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("clif_grammar_test");
}
