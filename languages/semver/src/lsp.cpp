// The semver language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "semver/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      semver::SemverSharedServices>(
      argc, argv, "semver-lsp", &semver::register_lsp_services);
}
