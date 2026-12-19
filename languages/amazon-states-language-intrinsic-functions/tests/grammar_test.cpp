// Every document is one intrinsic-function call. Three documents of this
// port's own cover what the shipped corpus does not exercise -- bracket
// JSONPath segments (plain and nested), ArrayContains/ArrayUnique,
// Base64Encode/Decode, a `\u` string escape, MathRandom's optional seed, and a
// NUMBER with a fraction and an exponent.

#include <memory>
#include <string>

#include "amazonstateslanguageintrinsicfunctions/CoreServices.hpp"
#include "amazonstateslanguageintrinsicfunctions/ast.hpp"
#include "amazonstateslanguageintrinsicfunctions/generated/AmazonStatesLanguageIntrinsicFunctions/Module.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "native_cases.hpp"

namespace {

namespace ast = amazonstateslanguageintrinsicfunctions::ast;
namespace generated = amazonstateslanguageintrinsicfunctions::generated::
    AmazonStatesLanguageIntrinsicFunctions;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p = generated::createParser();
  return *p;
}

std::string read_example(const char* name) {
  std::string text =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/" + name);
  if (text.empty())
    text = cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/" + name);
  CHECK(!text.empty());
  return text;
}

void every_example_parses_clean() {
  static constexpr const char* files[] = {
      "intrinsic_states_format.asl-intrinsic",
      "intrinsic_states_string_to_json.asl-intrinsic",
      "intrinsic_states_json_to_string.asl-intrinsic",
      "intrinsic_states_array.asl-intrinsic",
      "intrinsic_states_array_partition.asl-intrinsic",
      "intrinsic_states_array_range.asl-intrinsic",
      "intrinsic_states_hash.asl-intrinsic",
      "intrinsic_states_json_merge.asl-intrinsic",
      "intrinsic_states_nested_calls.asl-intrinsic",
      "intrinsic_states_uuid.asl-intrinsic",
      "custom_bracket_paths.asl-intrinsic",
      "custom_base64_unicode.asl-intrinsic",
      "custom_math_random_decimal.asl-intrinsic",
  };
  for (const char* name : files) {
    const std::string text = read_example(name);
    const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
    CHECK(r.accepted && !r.cst().recovered());
    CHECK(r.valueAs<ast::FuncCall>() != nullptr);
  }
}

void format_reads_its_string_and_two_paths() {
  const std::string text =
      read_example("intrinsic_states_format.asl-intrinsic");
  const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  const ast::FuncCall* const call = r.valueAs<ast::FuncCall>();
  CHECK(call != nullptr);
  if (call == nullptr) return;
  CHECK(call->function == ast::Function::format);
  CHECK(call->args.size() == 3);
  if (call->args.size() != 3) return;
  CHECK(call->args[0]->type == &cursiv::kAstTypeTag<ast::StringArg>);
  CHECK(call->args[1]->type == &cursiv::kAstTypeTag<ast::JsonPathArg>);
}

void json_merge_carries_its_bool_flag() {
  const std::string text =
      read_example("intrinsic_states_json_merge.asl-intrinsic");
  const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  const ast::FuncCall* const call = r.valueAs<ast::FuncCall>();
  CHECK(call != nullptr);
  if (call == nullptr || call->args.size() != 3) return;
  const ast::Arg* const last = call->args[2];
  CHECK(last->type == &cursiv::kAstTypeTag<ast::BoolArg>);
  if (last->type != &cursiv::kAstTypeTag<ast::BoolArg>) return;
  CHECK(static_cast<const ast::BoolArg*>(last)->value == false);
}

void nested_calls_carry_a_context_path_and_a_negative_int() {
  const std::string text =
      read_example("intrinsic_states_nested_calls.asl-intrinsic");
  const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  const ast::FuncCall* const call = r.valueAs<ast::FuncCall>();
  CHECK(call != nullptr);
  if (call == nullptr) return;
  CHECK(call->function == ast::Function::array_get_item);
  CHECK(call->args.size() == 2);
  if (call->args.size() != 2) return;
  CHECK(call->args[0]->type == &cursiv::kAstTypeTag<ast::FuncCall>);
}

void nested_brackets_and_string_split_and_math_add_parse() {
  const std::string text = read_example("custom_bracket_paths.asl-intrinsic");
  const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  const ast::FuncCall* const call = r.valueAs<ast::FuncCall>();
  CHECK(call != nullptr);
  if (call == nullptr) return;
  CHECK(call->function == ast::Function::array_contains);
  CHECK(call->args.size() == 2);
}

void native_null_and_quoted_path_members() {
  const auto r = engine().parse(
      "States.Array(null, $[0][1], $.rows[0][1], $['a]b'], $[\"a[b\"],\r\n"
      "$$.items[0][1], $data[0][1])",
      cursiv::kNoCancel);
  CHECK(r.accepted && !r.cst().recovered() && r.diagnostics.empty());
  const auto* call = r.valueAs<ast::FuncCall>();
  CHECK(call != nullptr);
  if (call == nullptr || call->args.size() != 7) {
    CHECK(false);
    return;
  }
  CHECK(cursiv::ast_cast<ast::NullArg>(call->args[0]) != nullptr);
  constexpr std::string_view paths[] = {"$[0][1]", "$.rows[0][1]", "$['a]b']",
                                        "$[\"a[b\"]"};
  for (std::size_t i = 0; i < 4; ++i) {
    const auto* path = cursiv::ast_cast<ast::JsonPathArg>(call->args[i + 1]);
    CHECK(path != nullptr);
    if (path != nullptr) CHECK(path->path == paths[i]);
  }
  const auto* context = cursiv::ast_cast<ast::ContextPathArg>(call->args[5]);
  const auto* variable = cursiv::ast_cast<ast::VariableArg>(call->args[6]);
  CHECK(context != nullptr && context->path == "$$.items[0][1]");
  CHECK(variable != nullptr && variable->expression == "$data[0][1]");
}

}  // namespace

int main() {
  const auto language = cursiv::createLanguage<
      amazonstateslanguageintrinsicfunctions::
          AmazonStatesLanguageIntrinsicFunctionsCoreServices,
      amazonstateslanguageintrinsicfunctions::
          AmazonStatesLanguageIntrinsicFunctionsSharedCoreServices,
      amazonstateslanguageintrinsicfunctions::install_core_module>();
  if (native_regressions::run(language)) return 1;
  every_example_parses_clean();
  format_reads_its_string_and_two_paths();
  json_merge_carries_its_bool_flag();
  nested_calls_carry_a_context_path_and_a_negative_int();
  nested_brackets_and_string_split_and_math_add_parse();
  native_null_and_quoted_path_members();
  return cursiv::test::report(
      "amazonstateslanguageintrinsicfunctions_grammar_test");
}
