// The wren benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "wren/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<wren::WrenSharedServices,
                                    wren::register_lsp_services>(argc, argv);
}
