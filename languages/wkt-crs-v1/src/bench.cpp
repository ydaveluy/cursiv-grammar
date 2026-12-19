// The wktcrsv1 benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "wktcrsv1/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<wktcrsv1::WktCrsV1SharedServices,
                                    wktcrsv1::register_lsp_services>(argc,
                                                                     argv);
}
