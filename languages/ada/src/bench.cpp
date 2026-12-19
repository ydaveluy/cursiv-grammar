// The ada benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "ada/LspModule.hpp"
#include "cursiv/LanguageBench.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<ada::AdaSharedServices,
                                    ada::register_lsp_services>(argc, argv);
}
