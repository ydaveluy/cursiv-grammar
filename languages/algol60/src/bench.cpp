// The algol60 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "algol60/LspModule.hpp"
#include "cursiv/LanguageBench.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<algol60::Algol60SharedServices,
                                    algol60::register_lsp_services>(argc, argv);
}
