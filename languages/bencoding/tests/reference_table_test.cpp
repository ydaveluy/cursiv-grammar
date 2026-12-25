#include <array>
#include <utility>

#include "bencoding/CoreServices.hpp"
#include "bencoding/generated/Bencoding/Module.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/services/CoreLanguage.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<bencoding::BencodingCoreServices,
                             bencoding::BencodingSharedCoreServices,
                             bencoding::install_core_module>();
  const auto factory = bencoding::generated::Bencoding::createParser();
  for (const cursiv::Parser* parser : std::array<const cursiv::Parser*, 2>{
           language.language.parser.get(), factory.get()}) {
    for (const auto source : {"d1:ai1ee", "0:", "4:abc"}) {
      auto original = parser->parse(source, cursiv::kNoCancel);
      auto result = std::move(original);
      CHECK(!result.references);
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("bencoding_reference_table_test");
}
