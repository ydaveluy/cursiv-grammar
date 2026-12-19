// The action benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "action/LspModule.hpp"
#include "cursiv/LanguageBench.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<action::ActionSharedServices,
                                    action::register_lsp_services>(argc, argv);
}
