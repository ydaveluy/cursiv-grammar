// The grammar's end to end check: every document under example/ parses
// clean, with no recovery, and builds a Document root.

#include <filesystem>
#include <string>

#include "bencoding/CoreServices.hpp"
#include "bencoding/ast.hpp"
#include "bencoding/generated/Bencoding/Module.hpp"
#include "code_audit.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"

namespace {

void the_examples_parse() {
  {
    for (const std::string_view malformed :
         {"li1e", "d1:ae", "i-e", "4:abc", "999999999999999999999999:x"}) {
      const auto rejected =
          bencoding::generated::Bencoding::createParser()->parse(
              malformed, cursiv::kNoCancel);
      REQUIRE(rejected.cst().recovered());
      CHECK(!rejected.diagnostics.empty());
    }
    // Deep collections use an explicit stack, with no syntax depth cutoff.
    std::string deep(2048, 'l');
    deep.append(2048, 'e');
    cursiv::test::expectCleanParse(
        *bencoding::generated::Bencoding::createParser(), deep);

    cursiv::CancellationTokenSource cancellation;
    cancellation.request_stop();
    bool cancelled = false;
    try {
      (void)bencoding::generated::Bencoding::createParser()->parse(
          "0:", cancellation.get_token());
    } catch (const cursiv::OperationCancelled&) {
      cancelled = true;
    }
    CHECK(cancelled);
  }

  namespace fs = std::filesystem;

  const auto language =
      cursiv::createLanguage<bencoding::BencodingCoreServices,
                             bencoding::BencodingSharedCoreServices,
                             bencoding::install_core_module>();

  check_native_audit(language.language);

  const auto invalid_integer =
      cursiv::test::validationHelper(language.language, "i-0e");
  REQUIRE(invalid_integer.diagnostics.size() == 1);
  CHECK(invalid_integer.diagnostics[0].range.begin == 1);
  CHECK(invalid_integer.diagnostics[0].range.end == 3);
  {
    const std::string source(
        "l0:5:d\0:e\xff"
        "i42ee",
        15);
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* doc = parsed.valueAs<bencoding::ast::Document>();
    REQUIRE(doc);

    REQUIRE(doc->values.size() == 1);
    const auto list = std::get_if<bencoding::ast::List*>(&doc->values[0]);
    REQUIRE(list);
    REQUIRE((*list)->items.size() == 3);
    const auto empty =
        std::get_if<bencoding::ast::ByteString*>(&(*list)->items[0]);
    const auto bytes =
        std::get_if<bencoding::ast::ByteString*>(&(*list)->items[1]);
    const auto integer =
        std::get_if<bencoding::ast::Integer*>(&(*list)->items[2]);
    REQUIRE(empty);
    CHECK((*empty)->value().empty());
    REQUIRE(bytes);
    REQUIRE((*bytes)->length() == "5");
    CHECK((*bytes)->value() == std::string_view("d\0:e\xff", 5));
    REQUIRE(integer);
    CHECK((*integer)->text == "42");
  }

  const std::string padded = std::string(4096, '0') + "3:abc";
  const auto paddedResult =
      cursiv::test::validationHelper(language.language, padded);
  REQUIRE(paddedResult.diagnostics.size() == 1);
  CHECK(paddedResult.diagnostics[0].code == "bencoding.string-length");
  CHECK(paddedResult.diagnostics[0].range.end == 4097);

  const auto duplicates =
      cursiv::test::validationHelper(language.language, "d1:ai0e1:ai1e1:ai2ee");
  REQUIRE(duplicates.diagnostics.size() == 3);
  CHECK(duplicates.diagnostics[0].code == "bencoding.duplicate-key");
  CHECK(duplicates.diagnostics[1].code == "bencoding.duplicate-key");
  CHECK(duplicates.diagnostics[2].code == "bencoding.duplicate-key");
  const auto unordered =
      cursiv::test::validationHelper(language.language, "d1:zi0e2:aai1ee");
  REQUIRE(unordered.diagnostics.size() == 1);
  CHECK(unordered.diagnostics[0].code == "bencoding.key-order");

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file()) continue;
      const fs::path path = entry.path();
      if (path.extension() != ".torrent") continue;

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<bencoding::ast::Document>();
      REQUIRE(root != nullptr);
      ++count;
    }
  }
  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("bencoding_grammar_test");
}
