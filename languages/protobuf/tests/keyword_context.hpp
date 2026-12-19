#pragma once

#include <cstdio>
#include <string>
#include <string_view>
#include <variant>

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

inline bool run(const cursiv::Parser& parser) {
  namespace ast = protobuf::ast;
  const auto fail = [](const char* name, const char* reason) {
    std::fprintf(stderr, "protobuf contextual %s: %s\n", name, reason);
    return false;
  };
  for (const auto& test : cases) {
    const auto result = parser.parse(test.source, cursiv::kNoCancel);
    const bool clean = result.accepted && !result.cst().recovered() &&
                       result.diagnostics.empty();
    if (clean != test.clean) {
      std::fprintf(stderr,
                   "protobuf contextual %s: accepted=%d recovered=%d "
                   "diagnostics=%zu source=%.*s\n",
                   test.name, result.accepted, result.cst().recovered(),
                   result.diagnostics.size(),
                   static_cast<int>(test.source.size()), test.source.data());
      return fail(test.name, "native keyword dispatch differs");
    }
    if (!clean) continue;
    const auto* document = cursiv::ast_cast<ast::Document>(result.value);
    if (!document || document->messages.size() != 2 ||
        document->messages[1]->name != "M")
      return fail(test.name, "keyword-named type or containing message lost");
    const auto* message = document->messages[1];
    const auto name = std::string_view(test.name);
    if (name == "oneof-option-dispatch") {
      if (message->oneofs.size() != 1) return fail(test.name, "oneof missing");
      const auto* oneof = message->oneofs[0];
      if (oneof->parent != message || !oneof->fields.empty() ||
          !oneof->groups.empty() || oneof->options.size() != 1)
        return fail(test.name, "option was captured as a field");
      const auto* option = oneof->options[0];
      const auto* value = std::get_if<ast::NumberLiteral*>(&option->value);
      if (option->parent != oneof || !option->name ||
          option->name->name != "f" || option->name->parent != option ||
          !value || !*value || (*value)->text != "1" ||
          (*value)->parent != option)
        return fail(test.name, "oneof option value or parent lost");
    } else if (name == "oneof-message-type") {
      if (message->oneofs.size() != 1) return fail(test.name, "oneof missing");
      const auto* oneof = message->oneofs[0];
      if (oneof->parent != message || oneof->fields.size() != 1 ||
          !oneof->options.empty())
        return fail(test.name, "message remains a field type inside oneof");
      const auto* field = oneof->fields[0];
      if (field->type != "message" || field->name != "f" ||
          field->number != "1" || field->parent != oneof)
        return fail(test.name, "oneof contextual type or field parent lost");
    } else {
      const auto word = name.substr(0, name.find('-'));
      const std::string expectedType =
          (name.ends_with("-qualified") ? "." : "") + std::string(word);
      if (document->messages[0]->name != word || message->fields.size() != 1)
        return fail(test.name, "qualified or labelled keyword type lost");
      const auto* field = message->fields[0];
      const bool labelCorrect = name.ends_with("-labelled")
                                    ? field->label == ast::FieldLabel::optional_
                                    : !field->label;
      if (field->type != std::string_view(expectedType) || field->name != "f" ||
          field->number != "1" || !labelCorrect || field->parent != message)
        return fail(test.name,
                    "type, label, field number or ownership changed");
    }
  }
  return true;
}

}  // namespace protobuf_keyword_context
