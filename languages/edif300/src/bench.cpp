// The edif300 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "edif300/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<edif300::Edif300SharedServices,
                                    edif300::register_lsp_services>(argc, argv);
}
