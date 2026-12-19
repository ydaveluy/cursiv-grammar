// The iso8601 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "iso8601/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<iso8601::Iso8601SharedServices,
                                    iso8601::register_lsp_services>(argc, argv);
}
