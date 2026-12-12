// The csharp benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "csharp/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<
      csharp::CSharpSharedServices,
      csharp::register_lsp_services>(argc, argv);
}
