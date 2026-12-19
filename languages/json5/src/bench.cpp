// The json5 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "json5/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<json5::Json5SharedServices,
                                    json5::register_lsp_services>(argc, argv);
}
