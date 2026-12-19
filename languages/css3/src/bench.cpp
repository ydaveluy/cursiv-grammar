// The css3 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "css3/LspModule.hpp"
#include "cursiv/LanguageBench.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<css3::Css3SharedServices,
                                    css3::register_lsp_services>(argc, argv);
}
