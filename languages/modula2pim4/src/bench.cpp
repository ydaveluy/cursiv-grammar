// The modula2pim4 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "modula2pim4/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<modula2pim4::Modula2pim4SharedServices,
                                    modula2pim4::register_lsp_services>(argc,
                                                                        argv);
}
