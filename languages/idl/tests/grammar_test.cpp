// The grammar's smoke test: every document under example/ that is not
// expected to fail parses clean, and a few real field values read back
// correctly -- a converter that silently gave the wrong value would still
// pass a structural-only check.

#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "idl/CoreServices.hpp"
#include "idl/ast.hpp"
#include "lexical_annotation_cases.hpp"
#include "native_followup_cases.hpp"

namespace {

namespace ast = idl::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

template <class T>
const T* as(ast::Decl* decl) {
  return as<T>(static_cast<const cursiv::AstNode*>(decl));
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<idl::IdlCoreServices, idl::IdlSharedCoreServices,
                               idl::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "struct S { @key @range(min=1+2,max=9) long id; };");

    bool found = false;
    for (const auto* node : audit_result.nodes()) {
      if (const auto* m = cursiv::ast_cast<idl::ast::Member>(node))
        found = m->annotations.size() == 2 &&
                m->annotations[0]->name == "key" &&
                m->annotations[1]->name == "range" &&
                m->annotations[1]->hasArguments &&
                m->annotations[1]->arguments.size() == 2 &&
                m->annotations[1]->arguments[0]->name == "min" &&
                cursiv::ast_cast<idl::ast::BinaryExpr>(
                    m->annotations[1]->arguments[0]->value);
    }
    CHECK(found);
  }

  const auto language =
      cursiv::createLanguage<idl::IdlCoreServices, idl::IdlSharedCoreServices,
                             idl::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;

  idl_native_followup::run(parser);
  idl_lexical_annotations::run(language.language);

  // helloworld.idl: the corpus's minimal sample.
  {
    const std::string text = cursiv::test::readFile(CURSIV_HELLOWORLD_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* spec = as<ast::Specification>(result.value);
    REQUIRE(spec != nullptr);
    REQUIRE(spec->definitions.size() == 1);
    const auto* module = as<ast::ModuleDecl>(spec->definitions[0]);
    REQUIRE(module != nullptr);
    CHECK(module->name == "HelloApp");
    REQUIRE(module->definitions.size() == 1);
    const auto* iface = as<ast::InterfaceDecl>(module->definitions[0]);
    REQUIRE(iface != nullptr);
    CHECK(iface->name == "Hello");
    REQUIRE(iface->exports.size() == 2);
    const auto* sayHello = as<ast::OpDecl>(iface->exports[0]);
    REQUIRE(sayHello != nullptr);
    CHECK(sayHello->name == "sayHello");
    REQUIRE(!sayHello->oneway_);
    const auto* shutdown = as<ast::OpDecl>(iface->exports[1]);
    REQUIRE(shutdown != nullptr);
    CHECK(shutdown->name == "shutdown");
    CHECK(shutdown->oneway_);
  }

  // TestIDLv4.idl: the corpus's IDL4 extended-data-types sample.
  {
    const std::string text = cursiv::test::readFile(CURSIV_TESTIDLV4_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* spec = as<ast::Specification>(result.value);
    REQUIRE(spec != nullptr);
    REQUIRE(!spec->definitions.empty());
    const auto* structA = as<ast::StructDecl>(spec->definitions[0]);
    REQUIRE(structA != nullptr);
    CHECK(structA->name == "StructA");
    REQUIRE(structA->members.size() == 1);
    REQUIRE(structA->members[0]->declarators.size() == 1);
    CHECK(structA->members[0]->declarators[0]->name == "a");
    const auto* memberType =
        std::get_if<ast::TypeSpec*>(&structA->members[0]->type);
    const auto* baseType =
        memberType != nullptr ? as<ast::BaseTypeRef>(*memberType) : nullptr;
    REQUIRE(baseType != nullptr);
    CHECK(baseType->kind == ast::BaseType::long_);
  }

  for (const char* path : {CURSIV_EXAMPLE_DIR "/dds-xtypes_discovery.idl",
                           CURSIV_EXAMPLE_DIR "/dds-xtypes_typeobject.idl"}) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(parser, text, path);
  }

  // full.idl: this port's own document -- one of each remaining construct.
  {
    const std::string text = cursiv::test::readFile(CURSIV_FULL_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* spec = as<ast::Specification>(result.value);
    REQUIRE(spec != nullptr);
    REQUIRE(spec->imports.size() == 1);
    CHECK(spec->imports[0]->imported == "Legacy");

    const auto* anno = as<ast::AnnotationDecl>(spec->definitions[0]);
    REQUIRE(anno != nullptr);
    CHECK(anno->name == "MyAnno");
    REQUIRE(anno->members.size() == 4);
    const auto* prio = as<ast::AnnotationMember>(anno->members[0]);
    REQUIRE(prio != nullptr);
    CHECK(prio->name == "priority");
    REQUIRE(prio->defaultValue != nullptr);

    const auto* extAnno = as<ast::AnnotationForwardDecl>(spec->definitions[1]);
    REQUIRE(extAnno != nullptr);
    CHECK(extAnno->name == "ExternalAnno");

    const auto* module = as<ast::ModuleDecl>(spec->definitions[2]);
    REQUIRE(module != nullptr);
    CHECK(module->name == "Acme");
    const auto& defs = module->definitions;

    // A const built from a full binary/unary expression tree.
    const ast::ConstDecl* computed = nullptr;
    for (ast::Decl* d : defs) {
      const auto* c = as<ast::ConstDecl>(d);
      if (c != nullptr && c->name == "COMPUTED") computed = c;
    }
    REQUIRE(computed != nullptr);
    REQUIRE(as<ast::BinaryExpr>(computed->value) != nullptr);

    // A struct with inheritance and an annotated member.
    const ast::StructDecl* derived = nullptr;
    for (ast::Decl* d : defs) {
      const auto* s = as<ast::StructDecl>(d);
      if (s != nullptr && s->name == "Derived") derived = s;
    }
    REQUIRE(derived != nullptr);
    CHECK(derived->base == "Base");
    REQUIRE(derived->members.size() == 2);

    // A union with three cases, including a default.
    const ast::UnionDecl* choice = nullptr;
    for (ast::Decl* d : defs) {
      const auto* u = as<ast::UnionDecl>(d);
      if (u != nullptr && u->name == "Choice") choice = u;
    }
    REQUIRE(choice != nullptr);
    REQUIRE(choice->cases.size() == 3);
    REQUIRE(choice->cases[2]->labels[0]->default_);

    // A bitset with inheritance, a typed field, and an anonymous field.
    const ast::BitsetDecl* moreBits = nullptr;
    for (ast::Decl* d : defs) {
      const auto* b = as<ast::BitsetDecl>(d);
      if (b != nullptr && b->name == "MoreBits") moreBits = b;
    }
    REQUIRE(moreBits != nullptr);
    CHECK(moreBits->base == "BaseBits");
    REQUIRE(moreBits->fields.size() == 3);
    CHECK(moreBits->fields[1]->names.empty());

    // An interface with a readonly attribute, a plain attribute list, and
    // an operation with in/out/inout parameters.
    const ast::InterfaceDecl* listener = nullptr;
    for (ast::Decl* d : defs) {
      const auto* i = as<ast::InterfaceDecl>(d);
      if (i != nullptr && i->name == "Listener") listener = i;
    }
    REQUIRE(listener != nullptr);
    REQUIRE(listener->exports.size() == 6);
    const auto* nameAttr = as<ast::AttrDecl>(listener->exports[0]);
    REQUIRE(nameAttr != nullptr);
    REQUIRE(nameAttr->readonly_);
    REQUIRE(nameAttr->getRaises.size() == 1);
    const auto* countersAttr = as<ast::AttrDecl>(listener->exports[1]);
    REQUIRE(countersAttr != nullptr);
    REQUIRE(countersAttr->names.size() == 2);
    const auto* compute = as<ast::OpDecl>(listener->exports[5]);
    REQUIRE(compute != nullptr);
    REQUIRE(compute->params.size() == 3);
    CHECK(compute->params[0]->dir == ast::ParamDir::in_);
    CHECK(compute->params[1]->dir == ast::ParamDir::out_);
    CHECK(compute->params[2]->dir == ast::ParamDir::inout_);
    REQUIRE(compute->context.size() == 2);

    // A custom, truncatable valuetype with state members and a factory.
    const ast::ValueDecl* fullVal = nullptr;
    for (ast::Decl* d : defs) {
      const auto* v = as<ast::ValueDecl>(d);
      if (v != nullptr && v->name == "FullVal") fullVal = v;
    }
    REQUIRE(fullVal != nullptr);
    REQUIRE(fullVal->custom_);
    REQUIRE(fullVal->truncatable_);
    REQUIRE(fullVal->valueBases.size() == 1);
    REQUIRE(fullVal->supports_.size() == 1);
    REQUIRE(fullVal->elements.size() == 3);

    // A component and the home that manages it.
    const ast::ComponentDecl* myComponent = nullptr;
    for (ast::Decl* d : defs) {
      const auto* c = as<ast::ComponentDecl>(d);
      if (c != nullptr && c->name == "MyComponent") myComponent = c;
    }
    REQUIRE(myComponent != nullptr);
    REQUIRE(myComponent->exports.size() == 6);
    const ast::HomeDecl* home = nullptr;
    for (ast::Decl* d : defs) {
      const auto* h = as<ast::HomeDecl>(d);
      if (h != nullptr) home = h;
    }
    REQUIRE(home != nullptr);
    CHECK(home->manages_ == "MyComponent");
    CHECK(home->exports.size() == 2);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("idl_grammar_test");
}
