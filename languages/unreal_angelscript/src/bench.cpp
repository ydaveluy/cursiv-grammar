// The unrealangelscript benchmark: it times parsing, document builds and editor
// features on the given files. Run it with `--help` to list the options.

#include "cursiv/LanguageBench.hpp"
#include "unrealangelscript/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::bench::runLanguage<
      unrealangelscript::UnrealAngelscriptSharedServices,
      unrealangelscript::register_lsp_services>(argc, argv);
}
