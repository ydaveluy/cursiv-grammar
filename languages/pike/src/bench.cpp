// The pike benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "pike/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<pike::PikeSharedServices,
                                    pike::register_lsp_services>(argc, argv);
}
