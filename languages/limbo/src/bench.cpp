// The limbo benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "limbo/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<limbo::LimboSharedServices,
                                    limbo::register_lsp_services>(argc, argv);
}
