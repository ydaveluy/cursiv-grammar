// The rfc1960 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "rfc1960/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<rfc1960::Rfc1960SharedServices,
                                    rfc1960::register_lsp_services>(argc, argv);
}
