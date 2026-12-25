// The smoke test of the language: parse every file in example/ and tests/,
// and check each tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "fasta/CoreServices.hpp"
#include "fasta/ast.hpp"
#include "native_regressions.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<fasta::FastaCoreServices,
                               fasta::FastaSharedCoreServices,
                               fasta::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        ">Seq1|ref| [organism=Mus musculus]|\nACGT");

    const auto* document = audit_result.valueAs<fasta::ast::Document>();
    const auto* header = document && !document->records.empty()
                             ? document->records[0]->description
                             : nullptr;
    REQUIRE(header);
    CHECK(header->text == "Seq1|ref| [organism=Mus musculus]|");
  }

  const auto language = cursiv::createLanguage<fasta::FastaCoreServices,
                                               fasta::FastaSharedCoreServices,
                                               fasta::install_core_module>();
  native_regressions(language.language);

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".fasta")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<fasta::ast::Document>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("fasta_grammar_test");
}
