// The fdo91 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "fdo91/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<fdo91::Fdo91SharedServices,
                                    fdo91::register_lsp_services>(argc, argv);
}
