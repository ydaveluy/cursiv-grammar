// The tinyosnesc benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "tinyosnesc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<tinyosnesc::TinyosNescSharedServices,
                                    tinyosnesc::register_lsp_services>(argc,
                                                                       argv);
}
