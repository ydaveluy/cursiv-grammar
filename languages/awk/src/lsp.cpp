// The awk language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "awk/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      awk::AwkSharedServices>(
      argc, argv, "awk-lsp", &awk::register_lsp_services);
}
