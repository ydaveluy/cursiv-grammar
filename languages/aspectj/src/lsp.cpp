// The aspectj language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "aspectj/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      aspectj::AspectjSharedServices>(
      argc, argv, "aspectj-lsp", &aspectj::register_lsp_services);
}
