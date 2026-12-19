// The ctl benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "ctl/LspModule.hpp"
#include "cursiv/LanguageBench.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<ctl::CtlSharedServices,
                                    ctl::register_lsp_services>(argc, argv);
}
