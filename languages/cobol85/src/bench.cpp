// The cobol85 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cobol85/LspModule.hpp"
#include "cursiv/LanguageBench.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<cobol85::Cobol85SharedServices,
                                    cobol85::register_lsp_services>(argc, argv);
}
