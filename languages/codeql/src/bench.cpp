// The codeql benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "codeql/LspModule.hpp"
#include "cursiv/LanguageBench.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<codeql::CodeqlSharedServices,
                                    codeql::register_lsp_services>(argc, argv);
}
