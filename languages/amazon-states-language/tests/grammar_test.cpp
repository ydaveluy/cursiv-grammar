// The grammar's smoke test: every corpus example parses clean with no
// diagnostics, plus one document of this port's own for fields the shipped
// corpus never reaches. A few field values are read back -- a converter
// that silently gave the wrong value would still pass a structural check.

#include <memory>
#include <string>
#include <type_traits>
#include <vector>

#include "amazonstateslanguage/CoreServices.hpp"
#include "amazonstateslanguage/ast.hpp"
#include "amazonstateslanguage/generated/AmazonStatesLanguage/Module.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace ast = amazonstateslanguage::ast;
namespace generated = amazonstateslanguage::generated::AmazonStatesLanguage;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p = generated::createParser();
  return *p;
}

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

template <class T>
bool only(const std::vector<T>& list, std::type_identity_t<T> value) {
  return list.size() == 1 && list[0] == value;
}

template <class T>
T* single(const std::vector<T*>& list) {
  return list.size() == 1 ? list[0] : nullptr;
}

bool names(const std::vector<cursiv::reference<ast::State>>& list,
           std::string_view name) {
  return list.size() == 1 && list[0].refText == name;
}

const ast::Binding* find(const ast::Object* obj, std::string_view key) {
  if (obj == nullptr) return nullptr;
  for (const ast::Binding* member : obj->members)
    if (member != nullptr && member->key == key) return member;
  return nullptr;
}

const ast::State* find(const ast::Program* program, std::string_view name) {
  if (program == nullptr) return nullptr;
  for (const ast::State* state : program->states)
    if (state != nullptr && state->name == name) return state;
  return nullptr;
}

void every_corpus_example_parses_clean() {
  static constexpr const char* files[] = {
      "choice_state.asl",
      "dynamodb-semaphore.asl",
      "dynamodb_put_update_get_item.asl",
      "fail_state.asl",
      "lambda_catch.asl",
      "lambda_retry.asl",
      "map_state.asl",
      "map_state_legacy.asl",
      "parallel_state.asl",
      "pass_state.asl",
      "workflow.asl",
  };
  for (const char* name : files) {
    const std::string text =
        cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/" + name);
    CHECK(!text.empty());
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(engine(), text);

    CHECK(r.valueAs<ast::Program>() != nullptr);
  }
}

// dynamodb_put_update_get_item.asl: three Task states chained by Next, each
// with a Parameters object whose entries bind a JSONPath through a `.$` key.
void dynamodb_example_reads_back() {
  const std::string text = cursiv::test::readFile(
      std::string(CURSIV_EXAMPLE_DIR) + "/dynamodb_put_update_get_item.asl");
  const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  const ast::Program* const program = r.valueAs<ast::Program>();
  REQUIRE(program != nullptr);
  CHECK(only(program->comment, "DYNAMODB_PUT_UPDATE_GET_ITEM"));
  CHECK(names(program->start_at, "PutItem"));
  CHECK(program->states.size() == 3);

  const ast::State* const put = find(program, "PutItem");
  REQUIRE(put != nullptr);
  CHECK(only(put->types, "Task"));
  CHECK(only(put->resources, "arn:aws:states:::dynamodb:putItem"));
  CHECK(put->result_paths.size() == 1 &&
        std::get<std::string>(put->result_paths[0]) == "$.putItemOutput");
  CHECK(names(put->next, "UpdateItem"));
  const ast::Object* const parameters = single(put->parameters);
  REQUIRE(parameters != nullptr);
  const ast::Binding* const table_name = find(parameters, "TableName.$");
  CHECK(table_name != nullptr);
  if (table_name != nullptr)
    CHECK(std::get<std::string>(table_name->value) == "$.TableName");
}

// choice_state.asl: the first Choices entry is `{"Not": {...}, "Next": ...}`
// -- a CompositeRule wrapping one ComparisonRule.
void choice_state_composite_reads_back() {
  const std::string text = cursiv::test::readFile(
      std::string(CURSIV_EXAMPLE_DIR) + "/choice_state.asl");
  const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  const ast::Program* const program = r.valueAs<ast::Program>();
  REQUIRE(program != nullptr);
  const ast::State* const choice = find(program, "ChoiceStateX");
  REQUIRE(choice != nullptr);
  CHECK(choice->choices.size() == 3);
  CHECK(names(choice->default_states, "DefaultState"));
  if (choice->choices.empty()) return;

  const ast::CompositeRule* const first =
      as<ast::CompositeRule>(choice->choices[0]);
  REQUIRE(first != nullptr);
  CHECK(only(first->logical_op, "Not"));
  CHECK(names(first->next, "Public"));
  REQUIRE(first->operands.size() == 1);
  const ast::ComparisonRule* const inner =
      as<ast::ComparisonRule>(first->operands[0]);
  REQUIRE(inner != nullptr);
  CHECK(only(inner->variable, "$.type"));
  CHECK(only(inner->comparison_op, "StringEquals"));
}

void uncommon_fields_example_parses_clean_and_reads_back() {
  const std::string text = cursiv::test::readFile(std::string(CURSIV_TEST_DIR) +
                                                  "/uncommon_fields.asl");
  CHECK(!text.empty());
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(engine(), text);

  const ast::Program* const program = r.valueAs<ast::Program>();
  REQUIRE(program != nullptr);
  CHECK(only(program->version, "1.0"));
  CHECK(only(program->timeout_seconds, 300));

  const ast::State* const work = find(program, "Work");
  REQUIRE(work != nullptr);
  CHECK(only(work->max_concurrencies, 2));
  const ast::Object* const selector = single(work->item_selectors);
  CHECK(selector != nullptr);
  if (selector != nullptr) CHECK(find(selector, "item.$") != nullptr);
  const ast::ItemReader* const reader = single(work->item_readers);
  CHECK(reader != nullptr);
  if (reader != nullptr) {
    const ast::ReaderConfig* const rc = single(reader->reader_config);
    CHECK(rc != nullptr);
    if (rc != nullptr) {
      CHECK(only(rc->max_items, 100));
      CHECK(only(rc->max_items_path, "$.limit"));
    }
  }
  const ast::Program* const processor = single(work->item_processors);
  CHECK(processor != nullptr);
  if (processor != nullptr) {
    CHECK(single(processor->processor_config) != nullptr);
    if (single(processor->processor_config) != nullptr)
      CHECK(only(single(processor->processor_config)->mode, "INLINE"));
    const ast::State* const item = find(processor, "Item");
    CHECK(item != nullptr);
    if (item != nullptr) {
      CHECK(only(item->timeout_seconds_paths, "$.timeout"));
      CHECK(only(item->heartbeat_seconds, 5));
      CHECK(only(item->heartbeat_seconds_paths, "$.heartbeat"));
      CHECK(single(item->result_selectors) != nullptr);
      CHECK(item->catch_.size() == 1);
      if (item->catch_.size() == 1)
        CHECK(only(item->catch_[0]->comment, "swallow everything"));
    }
  }

  const ast::State* const done = find(program, "Done");
  CHECK(done != nullptr);
  if (done != nullptr) CHECK(only(done->error_paths, "$.lastError"));
}

void state_keys_written_twice_keep_both() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(),
      R"({"StartAt": "S", "States": {"S": {"Type": "Task", "Resource": "a",)"
      R"( "Parameters": {"x": 1}, "Resource": "b", "Parameters": {"y": 2},)"
      R"( "Retry": [{"MaxAttempts": 1, "MaxAttempts": 2}], "End": true}}})");

  const ast::State* const state = find(r.valueAs<ast::Program>(), "S");
  REQUIRE(state != nullptr);
  CHECK(state->resources.size() == 2 && state->resources[0] == "a" &&
        state->resources[1] == "b");
  CHECK(state->parameters.size() == 2 &&
        find(state->parameters[1], "y") != nullptr);
  CHECK(state->retry.size() == 1 && state->retry[0]->max_attempts.size() == 2 &&
        state->retry[0]->max_attempts[1] == 2);
}

void json_values_and_escaped_names_read_back() {
  const auto r = cursiv::test::expectCleanParse(
      engine(),
      R"({"St\u0061rtAt":"S","States":{"S":{"T\u0079pe":"Pass",)"
      R"("Result":[null,"null","\u00E9","\uD83D\uDE00","line\nend"],"End":true}}})");

  const auto* program = r.valueAs<ast::Program>();
  CHECK(program && names(program->start_at, "S"));
  const auto* state = find(program, "S");
  CHECK(state && only(state->types, "Pass"));
  if (!state || state->results.size() != 1) return;
  const auto* value = std::get_if<ast::Value*>(&state->results[0]);
  const auto* array = value ? as<ast::Array>(*value) : nullptr;
  REQUIRE(array && array->items.size() == 5);
  CHECK(std::holds_alternative<std::monostate>(array->items[0]));
  constexpr std::string_view expected[] = {"null", "é", "😀", "line\nend"};
  for (std::size_t i = 0; i < 4; ++i) {
    const auto* text = std::get_if<std::string>(&array->items[i + 1]);
    CHECK(text && *text == expected[i]);
  }

  for (
      const char* source :
      {R"({"States":{"S":{"Type":"Pass","Result":["key":1],"End":true}}})",
       R"({"States":{"S":{"Type":"Pass","Parameters":{"x":["key":1]},"End":true}}})"}) {
    const auto invalid = engine().parse(source, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
}

void native_jsonata_fields_read_back() {
  const auto r = cursiv::test::expectCleanParse(
      engine(),
      R"({"QueryLanguage":"JSONata","StartAt":"Choose","States":{)"
      R"("Choose":{"Type":"Choice","Assign":{"fallback":true},"Choices":[)"
      R"({"Condition":"{% $states.input.ok %}","Assign":{"picked":1},)"
      R"("Output":{"picked":true},"Next":"Work"}]},)"
      R"("Work":{"Type":"Task","Arguments":{"x":"{% $picked %}"},)"
      R"("Credentials":{"RoleArn":"arn:aws:iam::123:role/test"},)"
      R"("Resource":"arn:aws:lambda:test","Output":null,"End":true}}})");

  const auto* program = r.valueAs<ast::Program>();
  CHECK(program && only(program->query_languages, "JSONata"));
  const auto* choose = find(program, "Choose");
  CHECK(choose && choose->assignments.size() == 1 &&
        choose->choices.size() == 1);
  if (choose && choose->choices.size() == 1) {
    const auto* rule = as<ast::JsonataChoiceRule>(choose->choices[0]);
    CHECK(rule && rule->conditions.size() == 1 &&
          std::get<std::string>(rule->conditions[0]) ==
              "{% $states.input.ok %}" &&
          rule->assignments.size() == 1 && rule->outputs.size() == 1);
  }
  const auto* work = find(program, "Work");
  CHECK(work && work->arguments.size() == 1 && work->credentials.size() == 1 &&
        work->outputs.size() == 1 &&
        std::holds_alternative<std::monostate>(work->outputs[0]));

  const auto map = cursiv::test::expectCleanParse(
      engine(),
      R"({"QueryLanguage":"JSONata","StartAt":"M","States":{"M":{)"
      R"("Type":"Map","Items":[1,2],"MaxConcurrency":"{% 2 %}",)"
      R"("ItemBatcher":{"MaxItemsPerBatch":2},"ToleratedFailurePercentage":1.5,)"
      R"("ItemSelector":"{% $states.context.Map.Item.Value %}",)"
      R"("ItemReader":{"Resource":"arn:aws:states:::s3:getObject",)"
      R"("Arguments":{"Bucket":"bucket","Key":"input.json"},)"
      R"("ReaderConfig":{"InputType":"JSON","MaxItems":"{% 100 %}"}},)"
      R"("ItemProcessor":{"ProcessorConfig":{"Mode":"DISTRIBUTED",)"
      R"("ExecutionType":"EXPRESS"},"StartAt":"D","States":{)"
      R"("D":{"Type":"Succeed"}}},"ResultWriter":{)"
      R"("Resource":"arn:aws:states:::s3:putObject",)"
      R"("Arguments":{"Bucket":"bucket","Prefix":"out"}},)"
      R"("Label":"batch","End":true}}})");

  const auto* state = find(map.valueAs<ast::Program>(), "M");
  CHECK(state && state->map_options.size() == 5 &&
        state->map_options[0]->key == "Items" &&
        state->map_options[4]->key == "Label");
  CHECK(state && state->numeric_expressions.size() == 1 &&
        state->numeric_expressions[0]->key == "MaxConcurrency" &&
        std::get<std::string>(state->numeric_expressions[0]->value) ==
            "{% 2 %}" &&
        state->item_selector_values.size() == 1);
  if (state && state->item_readers.size() == 1) {
    const auto* reader = state->item_readers[0];
    CHECK(reader->arguments.size() == 1 && reader->reader_config.size() == 1 &&
          reader->reader_config[0]->extensions.size() == 1 &&
          reader->reader_config[0]->extensions[0]->key == "MaxItems");
  }
  if (state && state->item_processors.size() == 1 &&
      state->item_processors[0]->processor_config.size() == 1) {
    CHECK(only(state->item_processors[0]->processor_config[0]->execution_type,
               "EXPRESS"));
  }
}

void the_examples_parse() {
  {
    const auto language = cursiv::createLanguage<
        amazonstateslanguage::AmazonStatesLanguageCoreServices,
        amazonstateslanguage::AmazonStatesLanguageSharedCoreServices,
        amazonstateslanguage::install_core_module>();
    constexpr auto source =
        R"({"StartAt":"A","Comment":"first","Comment":"second","States":{"A":{"Type":"Succeed"}}})";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* program = result.valueAs<ast::Program>();
    CHECK(program && program->members.size() == 4 &&
          program->members[1] == "Comment" &&
          program->members[2] == "Comment" && program->comment.size() == 2 &&
          program->comment[0] == "first" && program->comment[1] == "second");
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(validation.diagnostics.size() == 1);
    const auto valid = cursiv::test::validationHelper(
        language.language,
        R"({"States":{"A":{"Type":"Succeed"}},"StartAt":"A"})");
    CHECK(valid.diagnostics.empty());
  }
  every_corpus_example_parses_clean();
  dynamodb_example_reads_back();
  choice_state_composite_reads_back();
  uncommon_fields_example_parses_clean_and_reads_back();
  state_keys_written_twice_keep_both();
  json_values_and_escaped_names_read_back();
  native_jsonata_fields_read_back();
  {
    const auto language = cursiv::createLanguage<
        amazonstateslanguage::AmazonStatesLanguageCoreServices,
        amazonstateslanguage::AmazonStatesLanguageSharedCoreServices,
        amazonstateslanguage::install_core_module>();
    for (
        const char* source :
        {R"({"States":{"S":{"Type":"Succeed"}}})",
         R"({"StartAt":"missing","States":{"S":{"Type":"Succeed"}}})",
         R"({"StartAt":"S","States":{"S":{"Type":"Succeed"},"S":{"Type":"Succeed"}}})",
         R"({"StartAt":"S","States":{"S":{"Comment":"missing Type"}}})"}) {
      const auto result =
          cursiv::test::validationHelper(language.language, source);
      CHECK(!result.diagnostics.empty());
    }
    const auto escaped_duplicate = cursiv::test::validationHelper(
        language.language,
        R"({"StartAt":"S","Comment":"a","Comm\u0065nt":"b","States":{"S":{"Type":"Succeed"}}})");
    CHECK(escaped_duplicate.diagnostics.size() == 1);
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        engine(),
        R"({"StartAt":"S","States":{"S":{"Type":"Task","Resource":"r","InputPath":null,"OutputPath":null,"ResultPath":null,"Catch":[{"ErrorEquals":["E"],"ResultPath":null,"Next":"Done"}],"Next":"Done"},"Done":{"Type":"Succeed"}}})");
    const auto* program = parsed.valueAs<ast::Program>();
    const auto* state = find(program, "S");
    CHECK(state);
    if (state) {
      for (const auto* paths :
           {&state->input_paths, &state->output_paths, &state->result_paths}) {
        CHECK(paths->size() == 1 &&
              std::holds_alternative<std::monostate>((*paths)[0]));
      }
      CHECK(state->catch_.size() == 1 &&
            state->catch_[0]->result_path.size() == 1 &&
            std::holds_alternative<std::monostate>(
                state->catch_[0]->result_path[0]));
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("amazonstateslanguage_grammar_test");
}
