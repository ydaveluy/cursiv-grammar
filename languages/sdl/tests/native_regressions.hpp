#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "sdl/ast.hpp"

inline void sdl_native_regressions(const auto& language) {
  namespace ast = sdl::ast;

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "MODULE Flags; ITEM b BITFIELD MASK SIGNED LENGTH 4 MASK; "
        "ITEM s CHARACTER VARYING LENGTH 3 VARYING; "
        "ENTRY e VARIABLE VARIABLE PARAMETER(ANY IN OUT IN); END_MODULE "
        "Flags;");
    const ast::PrimitiveType* bits = nullptr;
    const ast::PrimitiveType* chars = nullptr;
    const ast::EntryOpts* entry = nullptr;
    const ast::Param* parameter = nullptr;
    for (const auto* node : parsed.nodes()) {
      if (const auto* n = cursiv::ast_cast<ast::PrimitiveType>(node)) {
        if (n->keyword == "BITFIELD") bits = n;
        if (n->keyword == "CHARACTER") chars = n;
      }
      if (const auto* n = cursiv::ast_cast<ast::EntryOpts>(node)) entry = n;
      if (const auto* n = cursiv::ast_cast<ast::Param>(node)) parameter = n;
    }
    CHECK(bits && bits->mask_() && bits->signed_() &&
          bits->modifiers.size() == 3 &&
          bits->modifiers[2] == ast::Modifier::mask_ && chars &&
          chars->varying_() && chars->modifiers.size() == 2 && entry &&
          entry->variable_() && entry->modifiers.size() == 2 && parameter &&
          parameter->in_() && parameter->out_() &&
          parameter->modifiers.size() == 3);
  }
  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser,
      "MODULE sample IDENT \"a\"\"b\ncd\";\n"
      "CONSTANT low EQUALS %Ag; CONSTANT digit EQUALS %A0; CONSTANT bang "
      "EQUALS %A!;\n"
      "CONSTANT hexall EQUALS %XFFFFFFFF; CONSTANT octall EQUALS "
      "%O37777777777;\n"
      "CONSTANT binall EQUALS %B11111111111111111111111111111111;\n"
      "ITEM bytes BYTE UNSIGNED; ITEM floating G_FLOATING COMPLEX;\n"
      "ITEM ptr POINTER_QUAD(WORD); ITEM \"length\" CHARACTER LENGTH 3;\n"
      "LITERAL;\n#define X \"hello\"\n{ raw comment\n/* also "
      "raw\nEND_LITERAL;\nEND_MODULE sample;");

  const auto* program = result.template valueAs<ast::Program>();
  const auto* module = program && program->items.size() == 1
                           ? cursiv::ast_cast<ast::Module>(program->items[0])
                           : nullptr;
  CHECK(module && module->ident == "a\"bcd" && module->body.size() == 11);
  if (module && module->body.size() == 11) {
    const int expected[] = {103, 48, 33, -1, -1, -1};
    for (std::size_t i = 0; i < 6; ++i) {
      const auto* statement =
          cursiv::ast_cast<ast::ConstantStmt>(module->body[i]);
      const auto* value =
          statement && statement->phrases.size() == 1
              ? cursiv::ast_cast<ast::NumberLit>(statement->phrases[0]->value)
              : nullptr;
      CHECK(value && value->value == expected[i]);
    }
    const auto primitive = [&](std::size_t i) {
      const auto* declaration =
          cursiv::ast_cast<ast::ItemDecl>(module->body[i]);
      return declaration
                 ? cursiv::ast_cast<ast::PrimitiveType>(declaration->type)
                 : nullptr;
    };
    const auto* byte = primitive(6);
    const auto* real = primitive(7);
    const auto* ptr = primitive(8);
    CHECK(byte && byte->keyword == "BYTE" && byte->unsigned_() && real &&
          real->keyword == "G_FLOATING" && real->complex_ && ptr &&
          ptr->keyword == "POINTER_QUAD" && ptr->object && ptr->object->type);
    const auto* literal = cursiv::ast_cast<ast::LiteralStmt>(module->body[10]);
    CHECK(literal && literal->text ==
                         "\n#define X \"hello\"\n{ raw comment\n/* also raw\n");
  }
  {
    cursiv::test::expectCleanParse(
        *language.language.parser,
        "MODULE x;CONSTANT n EQUALS 2147483647;END_MODULE;");
  }
  for (const char* source :
       {"MODULE 1bad;END_MODULE;", "MODULE x;ITEM LENGTH BYTE;END_MODULE;",
        "MODULE x;CONSTANT n EQUALS 2147483648;END_MODULE;",
        "MODULE x;CONSTANT n EQUALS %X100000000;END_MODULE;"}) {
    const auto invalid =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
  int index = 0;
  for (const char* source :
       {"MODULE x;END_MODULE y;",
        "MODULE x;AGGREGATE a STRUCTURE;END b;END_MODULE;",
        "MODULE x;IFLANGUAGE C C;END_IFLANGUAGE;END_MODULE;",
        "MODULE x;IFLANGUAGE C;END_IFLANGUAGE PASCAL;END_MODULE;"}) {
    const auto document = language.shared->documentFactory->fromString(
        source, "file:///native-sdl/" + std::to_string(index++) + ".sdl",
        cursiv::kNoCancel);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *document, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
}
