

#include "container_cases.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "plantuml/CoreServices.hpp"
#include "plantuml/ast.hpp"
// The smoke test of the language: every document under example/ parses
// clean -- no recovery, no diagnostics, and the root is a Document.

#include <string>
#include <string_view>

#include "cursiv/syntax-tree/AstNode.hpp"

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<plantuml::PlantUMLCoreServices,
                             plantuml::PlantUMLSharedCoreServices,
                             plantuml::install_core_module>();
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "@startuml\ninterface Foo\n@enduml");
  }
}

namespace {

void the_examples_parse() {
  static constexpr const char* kFiles[] = {
      "x1.plantuml", "x2.plantuml",         "x3.plantuml",
      "x4.plantuml", "x5.plantuml",         "x6.plantuml",
      "x7.plantuml", "constructs.plantuml", "library_lending.plantuml",
  };

  const auto language =
      cursiv::createLanguage<plantuml::PlantUMLCoreServices,
                             plantuml::PlantUMLSharedCoreServices,
                             plantuml::install_core_module>();

  plantuml_containers::run(language.language);

  for (const char* name : kFiles) {
    const bool authored = std::string_view(name) == "constructs.plantuml";
    const std::string path = (authored ? std::string(CURSIV_TEST_DIR)
                                       : std::string(CURSIV_EXAMPLE_DIR)) +
                             "/" + name;

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<plantuml::ast::Document>();
    REQUIRE(root != nullptr);

    const auto& doc = *root;
    CHECK(!doc.elements.empty());
  }

  for (const auto text :
       {"A B", "A < B", "A > B", "A o B", "A ^ B", "// comment",
        "/* comment */", "note on link <<s>> : text",
        "note \"text\" as N class C"}) {
    const std::string source =
        std::string("@startuml\nclass A\nclass B\n") + text + "\n@enduml";
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  for (const auto text :
       {"circle C", "diamond D", "<> D", "() C", "note on link: text",
        "note right on link #red: colored"}) {
    const std::string source =
        std::string("@startuml\nclass A\nclass B\nA --> B\n") + text +
        "\n@enduml";
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* p = r.valueAs<plantuml::ast::Document>();

    REQUIRE(p);
    REQUIRE(p->elements.size() == 4);
    if (std::string_view(text) == "note right on link #red: colored") {
      const auto* n = cursiv::ast_cast<plantuml::ast::NoteDecl>(p->elements[3]);
      REQUIRE(n);
      REQUIRE(n->onLink);
      CHECK(n->position == "right");
      CHECK(n->color == "#red");
      CHECK(n->text == " colored");
    }
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "@startuml\n/' native comment '/\n"
        "annotation _A\nclass \"Display name\" as Alias extends Base, Other "
        "implements I,J {\n x\n y\n}\n"
        "class Ä.B\nenum \"Display enum\" as E\n"
        "Alias -[dashed,#red]-> _A\nAlias -left-> Ä.B\n"
        "(Alias,_A) .. Attached\nAttached . (Alias,_A)\n"
        "note left of Alias: text\nnote right of Alias\nbody\nend "
        "note\n@enduml");
    const auto* p = r.valueAs<plantuml::ast::Document>();

    REQUIRE(p);
    REQUIRE(p->elements.size() == 10);
    const auto* c = cursiv::ast_cast<plantuml::ast::ClassDecl>(p->elements[1]);
    const auto* e = cursiv::ast_cast<plantuml::ast::EnumDecl>(p->elements[3]);
    const auto* rel =
        cursiv::ast_cast<plantuml::ast::Association>(p->elements[4]);
    const auto* link =
        cursiv::ast_cast<plantuml::ast::AssociativeClass>(p->elements[7]);
    const auto* note =
        cursiv::ast_cast<plantuml::ast::NoteDecl>(p->elements[8]);
    const auto* block =
        cursiv::ast_cast<plantuml::ast::NoteDecl>(p->elements[9]);
    std::string body;
    if (c && c->body)
      for (const auto& item : c->body->items)
        if (const auto* text = std::get_if<std::string_view>(&item))
          body += *text;
    REQUIRE(c);
    CHECK(c->name == "Alias");
    CHECK(c->displayName == "Display name");
    REQUIRE(c->extends.size() == 2);
    REQUIRE(c->implements.size() == 2);
    CHECK(body == "\n x\n y\n");
    REQUIRE(e);
    CHECK(e->name == "E");
    CHECK(e->displayName == "Display enum");
    REQUIRE(rel);
    CHECK(rel->op == "-[dashed,#red]->");
    REQUIRE(link);
    CHECK(link->op == ".");
    REQUIRE(link->targetFirst);
    REQUIRE(note);
    CHECK(note->position == "left");
    CHECK(note->target == "Alias");
    CHECK(note->text == " text");
    REQUIRE(block);
    CHECK(block->text == "\nbody\nend note");
  }

  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "@startuml\nnote  \"Waived.\" as N1 <<info>> #yellow\n"
        "note as N2 <<block>>\nbody\nend note\n"
        "note  left of A <<side>> #red : text\nA .. N1\n@enduml");
    const auto* p = r.valueAs<plantuml::ast::Document>();

    REQUIRE(p);
    REQUIRE(p->elements.size() == 4);
    const auto* note =
        cursiv::ast_cast<plantuml::ast::NoteDecl>(p->elements[0]);
    REQUIRE(note);
    CHECK(note->text == "Waived.");
    CHECK(note->name == "N1");
    CHECK(note->stereotype == "info");
    CHECK(note->color == "#yellow");
    CHECK(note->position.empty() && note->target.empty());
    const auto* block =
        cursiv::ast_cast<plantuml::ast::NoteDecl>(p->elements[1]);
    REQUIRE(block);
    CHECK(block->name == "N2");
    CHECK(block->stereotype == "block");
    CHECK(block->text == "\nbody\nend note");
    const auto* side =
        cursiv::ast_cast<plantuml::ast::NoteDecl>(p->elements[2]);
    REQUIRE(side);
    CHECK(side->target == "A");
    CHECK(side->stereotype == "side");
    CHECK(side->color == "#red");
    CHECK(side->text == " text");
  }

  {
    // A dotted line is a relation unless an associative class follows it.
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "@startuml\nA . B\nA .. B\nA . A : x\nA . (B,C)\n(B,C) .. A\n@enduml");
    const auto* p = r.valueAs<plantuml::ast::Document>();

    REQUIRE(p);
    REQUIRE(p->elements.size() == 5);
    for (std::size_t i = 0; i < 5; ++i) {
      const auto* rel =
          cursiv::ast_cast<plantuml::ast::Association>(p->elements[i]);
      const auto* link =
          cursiv::ast_cast<plantuml::ast::AssociativeClass>(p->elements[i]);
      CHECK(!(i < 3 ? !rel || rel->op != (i == 1 ? ".." : ".")
                    : !link || link->targetFirst != (i == 3)));
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("plantuml_grammar_test");
}
