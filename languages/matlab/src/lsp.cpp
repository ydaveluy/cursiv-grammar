// The matlab language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "matlab/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      matlab::MatlabSharedServices>(
      argc, argv, "matlab-lsp", &matlab::register_lsp_services);
}
