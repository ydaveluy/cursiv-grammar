// The atl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "atl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      atl::AtlSharedServices>(
      argc, argv, "atl-lsp", &atl::register_lsp_services);
}
