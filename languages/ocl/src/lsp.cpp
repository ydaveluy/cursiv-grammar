// The ocl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "ocl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      ocl::OclSharedServices>(
      argc, argv, "ocl-lsp", &ocl::register_lsp_services);
}
