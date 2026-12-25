#pragma once

#include <cmath>
#include <string>
#include <string_view>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "json/CoreServices.hpp"
#include "json/JsonString.hpp"
#include "json/ast.hpp"

namespace json_key_regressions {
inline void run() {
  const auto services = cursiv::createLanguage<json::JsonCoreServices,
                                               json::JsonSharedCoreServices,
                                               json::install_core_module>();
  struct Key {
    std::string_view escaped, equivalent, decoded;
  };
  for (const Key key :
       {Key{R"(\b)", R"(\u0008)", "\b"}, Key{R"(\f)", R"(\u000c)", "\f"},
        Key{R"(\n)", R"(\u000a)", "\n"}, Key{R"(\r)", R"(\u000d)", "\r"},
        Key{R"(\t)", R"(\u0009)", "\t"}, Key{R"(\")", R"(\u0022)", "\""},
        Key{R"(\\)", R"(\u005c)", "\\"}, Key{R"(\/)", "/", "/"},
        Key{R"(\u0061)", "a", "a"}, Key{R"(\u00e9)", "é", "é"},
        Key{R"(\uD83D\uDE00)", "😀", "😀"},
        Key{R"(\u0000)", R"(\u0000)", std::string_view("\0", 1)}}) {
    CHECK(json::decode_string(key.escaped) == key.decoded);
    CHECK(json::decode_string(key.equivalent) == key.decoded);
    const std::string source = "{\"" + std::string(key.escaped) + "\":1,\"" +
                               std::string(key.equivalent) + "\":2}";
    const auto result =
        cursiv::test::expectCleanParse(*services.language.parser, source);
    const auto* doc = result.valueAs<json::ast::Doc>();
    const auto* value =
        doc ? std::get_if<json::ast::Value*>(&doc->value) : nullptr;
    const auto* object =
        value ? cursiv::ast_cast<json::ast::Object>(*value) : nullptr;

    REQUIRE(object);
    REQUIRE(object->members.size() == 2);
    CHECK(object->members[0]->name == key.decoded);
    CHECK(object->members[1]->name == key.decoded);
    const auto validation =
        cursiv::test::validationHelper(services.language, source);
    CHECK(validation.diagnostics.size() == 2);
  }
  // Distinct control characters must not collide with printable characters.
  for (const auto source : {R"({"\n":1," ":2})", R"({"\r":1,"r":2})",
                            R"({"\t":1,"t":2})", R"({"\n":1,"\r":2,"\t":3})",
                            R"({"a":1,"\\u0061":2})", R"({"\n":1,"\\n":2})"}) {
    const auto validation =
        cursiv::test::validationHelper(services.language, source);
    CHECK(validation.diagnostics.empty());
  }
  for (const Key key :
       {Key{R"(\b\f\n\r\t\"\\\/\u00e9\uD83D\uDE00)", "", "\b\f\n\r\t\"\\/é😀"},
        Key{R"(\u0000x)", "", std::string_view("\0x", 2)}}) {
    const std::string source = "\"" + std::string(key.escaped) + "\"";
    const auto result = cursiv::test::expectCleanParse(
        *services.language.parser, source, source);
    const auto* doc = result.valueAs<json::ast::Doc>();
    const auto* value = doc ? std::get_if<std::string>(&doc->value) : nullptr;

    REQUIRE(value);
    CHECK(*value == key.decoded);
  }
  // RFC 8259 §8.1: raw string characters must be well-formed UTF-8.
  for (const auto& raw :
       {std::string("\x80", 1), std::string("\xc3", 1),
        std::string("\xc0\xaf", 2), std::string("\xed\xa0\x80", 3),
        std::string("\xf4\x90\x80\x80", 4)}) {
    const std::string source = "\"" + raw + "\"";
    const auto result =
        services.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto& raw : {std::string("\x7f", 1), std::string("\xc2\x80", 2),
                          std::string("\xf4\x8f\xbf\xbf", 4)}) {
    const std::string source = "\"" + raw + "\"";
    const auto result = cursiv::test::expectCleanParse(
        *services.language.parser, source, source);
    const auto* doc = result.valueAs<json::ast::Doc>();
    const auto* value = doc ? std::get_if<std::string>(&doc->value) : nullptr;

    REQUIRE(value);
    CHECK(*value == raw);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *services.language.parser,
        R"({"all":[null,false,true,-0.0,{"u":"😀"}]})");
    const auto* document = result.valueAs<json::ast::Doc>();
    const auto* value =
        document ? std::get_if<json::ast::Value*>(&document->value) : nullptr;
    const auto* object =
        value ? cursiv::ast_cast<json::ast::Object>(*value) : nullptr;
    const auto* items =
        object && object->members.size() == 1
            ? std::get_if<json::ast::Value*>(&object->members[0]->value)
            : nullptr;
    const auto* array =
        items ? cursiv::ast_cast<json::ast::Array>(*items) : nullptr;

    REQUIRE(array);
    REQUIRE(array->items.size() == 5);
    REQUIRE(std::holds_alternative<std::monostate>(array->items[0]));
    REQUIRE(std::holds_alternative<bool>(array->items[1]));
    REQUIRE(!std::get<bool>(array->items[1]));
    REQUIRE(std::holds_alternative<bool>(array->items[2]));
    REQUIRE(std::get<bool>(array->items[2]));
    REQUIRE(std::holds_alternative<double>(array->items[3]));
    CHECK(std::get<double>(array->items[3]) == 0);
    REQUIRE(std::signbit(std::get<double>(array->items[3])));
    CHECK(object->parent == document);
    CHECK(object->members[0]->parent == object);
    CHECK(array->parent == object->members[0]);
    const auto* nested = std::get_if<json::ast::Value*>(&array->items[4]);
    const auto* child =
        nested ? cursiv::ast_cast<json::ast::Object>(*nested) : nullptr;
    REQUIRE(child);
    CHECK(child->parent == array);
    REQUIRE(child->members.size() == 1);
    CHECK(child->members[0]->parent == child);
    CHECK(child->members[0]->name == "u");
    REQUIRE(std::holds_alternative<std::string>(child->members[0]->value));
    CHECK(std::get<std::string>(child->members[0]->value) == "😀");
  }
}
}  // namespace json_key_regressions
