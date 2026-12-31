// The grammar's smoke test: every document under tests/ and example/ parses
// clean, real field values read back correctly, and context-sensitive syntax
// violations are retained for validation.

#include <cstdint>
#include <iterator>
#include <string>
#include <string_view>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "graphql/CoreServices.hpp"
#include "graphql/ast.hpp"
#include "resume_regressions.hpp"

namespace {

namespace ast = graphql::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void literal_values(const cursiv::Parser& parser) {
  const std::string source = R"gql("schema description" schema { query: Query }
directive @custom on | FIELD | QUERY
{f(x:"A\n\u0042\u{1F600}\uD83D\uDE00", y:"""
    alpha
      beta
    \"""gamma
""")}
)gql";
  const auto result = cursiv::test::expectCleanParse(parser, source);

  const auto* doc = result.valueAs<ast::Document>();
  REQUIRE(doc != nullptr);
  REQUIRE(doc->definitions.size() == 3);
  const auto* schema = as<ast::SchemaDefinition>(doc->definitions[0]);
  const auto* directive = as<ast::DirectiveDefinition>(doc->definitions[1]);
  const auto* operation = as<ast::OperationDefinition>(doc->definitions[2]);
  REQUIRE(schema != nullptr);
  CHECK(schema->description == "schema description");
  REQUIRE(directive != nullptr);
  REQUIRE(directive->locations.size() == 2);
  REQUIRE(operation != nullptr);
  REQUIRE(operation->selectionSet != nullptr);
  REQUIRE(operation->selectionSet->selections.size() == 1);
  const auto* field = as<ast::Field>(operation->selectionSet->selections[0]);
  REQUIRE(field != nullptr);
  REQUIRE(field->arguments.size() == 2);
  const auto* x = std::get_if<std::string>(&field->arguments[0]->value);
  const auto* y = std::get_if<std::string>(&field->arguments[1]->value);
  REQUIRE(x != nullptr);
  CHECK(*x == "A\nB😀😀");
  REQUIRE(y != nullptr);
  CHECK(*y == "alpha\n  beta\n\"\"\"gamma");
  const std::string crlf = "{f(x:\"\"\"\r\n\tfoo\r\t  bar\r\n\"\"\")}";
  const auto normalized = cursiv::test::expectCleanParse(parser, crlf);

  bool found = false;
  for (const auto* node : normalized.nodes())
    if (const auto* arg = as<ast::Argument>(node)) {
      const auto* value = std::get_if<std::string>(&arg->value);
      found = value != nullptr && *value == "foo\n  bar";
    }
  CHECK(found);
}

void the_examples_parse() {
  {
    const auto language =
        cursiv::createLanguage<graphql::GraphqlCoreServices,
                               graphql::GraphqlSharedCoreServices,
                               graphql::install_core_module>();
    const auto& parser = *language.language.parser;
    for (const std::string_view text :
         {"{ f(arg: \"\xff\") }", "{ f(arg: \"\"\"\xff\"\"\") }",
          "#\xff\n{ f }"}) {
      const auto result = parser.parse(text, cursiv::kNoCancel);
      CHECK(!result.accepted || result.cst().recovered() ||
            !result.diagnostics.empty());
    }
    cursiv::test::expectCleanParse(
        parser, "# café\n{ f(arg: \"é\", block: \"\"\"é\"\"\") }");
  }
  {
    const auto audit_language =
        cursiv::createLanguage<graphql::GraphqlCoreServices,
                               graphql::GraphqlSharedCoreServices,
                               graphql::install_core_module>();
    cursiv::test::expectCleanParse(*audit_language.language.parser,
                                   "{f(x:\"\"\"a\\\"\"\"b\"\"\")}");
  }

  {
    const auto audit_language =
        cursiv::createLanguage<graphql::GraphqlCoreServices,
                               graphql::GraphqlSharedCoreServices,
                               graphql::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser, "query Q($x: Int @custom){f(x:$x)}");

    bool retained = false;
    for (const auto* node : audit_result.nodes()) {
      if (const auto* variable =
              cursiv::ast_cast<graphql::ast::VariableDefinition>(node))
        retained = variable->directives.size() == 1 &&
                   variable->directives[0]->name == "custom";
    }
    CHECK(retained);
  }

  const auto language =
      cursiv::createLanguage<graphql::GraphqlCoreServices,
                             graphql::GraphqlSharedCoreServices,
                             graphql::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;
  literal_values(parser);
  graphql_resume::run(language.language);

  {
    const auto parsed = cursiv::test::expectCleanParse(
        parser,
        "type T implements & A & B @d { a: Int } "
        "interface I implements A & B @d { a: Int } "
        "extend type T implements & A & B @d { a: Int } "
        "extend interface I implements A & B @d { a: Int }");
    const auto* doc = as<ast::Document>(parsed.value);
    REQUIRE(doc && doc->definitions.size() == 4);
    const auto fields = [](const auto* type) {
      return type && type->interfaces.size() == 2 &&
             type->interfaces[0] == "A" && type->interfaces[1] == "B" &&
             type->directives.size() == 1 && type->directives[0]->name == "d" &&
             type->fields.size() == 1 && type->fields[0]->name == "a";
    };
    CHECK(fields(as<ast::ObjectTypeDefinition>(doc->definitions[0])));
    CHECK(fields(as<ast::InterfaceTypeDefinition>(doc->definitions[1])));
    CHECK(fields(as<ast::ObjectTypeExtension>(doc->definitions[2])));
    CHECK(fields(as<ast::InterfaceTypeExtension>(doc->definitions[3])));
    const auto bad =
        parser.parse("type T implements A & { a: Int }", cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }

  const char* const docs[] = {
      CURSIV_TEST_DIR "/query.graphql",
      CURSIV_TEST_DIR "/schema.graphql",
      CURSIV_EXAMPLE_DIR "/playback.graphql",
      CURSIV_EXAMPLE_DIR "/spotify.graphql",
  };

  // The texts must outlive every read of the parsed trees below: every
  // string_view in a CST/AST points into them.
  std::string texts[std::size(docs)];
  for (std::size_t i = 0; i < std::size(docs); ++i)
    texts[i] = cursiv::test::readFile(docs[i]);

  cursiv::ParseResult results[std::size(docs)];
  for (std::size_t i = 0; i < std::size(docs); ++i) {
    REQUIRE(!texts[i].empty());
    results[i] = cursiv::test::expectCleanParse(parser, texts[i], docs[i]);
    REQUIRE(as<ast::Document>(results[i].value) != nullptr);
  }

  // query.graphql: the executable language -- operations, fragments,
  // variables, directives, and every shape of `value`.
  {
    const auto& doc = *as<ast::Document>(results[0].value);
    REQUIRE(doc.definitions.size() == 4);

    const auto* get_user = as<ast::OperationDefinition>(doc.definitions[0]);
    REQUIRE(get_user != nullptr);
    CHECK(get_user->operation == ast::OperationKind::Query);
    CHECK(get_user->name == "GetUser");
    REQUIRE(get_user->variableDefinitions.size() == 3);

    const auto* tags_def = get_user->variableDefinitions[2];
    REQUIRE(tags_def != nullptr);
    CHECK(tags_def->name == "tags");
    const auto* tags_type = as<ast::ListTypeRef>(tags_def->type);
    REQUIRE(tags_type != nullptr);
    REQUIRE(!tags_type->nonNull);
    const auto* tags_item = as<ast::NamedTypeRef>(tags_type->itemType);
    REQUIRE(tags_item != nullptr);
    CHECK(tags_item->name == "String");
    REQUIRE(tags_item->nonNull);
    REQUIRE(tags_def->defaultValue.has_value());
    const auto* tags_default =
        std::get_if<ast::ListValue*>(&*tags_def->defaultValue);
    REQUIRE(tags_default != nullptr);
    REQUIRE(*tags_default != nullptr);
    REQUIRE((*tags_default)->items.size() == 2);
    const auto* tag0 = std::get_if<std::string>(&(*tags_default)->items[0]);
    REQUIRE(tag0 != nullptr);
    CHECK(*tag0 == "a");

    REQUIRE(get_user->selectionSet != nullptr);
    REQUIRE(get_user->selectionSet->selections.size() == 1);
    const auto* user_field =
        as<ast::Field>(get_user->selectionSet->selections[0]);
    REQUIRE(user_field != nullptr);
    CHECK(user_field->name == "user");
    REQUIRE(user_field->arguments.size() == 7);

    const auto* limit_arg = user_field->arguments[2];
    const auto* limit_val = limit_arg != nullptr
                                ? std::get_if<ast::IntLit*>(&limit_arg->value)
                                : nullptr;
    REQUIRE(limit_arg != nullptr);
    CHECK(limit_arg->name == "limit");
    REQUIRE(limit_val != nullptr);
    REQUIRE(*limit_val != nullptr);
    CHECK((*limit_val)->value == "10");

    const auto* ratio_arg = user_field->arguments[3];
    const auto* ratio_val = ratio_arg != nullptr
                                ? std::get_if<ast::FloatLit*>(&ratio_arg->value)
                                : nullptr;
    REQUIRE(ratio_arg != nullptr);
    CHECK(ratio_arg->name == "ratio");
    REQUIRE(ratio_val != nullptr);
    REQUIRE(*ratio_val != nullptr);
    CHECK((*ratio_val)->value == "1.5");

    const auto* kind_arg = user_field->arguments[5];
    const auto* kind_val = kind_arg != nullptr
                               ? std::get_if<ast::EnumLit*>(&kind_arg->value)
                               : nullptr;
    REQUIRE(kind_arg != nullptr);
    REQUIRE(kind_val != nullptr);
    REQUIRE(*kind_val != nullptr);
    CHECK((*kind_val)->name == "ADMIN");

    const auto* meta_arg = user_field->arguments[6];
    const auto* meta_val =
        meta_arg != nullptr ? std::get_if<ast::ObjectValue*>(&meta_arg->value)
                            : nullptr;
    REQUIRE(meta_arg != nullptr);
    REQUIRE(meta_val != nullptr);
    REQUIRE(*meta_val != nullptr);
    REQUIRE((*meta_val)->fields.size() == 2);
    const auto* meta_y = (*meta_val)->fields[1];
    const auto* meta_y_val =
        meta_y != nullptr ? std::get_if<std::string>(&meta_y->value) : nullptr;
    REQUIRE(meta_y != nullptr);
    CHECK(meta_y->name == "y");
    REQUIRE(meta_y_val != nullptr);
    CHECK(*meta_y_val == "z");

    REQUIRE(user_field->selectionSet != nullptr);
    REQUIRE(user_field->selectionSet->selections.size() == 4);
    const auto* spread =
        as<ast::FragmentSpread>(user_field->selectionSet->selections[2]);
    REQUIRE(spread != nullptr);
    CHECK(spread->name == "UserFields");
    const auto* inline_frag =
        as<ast::InlineFragment>(user_field->selectionSet->selections[3]);
    REQUIRE(inline_frag != nullptr);
    CHECK(inline_frag->typeCondition == "Admin");
    REQUIRE(inline_frag->directives.size() == 1);
    const auto* include_dir = inline_frag->directives[0];
    const auto* if_val =
        include_dir != nullptr && !include_dir->arguments.empty()
            ? std::get_if<ast::Variable*>(&include_dir->arguments[0]->value)
            : nullptr;
    REQUIRE(include_dir != nullptr);
    CHECK(include_dir->name == "include");
    REQUIRE(if_val != nullptr);
    REQUIRE(*if_val != nullptr);
    CHECK((*if_val)->name == "active");

    const auto* anon_mutation =
        as<ast::OperationDefinition>(doc.definitions[1]);
    REQUIRE(anon_mutation != nullptr);
    CHECK(anon_mutation->operation == ast::OperationKind::Mutation);
    CHECK(anon_mutation->name.empty());

    const auto* shorthand = as<ast::OperationDefinition>(doc.definitions[2]);
    REQUIRE(shorthand != nullptr);
    CHECK(shorthand->operation == ast::OperationKind::Query);
    REQUIRE(shorthand->selectionSet != nullptr);
    REQUIRE(shorthand->selectionSet->selections.size() == 1);

    const auto* frag = as<ast::FragmentDefinition>(doc.definitions[3]);
    REQUIRE(frag != nullptr);
    CHECK(frag->name == "UserFields");
    CHECK(frag->typeCondition == "User");
    REQUIRE(frag->selectionSet != nullptr);
    REQUIRE(frag->selectionSet->selections.size() == 3);
    // `on` and `type` are keywords elsewhere in the grammar, not here: a
    // field position has no competing keyword action, so the per-state
    // lexer reads them as plain names -- no grammar work was needed for it.
    const auto* on_field = as<ast::Field>(frag->selectionSet->selections[1]);
    const auto* type_field = as<ast::Field>(frag->selectionSet->selections[2]);
    REQUIRE(on_field != nullptr);
    CHECK(on_field->name == "on");
    REQUIRE(type_field != nullptr);
    CHECK(type_field->name == "type");
  }

  // schema.graphql: the type-system definition language -- schema, every
  // type kind, a directive definition, and every extension kind.
  {
    const auto& doc = *as<ast::Document>(results[1].value);
    REQUIRE(doc.definitions.size() == 17);

    const auto* schema_def = as<ast::SchemaDefinition>(doc.definitions[0]);
    REQUIRE(schema_def != nullptr);
    REQUIRE(schema_def->directives.size() == 1);
    REQUIRE(schema_def->operationTypes.size() == 2);
    CHECK(schema_def->operationTypes[1]->operation ==
          ast::OperationKind::Mutation);
    CHECK(schema_def->operationTypes[1]->type == "Mutation");

    const auto* query_type = as<ast::ObjectTypeDefinition>(doc.definitions[2]);
    REQUIRE(query_type != nullptr);
    CHECK(query_type->name == "Query");
    CHECK(query_type->description == "Root query type");
    REQUIRE(query_type->interfaces.size() == 2);
    CHECK(query_type->interfaces[1] == "Named");
    REQUIRE(query_type->fields.size() == 4);
    CHECK(query_type->fields[2]->name == "type");
    CHECK(query_type->fields[3]->name == "on");
    const auto* user_arg_type = query_type->fields[1];
    REQUIRE(user_arg_type != nullptr);
    REQUIRE(user_arg_type->arguments.size() == 1);
    CHECK(user_arg_type->arguments[0]->name == "id");

    const auto* enum_def = as<ast::EnumTypeDefinition>(doc.definitions[8]);
    REQUIRE(enum_def != nullptr);
    CHECK(enum_def->name == "Role");
    REQUIRE(enum_def->values.size() == 3);

    const auto* input_def =
        as<ast::InputObjectTypeDefinition>(doc.definitions[9]);
    REQUIRE(input_def != nullptr);
    REQUIRE(input_def->fields.size() == 2);
    const auto* role_field = input_def->fields[1];
    const auto* role_default =
        role_field != nullptr && role_field->defaultValue.has_value()
            ? std::get_if<ast::EnumLit*>(&*role_field->defaultValue)
            : nullptr;
    REQUIRE(role_field != nullptr);
    CHECK(role_field->name == "role");
    REQUIRE(role_default != nullptr);
    REQUIRE(*role_default != nullptr);
    CHECK((*role_default)->name == "ADMIN");

    const auto* directive_def =
        as<ast::DirectiveDefinition>(doc.definitions[10]);
    REQUIRE(directive_def != nullptr);
    CHECK(directive_def->name == "auth");
    REQUIRE(directive_def->repeatable);
    REQUIRE(directive_def->locations.size() == 2);
    CHECK(directive_def->locations[0] ==
          ast::DirectiveLocationKind::FieldDefinition);
    CHECK(directive_def->locations[1] == ast::DirectiveLocationKind::Object);

    const auto* union_ext = as<ast::UnionTypeExtension>(doc.definitions[14]);
    REQUIRE(union_ext != nullptr);
    CHECK(union_ext->name == "SearchResult");
    REQUIRE(union_ext->members.size() == 1);
    CHECK(union_ext->members[0] == "Query");

    const auto* enum_ext = as<ast::EnumTypeExtension>(doc.definitions[15]);
    REQUIRE(enum_ext != nullptr);
    CHECK(enum_ext->name == "Role");
    REQUIRE(enum_ext->values.size() == 1);
    CHECK(enum_ext->values[0]->name == "BANNED");

    const auto* input_ext =
        as<ast::InputObjectTypeExtension>(doc.definitions[16]);
    REQUIRE(input_ext != nullptr);
    CHECK(input_ext->name == "UserInput");
    REQUIRE(input_ext->fields.size() == 1);
    CHECK(input_ext->fields[0]->name == "extra");
  }

  // A `{` after the name of a type or an extension opens its body, one after
  // the body or after another definition opens a query.
  {
    const auto result = cursiv::test::expectCleanParse(parser, R"gql("""
  one
    two
"""
type A {a: B} {b}
enum C {c} {d}
input D query E {e}
extend type F @g {f: B}
extend schema @h
extend schema {query: A}
scalar G {g}
)gql");
    const auto& doc = *as<ast::Document>(result.value);
    REQUIRE(doc.definitions.size() == 11);
    const auto* type = as<ast::ObjectTypeDefinition>(doc.definitions[0]);
    REQUIRE(type && type->fields.size() == 1);
    CHECK(type->fields[0]->name == "a");
    CHECK(type->description == "one\n  two");
    const auto* values = as<ast::EnumTypeDefinition>(doc.definitions[2]);
    CHECK(values && values->values.size() == 1);
    const auto* input = as<ast::InputObjectTypeDefinition>(doc.definitions[4]);
    CHECK(input && input->fields.empty());
    const auto* extension = as<ast::ObjectTypeExtension>(doc.definitions[6]);
    CHECK(extension && extension->directives.size() == 1 &&
          extension->fields.size() == 1);
    CHECK(as<ast::ScalarTypeDefinition>(doc.definitions[9]));
    for (const int query : {1, 3, 5, 10})
      CHECK(as<ast::OperationDefinition>(doc.definitions[query]));
  }
  for (const std::string_view text :
       {"type A {a}", "interface A {a}", "input A {a}", "enum A {a: B}",
        "extend type A {a}", "extend schema {a}", "type A {}"}) {
    const auto result = parser.parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered());
  }

  // A fragment may be named `on`: refusing it is the validator's job.
  {
    const std::string text = "fragment on on Foo { id }";
    cursiv::test::expectCleanParse(parser, text, text);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("graphql_grammar_test");
}
