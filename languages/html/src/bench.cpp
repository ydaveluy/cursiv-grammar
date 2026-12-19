// The html benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "html/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<html::HtmlSharedServices,
                                    html::register_lsp_services>(argc, argv);
}
