// The rfc1035 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "rfc1035/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<rfc1035::Rfc1035SharedServices,
                                    rfc1035::register_lsp_services>(argc, argv);
}
