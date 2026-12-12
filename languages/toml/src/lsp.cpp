// The toml language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "toml/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      toml::TomlSharedServices>(
      argc, argv, "toml-lsp", &toml::register_lsp_services);
}
