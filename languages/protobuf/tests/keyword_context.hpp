#pragma once

#include <string>
#include <string_view>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "protobuf/ast.hpp"

namespace protobuf_keyword_context {

struct Case {
  const char* name;
  std::string_view source;
  bool clean;
};
// Fresh root libprotoc 36.1 receipt: protobuf-keyword-context-native-v2.json.
inline constexpr Case cases[] = {
    {"message-bare", R"pb(syntax = "proto3"
                          ; message message {} message M { message f=1; })pb",
     false},
    {"message-qualified",
     R"pb(syntax = "proto3"
          ; message message {} message M { .message f=1; })pb",
     true},
    {"message-labelled",
     R"pb(syntax = "proto3"
          ; message message {} message M { optional message f=1; })pb",
     true},
    {"enum-bare", R"pb(syntax = "proto3"
                       ; message enum {} message M { enum f=1; })pb",
     false},
    {"enum-qualified", R"pb(syntax = "proto3"
                            ; message enum {} message M { .enum f=1; })pb",
     true},
    {"enum-labelled",
     R"pb(syntax = "proto3"
          ; message enum {} message M { optional enum f=1; })pb",
     true},
    {"oneof-bare", R"pb(syntax = "proto3"
                        ; message oneof {} message M { oneof f=1; })pb",
     false},
    {"oneof-qualified", R"pb(syntax = "proto3"
                             ; message oneof {} message M { .oneof f=1; })pb",
     true},
    {"oneof-labelled",
     R"pb(syntax = "proto3"
          ; message oneof {} message M { optional oneof f=1; })pb",
     true},
    {"extend-bare", R"pb(syntax = "proto3"
                         ; message extend {} message M { extend f=1; })pb",
     false},
    {"extend-qualified",
     R"pb(syntax = "proto3"
          ; message extend {} message M { .extend f=1; })pb",
     true},
    {"extend-labelled",
     R"pb(syntax = "proto3"
          ; message extend {} message M { optional extend f=1; })pb",
     true},
    {"reserved-bare",
     R"pb(syntax = "proto3"
          ; message reserved {} message M { reserved f=1; })pb",
     false},
    {"reserved-qualified",
     R"pb(syntax = "proto3"
          ; message reserved {} message M { .reserved f=1; })pb",
     true},
    {"reserved-labelled",
     R"pb(syntax = "proto3"
          ; message reserved {} message M { optional reserved f=1; })pb",
     true},
    {"extensions-bare",
     R"pb(syntax = "proto3"
          ; message extensions {} message M { extensions f=1; })pb",
     false},
    {"extensions-qualified",
     R"pb(syntax = "proto3"
          ; message extensions {} message M { .extensions f=1; })pb",
     true},
    {"extensions-labelled",
     R"pb(syntax = "proto3"
          ; message extensions {} message M { optional extensions f=1; })pb",
     true},
    {"optional-bare",
     R"pb(syntax = "proto3"
          ; message optional {} message M { optional f=1; })pb",
     false},
    {"optional-qualified",
     R"pb(syntax = "proto3"
          ; message optional {} message M { .optional f=1; })pb",
     true},
    {"optional-labelled",
     R"pb(syntax = "proto3"
          ; message optional {} message M { optional optional f=1; })pb",
     true},
    {"required-bare",
     R"pb(syntax = "proto3"
          ; message required {} message M { required f=1; })pb",
     false},
    {"required-qualified",
     R"pb(syntax = "proto3"
          ; message required {} message M { .required f=1; })pb",
     true},
    {"required-labelled",
     R"pb(syntax = "proto3"
          ; message required {} message M { optional required f=1; })pb",
     true},
    {"repeated-bare",
     R"pb(syntax = "proto3"
          ; message repeated {} message M { repeated f=1; })pb",
     false},
    {"repeated-qualified",
     R"pb(syntax = "proto3"
          ; message repeated {} message M { .repeated f=1; })pb",
     true},
    {"repeated-labelled",
     R"pb(syntax = "proto3"
          ; message repeated {} message M { optional repeated f=1; })pb",
     true},
    {"service-bare", R"pb(syntax = "proto3"
                          ; message service {} message M { service f=1; })pb",
     true},
    {"service-qualified",
     R"pb(syntax = "proto3"
          ; message service {} message M { .service f=1; })pb",
     true},
    {"service-labelled",
     R"pb(syntax = "proto3"
          ; message service {} message M { optional service f=1; })pb",
     true},
    {"oneof-option-dispatch",
     R"pb(syntax = "proto3"
          ; message option {} message M { oneof choice { option f=1; } })pb",
     true},
    {"oneof-message-type",
     R"pb(syntax = "proto3"
          ; message message {} message M { oneof choice { message f=1; } })pb",
     true},
};

inline void run(const cursiv::Parser& parser) {
  namespace ast = protobuf::ast;

  for (const auto& test : cases) {
    const auto result = parser.parse(test.source, cursiv::kNoCancel);
    const bool clean = result.accepted && !result.cst().recovered() &&
                       result.diagnostics.empty();
    CHECK(clean == test.clean);
    if (!clean) continue;
    const auto* document = cursiv::ast_cast<ast::Document>(result.value);
    REQUIRE(document);
    REQUIRE(document->messages.size() == 2);
    CHECK(document->messages[1]->name == "M");
    const auto* message = document->messages[1];
    const auto name = std::string_view(test.name);
    if (name == "oneof-option-dispatch") {
      REQUIRE(message->oneofs.size() == 1);
      const auto* oneof = message->oneofs[0];
      CHECK(oneof->parent == message);
      CHECK(oneof->fields.empty());
      CHECK(oneof->groups.empty());
      REQUIRE(oneof->options.size() == 1);
      const auto* option = oneof->options[0];
      const auto* value = std::get_if<ast::NumberLiteral*>(&option->value);
      CHECK(option->parent == oneof);
      REQUIRE(option->name);
      CHECK(option->name->name == "f");
      CHECK(option->name->parent == option);
      REQUIRE(value);
      REQUIRE(*value);
      CHECK((*value)->text == "1");
      CHECK((*value)->parent == option);
    } else if (name == "oneof-message-type") {
      REQUIRE(message->oneofs.size() == 1);
      const auto* oneof = message->oneofs[0];
      CHECK(oneof->parent == message);
      REQUIRE(oneof->fields.size() == 1);
      CHECK(oneof->options.empty());
      const auto* field = oneof->fields[0];
      CHECK(field->type.refText == "message");
      CHECK(field->name == "f");
      CHECK(field->number == "1");
      CHECK(field->parent == oneof);
    } else {
      const auto word = name.substr(0, name.find('-'));
      const std::string expectedType =
          (name.ends_with("-qualified") ? "." : "") + std::string(word);
      CHECK(document->messages[0]->name == word);
      REQUIRE(message->fields.size() == 1);
      const auto* field = message->fields[0];
      const bool labelCorrect = name.ends_with("-labelled")
                                    ? field->label == ast::FieldLabel::optional_
                                    : !field->label;
      CHECK(field->type.refText == std::string_view(expectedType));
      CHECK(field->name == "f");
      CHECK(field->number == "1");
      REQUIRE(labelCorrect);
      CHECK(field->parent == message);
    }
  }
}

}  // namespace protobuf_keyword_context
