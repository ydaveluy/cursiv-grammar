// The miniscript benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "miniscript/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<miniscript::MiniscriptSharedServices,
                                    miniscript::register_lsp_services>(argc,
                                                                       argv);
}
