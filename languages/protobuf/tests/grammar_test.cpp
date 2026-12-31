
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/DocumentBuilder.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "cursiv/workspace/MemoryFileSystemProvider.hpp"
#include "cursiv/workspace/WorkspaceLock.hpp"
#include "cursiv/workspace/WorkspaceManager.hpp"
#include "keyword_context.hpp"
#include "proto2_extensions.hpp"
#include "protobuf/CoreServices.hpp"
#include "protobuf/Numbers.hpp"
#include "protobuf/ast.hpp"
#include "protobuf/generated/Protobuf/Module.hpp"

namespace {

namespace ast = protobuf::ast;
namespace fs = std::filesystem;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      protobuf::generated::Protobuf::createParser();
  return *p;
}

bool is_clean(const cursiv::ParseResult& r) {
  return r.accepted && r.diagnostics.empty() && !r.cst().recovered();
}

cursiv::ParseResult build(std::string_view text) {
  cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  CHECK(r.accepted);
  return r;
}

// A keyword doubles as a name wherever the state reads one, spelled once.
void soft_keyword_message_name() {
  const cursiv::ParseResult r =
      build("syntax = \"proto3\";\nmessage message { string body = 1; }\n");
  ast::Document* const doc = r.valueAs<ast::Document>();
  REQUIRE(doc != nullptr && doc->messages.size() == 1);
  CHECK(doc->messages[0]->name == "message");
  CHECK(doc->messages[0]->fields.size() == 1);
  if (doc->messages[0]->fields.size() == 1)
    CHECK(doc->messages[0]->fields[0]->name == "body");
}

// A word that begins a statement of a message names a type after a label, in a
// map, in a oneof and in an extend; any other word names one anywhere.
void words_as_types() {
  const cursiv::ParseResult r = build(
      "message M {\n"
      "  weak.y a = 1; map b = 2; .option c = 3; optional option d = 4;\n"
      "  map<string, enum> e = 5;\n"
      "  oneof o { reserved f = 6; }\n"
      "}\n"
      "extend M { message g = 100; repeated optional h = 101; }\n");
  CHECK(is_clean(r));
  const auto* doc = r.valueAs<ast::Document>();
  REQUIRE(doc != nullptr && doc->messages.size() == 1 &&
          doc->extends_.size() == 1);
  const auto* message = doc->messages[0];
  REQUIRE(message->fields.size() == 4 && message->mapFields.size() == 1 &&
          message->oneofs.size() == 1 &&
          message->oneofs[0]->fields.size() == 1);
  CHECK(message->fields[0]->type.refText == "weak.y");
  CHECK(message->fields[1]->type.refText == "map" &&
        message->fields[1]->name == "b");
  CHECK(message->fields[2]->type.refText == ".option" &&
        !message->fields[2]->label);
  CHECK(message->fields[3]->type.refText == "option" &&
        message->fields[3]->label == ast::FieldLabel::optional_);
  CHECK(message->mapFields[0]->valueType.refText == "enum");
  CHECK(message->oneofs[0]->fields[0]->type.refText == "reserved");
  const auto& fields = doc->extends_[0]->fields;
  REQUIRE(fields.size() == 2);
  CHECK(fields[0]->type.refText == "message" && !fields[0]->label);
  CHECK(fields[1]->type.refText == "optional" &&
        fields[1]->label == ast::FieldLabel::repeated_);
}

// `true`/`false` read as the boolean literal in a value position, and as a
// plain field name elsewhere -- a soft keyword, spelled with a local guard
// rather than a reservation.
void true_false_guard() {
  const cursiv::ParseResult r1 =
      build("syntax = \"proto3\";\noption allow = true;\n");
  ast::Document* const doc1 = r1.valueAs<ast::Document>();
  CHECK(doc1 != nullptr && doc1->options.size() == 1);
  if (doc1 != nullptr && doc1->options.size() == 1)
    CHECK(std::holds_alternative<bool>(doc1->options[0]->value) &&
          std::get<bool>(doc1->options[0]->value));

  const cursiv::ParseResult r2 =
      build("syntax = \"proto3\";\nmessage M { bool true = 1; }\n");
  ast::Document* const doc2 = r2.valueAs<ast::Document>();
  CHECK(doc2 != nullptr && doc2->messages.size() == 1);
  if (doc2 != nullptr && doc2->messages.size() == 1 &&
      doc2->messages[0]->fields.size() == 1)
    CHECK(doc2->messages[0]->fields[0]->name == "true");
}

// Hex and octal field numbers, a leading-dot qualified type, `import weak`,
// `extend`, and `reserved N to max` -- constructs the shipped corpus never
// exercises.
void gap_constructs() {
  const std::string src = cursiv::test::readFile(
      (fs::path(CURSIV_TEST_DIR) / "gap_constructs.proto").string());
  const cursiv::ParseResult r = build(src);
  CHECK(is_clean(r));
  ast::Document* const doc = r.valueAs<ast::Document>();
  REQUIRE(doc != nullptr);
  CHECK(doc->imports.size() == 1 && doc->imports[0]->isWeak);
  CHECK(doc->extends_.size() == 1 &&
        doc->extends_[0]->target.refText == "google.protobuf.FileOptions");
  CHECK(doc->messages.size() == 2);
  if (doc->messages.size() == 2) {
    ast::MessageDef* const widget = doc->messages[1];
    CHECK(widget->name == "Widget");
    CHECK(widget->fields.size() == 2);
    if (widget->fields.size() == 2) {
      CHECK(widget->fields[0]->type.refText == ".Outer.Inner");
      CHECK(protobuf::integer_value(widget->fields[1]->number) == 0x2A);
    }
    CHECK(widget->reserved.size() == 1 &&
          widget->reserved[0]->ranges.size() == 1);
    if (widget->reserved.size() == 1 && widget->reserved[0]->ranges.size() == 1)
      CHECK(widget->reserved[0]->ranges[0]->toMax);
  }
}

// Real field values read back from one corpus document, so a converter that
// silently mismaps its value does not pass a structural check alone.
void field_values() {
  const fs::path dir = fs::path(CURSIV_EXAMPLE_DIR) / "example";
  const std::string src =
      cursiv::test::readFile((dir / "example.proto").string());
  const cursiv::ParseResult r = build(src);
  ast::Document* const doc = r.valueAs<ast::Document>();
  REQUIRE(doc != nullptr);

  CHECK(doc->enums.size() == 1);
  if (doc->enums.size() == 1) {
    CHECK(doc->enums[0]->name == "EnumAllowingAlias");
    CHECK(doc->enums[0]->fields.size() == 3);
    if (doc->enums[0]->fields.size() == 3) {
      CHECK(doc->enums[0]->fields[1]->name == "STARTED");
      CHECK(protobuf::integer_value(doc->enums[0]->fields[1]->value) == 1);
    }
  }

  REQUIRE(doc->messages.size() == 2);
  ast::MessageDef* const outer = doc->messages[0];
  CHECK(outer->name == "outer");
  CHECK(outer->messages.size() == 1 && outer->messages[0]->name == "inner");
  CHECK(outer->options.size() == 1);
  if (outer->options.size() == 1) {
    CHECK(outer->options[0]->name->isExtension);
    CHECK(outer->options[0]->name->name == "my_option");
    CHECK(outer->options[0]->name->suffix.has_value() &&
          *outer->options[0]->name->suffix == "a");
    CHECK(std::holds_alternative<bool>(outer->options[0]->value) &&
          std::get<bool>(outer->options[0]->value));
  }
  CHECK(outer->fields.size() == 3);
  if (outer->fields.size() == 3) {
    CHECK(outer->fields[0]->name == "inner_message" &&
          outer->fields[0]->type.refText == "inner");
    CHECK(outer->fields[0]->label.has_value() &&
          *outer->fields[0]->label == ast::FieldLabel::repeated_);
    CHECK(outer->fields[2]->name == "optional_field" &&
          protobuf::integer_value(outer->fields[2]->number) == 5);
    CHECK(outer->fields[2]->label.has_value() &&
          *outer->fields[2]->label == ast::FieldLabel::optional_);
  }
  CHECK(outer->mapFields.size() == 1);
  if (outer->mapFields.size() == 1) {
    CHECK(outer->mapFields[0]->keyType == "int32");
    CHECK(outer->mapFields[0]->scalarValueType == "string");
    CHECK(outer->mapFields[0]->name == "my_map");
  }

  ast::MessageDef* const foo = doc->messages[1];
  CHECK(foo->name == "Foo");
  CHECK(foo->reserved.size() == 2);
  if (foo->reserved.size() == 2) {
    CHECK(foo->reserved[0]->ranges.size() == 3);
    if (foo->reserved[0]->ranges.size() == 3) {
      CHECK(protobuf::integer_value(foo->reserved[0]->ranges[0]->from) == 2);
      CHECK(protobuf::integer_value(foo->reserved[0]->ranges[2]->from) == 9);
      CHECK(foo->reserved[0]->ranges[2]->to.has_value() &&
            protobuf::integer_value(*foo->reserved[0]->ranges[2]->to) == 11);
    }
    CHECK(foo->reserved[1]->fieldNames.size() == 2);
    if (foo->reserved[1]->fieldNames.size() == 2) {
      CHECK(foo->reserved[1]->fieldNames[0] == "foo");
      CHECK(foo->reserved[1]->fieldNames[1] == "bar");
    }
  }

  CHECK(doc->services.size() == 1);
  if (doc->services.size() == 1) {
    CHECK(doc->services[0]->name == "SearchService");
    CHECK(doc->services[0]->rpcs.size() == 1);
    if (doc->services[0]->rpcs.size() == 1) {
      CHECK(doc->services[0]->rpcs[0]->name == "Search");
      CHECK(doc->services[0]->rpcs[0]->requestType.refText == "SearchRequest");
      CHECK(doc->services[0]->rpcs[0]->responseType.refText ==
            "SearchResponse");
    }
  }
}

// A field option's quoted pattern, hex/octal escapes decoded.
void field_option_unescape() {
  const fs::path dir = fs::path(CURSIV_EXAMPLE_DIR) / "example";
  const std::string src =
      cursiv::test::readFile((dir / "helloworldreserved.proto").string());
  const cursiv::ParseResult r = build(src);
  ast::Document* const doc = r.valueAs<ast::Document>();
  REQUIRE(doc != nullptr && doc->messages.size() == 2);
  ast::MessageDef* const req = doc->messages[0];
  CHECK(req->name == "HelloRequest");
  CHECK(req->fields.size() == 1 && req->fields[0]->options.size() == 1);
  if (req->fields.size() == 1 && req->fields[0]->options.size() == 1) {
    ast::FieldOption* const opt = req->fields[0]->options[0];
    CHECK(opt->name->name == "validate.rules");
    CHECK(opt->name->suffix.has_value() &&
          *opt->name->suffix == "string.pattern");
    CHECK(std::holds_alternative<std::string>(opt->value) &&
          std::get<std::string>(opt->value) == "^\\w+( +\\w+)*$");
  }
}

void literal_and_aggregate_values() {
  const std::string source = R"pb(syntax = "pro" /* version */ "to3"
                                  ;
option java_package = "\1Z\12Q\x4G" /* 'ignored' */ "tail";
option java_outer_classname = "\u0041\U0001F600\uD83D\uDE00\777Z";
enum E { reserved - /* low */ 3 to - 1; Z=0; }
option (cfg) = { names: ["a", "b"]; child < count: - /* sign */ 1 >, count: 2 };
)pb";
  const auto r = build(source);
  CHECK(is_clean(r));
  const auto* doc = r.valueAs<ast::Document>();
  REQUIRE(doc != nullptr && doc->options.size() == 3 && doc->enums.size() == 1);
  CHECK(doc->syntax == "proto3");
  const auto* text = std::get_if<std::string>(&doc->options[0]->value);
  CHECK(text != nullptr && *text == std::string_view("\1Z\12Q\4Gtail"));
  const auto* unicode = std::get_if<std::string>(&doc->options[1]->value);
  CHECK(unicode != nullptr && *unicode == "A😀😀\xffZ");
  CHECK(doc->enums[0]->reserved.size() == 1);
  if (doc->enums[0]->reserved.size() == 1) {
    const auto& ranges = doc->enums[0]->reserved[0]->ranges;
    CHECK(ranges.size() == 1);
    if (ranges.size() == 1)
      CHECK(protobuf::integer_value(ranges[0]->from) == -3 && ranges[0]->to &&
            protobuf::integer_value(*ranges[0]->to) == -1);
  }
  const auto* aggregate =
      std::get_if<ast::MessageValue*>(&doc->options[2]->value);
  REQUIRE(aggregate != nullptr && *aggregate != nullptr &&
          (*aggregate)->fields.size() == 3);
  const auto* names =
      std::get_if<ast::MessageListValue*>(&(*aggregate)->fields[0]->value);
  CHECK(names != nullptr && *names != nullptr && (*names)->items.size() == 2);
  if (names != nullptr && *names != nullptr && (*names)->items.size() == 2)
    CHECK(std::get<std::string>((*names)->items[1]) == "b");
  const auto* child =
      std::get_if<ast::MessageValue*>(&(*aggregate)->fields[1]->value);
  CHECK(child != nullptr && *child != nullptr && (*child)->fields.size() == 1);
  if (child != nullptr && *child != nullptr && (*child)->fields.size() == 1)
    CHECK(
        protobuf::integer_value(
            std::get<ast::NumberLiteral*>((*child)->fields[0]->value)->text) ==
        -1);
}

void integer_constant_range() {
  const std::string source = R"pb(syntax = "proto3"
                                  ;
option (maximum) = 18446744073709551615;
option (hexadecimal) = + /* sign */ 0xffffffffffffffff;
option (minimum) = - /* sign */ 9223372036854775808;
option (small) = 42;
)pb";
  const auto r = build(source);
  CHECK(is_clean(r));
  const auto* doc = r.valueAs<ast::Document>();
  REQUIRE(doc != nullptr && doc->options.size() == 4);
  const auto number = [&](unsigned i) {
    const auto* node = std::get<ast::NumberLiteral*>(doc->options[i]->value);
    return protobuf::number_value(node->text, node->floating);
  };
  CHECK(std::get<std::uint64_t>(*number(0)) == UINT64_MAX);
  CHECK(std::get<std::uint64_t>(*number(1)) == UINT64_MAX);
  CHECK(std::get<std::int64_t>(*number(2)) == INT64_MIN);
  CHECK(std::get<std::uint64_t>(*number(3)) == 42);
}

void corpus() {
  const fs::path dir = fs::path(CURSIV_EXAMPLE_DIR) / "example";
  std::vector<fs::path> files;
  for (const fs::directory_entry& e : fs::recursive_directory_iterator(dir))
    if (e.is_regular_file() && e.path().extension() == ".proto")
      files.push_back(e.path());
  CHECK(files.size() == 29);
  std::sort(files.begin(), files.end());

  int clean_count = 0;
  for (const fs::path& file : files) {
    const std::string src = cursiv::test::readFile(file.string());
    const cursiv::ParseResult r = engine().parse(src, cursiv::kNoCancel);
    CHECK(is_clean(r));
    if (is_clean(r)) ++clean_count;
  }
  CHECK(clean_count == 29);
}

void imported_extension_ranges() {
  const auto rootUri = cursiv::pathToFileUri("protobuf-test-workspace");
  const auto baseUri = rootUri + "/types/base.proto";
  const auto directUri = rootUri + "/client/direct.proto";
  const auto publicUri = rootUri + "/client/public.proto";
  const auto privateUri = rootUri + "/client/private.proto";
  const std::string_view changedBase[] = {baseUri};
  constexpr auto base =
      "package kit; message Box { message Item { extensions 100 to 110; } }";
  auto disk = std::make_unique<cursiv::MemoryFileSystemProvider>();
  auto& files = *disk;
  files.addFile(baseUri, base);
  files.addFile(rootUri + "/types/public.proto",
                R"(import public "types/base.proto";)");
  files.addFile(rootUri + "/types/private.proto",
                R"(import "types/base.proto";)");
  files.addFile(directUri, R"(package kit; import "types/base.proto";
    extend Box.Item { optional int32 extra = 111; })");
  files.addFile(publicUri, R"(import "types/public.proto";
    extend .kit.Box.Item { optional int32 edge = 110; optional int32 extra = 111; })");
  files.addFile(privateUri, R"(import "types/private.proto";
    extend .kit.Box.Item { optional int32 extra = 111; })");
  const auto language =
      cursiv::createLanguage<protobuf::ProtobufCoreServices,
                             protobuf::ProtobufSharedCoreServices,
                             protobuf::install_core_module>(std::move(disk));
  auto& shared = *language.shared;
  const cursiv::WorkspaceFolder root{rootUri, "schema"};
  shared.workspaceManager->initializeWorkspace(std::span(&root, 1),
                                               cursiv::kNoCancel);

  const auto rangeErrors = [&](std::string_view uri) -> std::size_t {
    const auto document = shared.documents->getDocument(uri);
    CHECK(document != nullptr);
    if (!document) return 0;
    return std::ranges::count_if(
        document->diagnostics, [](const auto& diagnostic) {
          return diagnostic.code == "protobuf.extension-range";
        });
  };
  CHECK(rangeErrors(directUri) == 1);
  CHECK(rangeErrors(publicUri) == 1);
  CHECK(rangeErrors(privateUri) == 0);

  const auto target = shared.documents->getDocument(baseUri);
  REQUIRE(target != nullptr);
  struct {
    int direct = 0, reexport = 0, hidden = 0;
  } phases;
  const auto listen = [&] {
    return shared.documentBuilder->onBuildPhase(
        cursiv::DocumentState::Validated,
        [&phases](std::span<cursiv::Document* const> built,
                  const cursiv::CancellationToken&) {
          for (const auto* document : built) {
            if (document->uri.ends_with("/client/direct.proto"))
              ++phases.direct;
            else if (document->uri.ends_with("/client/public.proto"))
              ++phases.reexport;
            else if (document->uri.ends_with("/client/private.proto"))
              ++phases.hidden;
          }
        });
  };
  auto listening = listen();
  shared.workspaceLock->write([&](const cursiv::CancellationToken& token) {
    target->isOpen = true;
    shared.documentFactory->attachTextDocument(
        *target,
        cursiv::TextDocument::create(baseUri, "protobuf", 2,
                                     "package kit; message Box { message Item "
                                     "{ extensions 100 to 111; } }"));
    shared.documentBuilder->update(changedBase, {}, token);
  });
  CHECK(rangeErrors(directUri) == 0);
  CHECK(rangeErrors(publicUri) == 0);

  files.erase(baseUri);
  shared.documentBuilder->update({}, changedBase, cursiv::kNoCancel);
  CHECK(rangeErrors(publicUri) == 0);
  files.addFile(baseUri, base);
  shared.documentBuilder->update(changedBase, {}, cursiv::kNoCancel);
  CHECK(rangeErrors(directUri) == 1);
  CHECK(rangeErrors(publicUri) == 1);
  listening = {};
  CHECK(phases.direct == 3);
  CHECK(phases.reexport == 3);
  // It names a type of the changed file, so it is linked again, unresolved.
  CHECK(phases.hidden == 3);

  const std::string_view changedClient[] = {directUri};
  files.addFile(directUri, "package kit; message Local {}");
  shared.documentBuilder->update(changedClient, {}, cursiv::kNoCancel);
  listening = listen();
  shared.documentBuilder->update(changedBase, {}, cursiv::kNoCancel);
  listening = {};
  CHECK(phases.direct == 3);
  CHECK(phases.reexport == 4);
  CHECK(phases.hidden == 4);
}

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<protobuf::ProtobufCoreServices,
                             protobuf::ProtobufSharedCoreServices,
                             protobuf::install_core_module>();
  protobuf_proto2_extensions::run(language.language);
  protobuf_keyword_context::run(*language.language.parser);
  {
    cursiv::test::expectCleanParse(
        *language.language.parser,
        "syntax=\"proto3\"; message M { string s = 1 [deprecated = true]; "
        "repeated int32 n = 2 [packed = true]; } enum E { Z = 0 [deprecated = "
        "true]; }");
  }
  for (const auto source :
       {"syntax=\"fish\"; message M{}",
        "syntax=\"proto3\";package a;package b;",
        "message M {} message M {}",
        "message M {} enum M { A = 0; }",
        "service S {} message S {}",
        "message M { message N {} message N {} }",
        "message M { enum E { A=0; } optional int32 A=1; }",
        "message M { message N {} oneof N { int32 a=1; } }",
        "message M { optional group Foo=1{} message Foo{} }",
        "message M { enum E { X=0; } oneof U { group X=1{} } }",
        "message A{} message B{} message C{} message D{} message E{} "
        "message F{} message G{} message H{} message A{}",
        "enum E { A=0; } enum F { A=0; }",
        "message M {} service S { rpc R(M) returns (M); rpc R(M) returns (M); }",
        "message M { reserved 1, 1; }",
        "message M { reserved 9 to max; reserved 1 to 9; }",
        "message M { reserved 1 to 25, 2, 4; optional int32 f=23; }",
        "enum E { A=0; reserved -5 to -1; reserved -2; }",
        "enum E { A=0; reserved 1 to max, 2147483647; }",
        "message M { reserved \"a\", \"a\"; }",
        "enum E { A=0; reserved \"b\"; reserved \"b\"; }",
        "syntax=\"proto3\";message M{int32 a=1[default=1];}",
        "syntax=\"proto3\";message M{string a=1[default=\"x\"];}",
        "syntax=\"proto3\";message M{required int32 a=1;}",
        "syntax=\"proto2\";message M{int32 a=1;}", "syntax=\"proto3\";enum E{}",
        "syntax=\"proto3\";enum E{A=1;}", "syntax=\"proto3\";enum E{A=0;B=0;}",
        "syntax=\"proto3\";message M{int32 a=1;oneof q{int32 b=1;}}",
        "syntax=\"proto3\";message M{reserved 1;int32 a=1;}",
        "syntax=\"proto3\";message M{reserved \"a\";int32 a=1;}",
        "syntax=\"proto3\";enum E{reserved 1;A=0;B=1;}",
        "syntax=\"proto3\";enum E{reserved \"A\";A=0;}",
        "syntax=\"proto3\";message M{oneof q{}}",
        "syntax=\"proto2\";message M{map<string,int32>x=1[default=1];}"}) {
    CHECK(!cursiv::test::validationHelper(language.language, source)
               .diagnostics.empty());
  }
  for (const auto source :
       {"syntax=\"proto3\";enum E{option allow_alias=true;A=0;B=0;}",
        "message M { message X {} } message N { message X {} }",
        "message M { enum E { A=0; } } message N { enum E { A=0; } }",
        "message M { reserved 10 to max, 1 to 4; reserved 5, 6 to 9; }",
        "enum E { A=0; reserved -5 to -1, 1 to max; reserved \"a\", \"B\"; }",
        "message M { reserved \"field\", \"Field\"; }",
        "syntax=\"proto2\";message M{required int32 a=1[default=1];}",
        "message M{required int32 a=1;}", "syntax=\"proto2\";enum E{A=1;}",
        "syntax=\"proto2\";message M{oneof x{int32 a=1[default=1];}}", ""}) {
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
}

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  soft_keyword_message_name();
  words_as_types();
  true_false_guard();
  gap_constructs();
  field_values();
  field_option_unescape();
  literal_and_aggregate_values();
  integer_constant_range();
  imported_extension_ranges();
  corpus();
  return cursiv::test::report("protobuf_grammar_test");
}
