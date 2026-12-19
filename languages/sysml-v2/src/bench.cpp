// The sysmlv2 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "sysmlv2/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<sysmlv2::SysmlV2SharedServices,
                                    sysmlv2::register_lsp_services>(argc, argv);
}
