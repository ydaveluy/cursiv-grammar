// The dart2 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "dart2/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<dart2::Dart2SharedServices,
                                    dart2::register_lsp_services>(argc, argv);
}
