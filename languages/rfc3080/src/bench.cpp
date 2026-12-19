// The rfc3080 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "rfc3080/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<rfc3080::Rfc3080SharedServices,
                                    rfc3080::register_lsp_services>(argc, argv);
}
