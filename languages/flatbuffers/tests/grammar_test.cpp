// The smoke test of the language: parse every file under example/, the way a
// workspace would build one, then read a few field values back out of one
// document to catch a converter that silently yields the wrong value.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "flatbuffers/CoreServices.hpp"
#include "flatbuffers/ast.hpp"

namespace {

const flatbuffers::ast::TypeDecl* find_type(
    const flatbuffers::ast::Schema& schema, std::string_view name) {
  for (const flatbuffers::ast::Decl* decl : schema.declarations) {
    if (decl->type != &cursiv::kAstTypeTag<flatbuffers::ast::TypeDecl>)
      continue;
    const auto& td = *static_cast<const flatbuffers::ast::TypeDecl*>(decl);
    if (td.name == name) return &td;
  }
  return nullptr;
}

const flatbuffers::ast::EnumDecl* find_enum(
    const flatbuffers::ast::Schema& schema, std::string_view name) {
  for (const flatbuffers::ast::Decl* decl : schema.declarations) {
    if (decl->type != &cursiv::kAstTypeTag<flatbuffers::ast::EnumDecl>)
      continue;
    const auto& ed = *static_cast<const flatbuffers::ast::EnumDecl*>(decl);
    if (ed.name == name) return &ed;
  }
  return nullptr;
}

const flatbuffers::ast::Field* find_field(const flatbuffers::ast::TypeDecl& td,
                                          std::string_view name) {
  for (const flatbuffers::ast::Field* field : td.fields)
    if (field->name == name) return field;
  return nullptr;
}

void schema_regressions(const cursiv::Parser& parser) {
  namespace ast = flatbuffers::ast;
  const std::string source = "\xef\xbb\xbf" + std::string(R"fbs(
attribute custom;
namespace N;
table Request {}
union Payload:ubyte { Request (custom:'union') }
enum Flags:uint (bit_flags) { A=0 (custom:'enum'), B=1 }
enum Empty:int {}
union EmptyUnion {}
table Defaults ('custom':'A\n\u0042\uD83D\uDE00\x43') {
  f:double=0x1.8p+2; g:double=-INFINITY; h:double=cos(0);
  flags:Flags="A B";
}
rpc_service Api(custom:'service') { Fetch(N.Request):N.Request; }
namespace;
root_type N.Request;
{ "n":1 }
)fbs");
  const auto result = cursiv::test::expectCleanParse(parser, source);

  const auto* schema = result.valueAs<ast::Schema>();
  REQUIRE(schema != nullptr);
  const auto* defaults = find_type(*schema, "Defaults");
  const auto* flags = find_enum(*schema, "Flags");
  const auto* empty = find_enum(*schema, "Empty");
  REQUIRE(defaults != nullptr);
  REQUIRE(defaults->fields.size() == 4);
  REQUIRE(defaults->metadata.size() == 1);
  CHECK(defaults->metadata[0]->value == "A\nB😀C");
  CHECK(defaults->fields[0]->defaultValue == "0x1.8p+2");
  CHECK(defaults->fields[1]->defaultValue == "-INFINITY");
  CHECK(defaults->fields[2]->defaultValue == "cos(0)");
  CHECK(defaults->fields[3]->defaultValue == "A B");
  REQUIRE(flags != nullptr);
  REQUIRE(flags->values.size() == 2);
  REQUIRE(flags->values[0]->metadata.size() == 1);
  CHECK(flags->values[0]->metadata[0]->value == "enum");
  REQUIRE(empty != nullptr);
  CHECK(empty->values.empty());
  bool payload = false, service = false, root = false, reset = false,
       json = false;
  for (const auto* node : result.nodes()) {
    if (const auto* u = cursiv::ast_cast<ast::UnionDecl>(node);
        u && u->name == "Payload")
      payload = u->baseType != nullptr && u->baseType->name == "ubyte" &&
                u->values.size() == 1 && u->values[0]->metadata.size() == 1 &&
                u->values[0]->metadata[0]->value == "union";
    if (const auto* rpc = cursiv::ast_cast<ast::RpcDecl>(node))
      service =
          rpc->metadata.size() == 1 && rpc->metadata[0]->value == "service" &&
          rpc->methods.size() == 1 && rpc->methods[0]->argType == "N.Request" &&
          rpc->methods[0]->returnType == "N.Request";
    if (const auto* r = cursiv::ast_cast<ast::Root>(node))
      root = r->name == "N.Request";
    if (const auto* ns = cursiv::ast_cast<ast::Namespace>(node);
        ns && ns->path.empty())
      reset = true;
    if (const auto* kv = cursiv::ast_cast<ast::KeyValue>(node))
      json = kv->name == "n" && std::get<std::string>(kv->value) == "1";
  }
  CHECK(payload && service && root && reset && json);
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<flatbuffers::FlatbuffersCoreServices,
                               flatbuffers::FlatbuffersSharedCoreServices,
                               flatbuffers::install_core_module>();
    cursiv::test::expectCleanParse(*audit_language.language.parser, "{}");
  }

  namespace fs = std::filesystem;
  std::vector<fs::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".fbs")
        files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<flatbuffers::FlatbuffersCoreServices,
                             flatbuffers::FlatbuffersSharedCoreServices,
                             flatbuffers::install_core_module>();
  for (const char* source :
       {R"(attribute "\uD83D";)", R"(attribute "\uDE00";)",
        R"(attribute "\uD83Dx";)", R"(attribute "\xFF";)", R"(attribute "\v";)",
        R"(attribute "\?";)", "attribute \"raw\tcontrol\";",
        "enum Missing { A }"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, R"(attribute "\uD83D\uDE00\xC3\xA9";)");
    const flatbuffers::ast::Attribute* value = nullptr;
    for (const auto* node : parsed.nodes())
      if (const auto* a = cursiv::ast_cast<flatbuffers::ast::Attribute>(node))
        value = a;

    REQUIRE(value);
    CHECK(value->name == "😀é");
  }

  schema_regressions(*language.language.parser);

  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<flatbuffers::ast::Schema>();
    CHECK(root != nullptr);
  }

  // Read real field values back out of monster.fbs: a converter that
  // silently yields the wrong value passes every structural check above.
  {
    const std::string text = cursiv::test::readFile(
        (fs::path(CURSIV_EXAMPLE_DIR) / "monster.fbs").string());
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& schema =
        *static_cast<const flatbuffers::ast::Schema*>(result.value);

    bool sawNamespace = false;
    for (const flatbuffers::ast::Decl* decl : schema.declarations) {
      if (decl->type != &cursiv::kAstTypeTag<flatbuffers::ast::Namespace>)
        continue;
      const auto& ns = *static_cast<const flatbuffers::ast::Namespace*>(decl);
      CHECK(ns.path == "MyGame.Sample");
      sawNamespace = true;
    }
    REQUIRE(sawNamespace);

    const flatbuffers::ast::EnumDecl* const color = find_enum(schema, "Color");
    REQUIRE(color != nullptr);
    REQUIRE(color->baseType != nullptr);
    CHECK(color->baseType->name == "byte");
    REQUIRE(color->values.size() == 3);
    CHECK(color->values[0]->name == "Red");
    CHECK(color->values[0]->value == "0");
    CHECK(color->values[1]->name == "Green");
    REQUIRE(!color->values[1]->value.has_value());
    CHECK(color->values[2]->name == "Blue");
    CHECK(color->values[2]->value == "2");

    const flatbuffers::ast::TypeDecl* const monster =
        find_type(schema, "Monster");
    REQUIRE(monster != nullptr);
    REQUIRE(!monster->isStruct);

    const flatbuffers::ast::Field* const friendly =
        find_field(*monster, "friendly");
    REQUIRE(friendly != nullptr);
    REQUIRE(friendly->type != nullptr);
    CHECK(friendly->type->name == "bool");
    CHECK(friendly->defaultValue == "false");
    REQUIRE(friendly->metadata.size() == 1);
    CHECK(friendly->metadata[0]->name == "deprecated");
    REQUIRE(!friendly->metadata[0]->value.has_value());

    const flatbuffers::ast::Field* const color_f =
        find_field(*monster, "color");
    REQUIRE(color_f != nullptr);
    REQUIRE(color_f->type != nullptr);
    CHECK(color_f->type->name == "Color");
    CHECK(color_f->defaultValue == "Blue");

    const flatbuffers::ast::Field* const inv =
        find_field(*monster, "inventory");
    REQUIRE(inv != nullptr);
    REQUIRE(inv->type != nullptr);
    REQUIRE(inv->type->element != nullptr);
    CHECK(inv->type->element->name == "ubyte");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("flatbuffers_grammar_test");
}
