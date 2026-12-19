// The smtlibv2 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "smtlibv2/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<smtlibv2::Smtlibv2SharedServices,
                                    smtlibv2::register_lsp_services>(argc,
                                                                     argv);
}
