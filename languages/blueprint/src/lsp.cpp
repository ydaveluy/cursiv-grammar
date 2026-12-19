// The blueprint language server. The editor starts it and talks to it
// over standard input and output.

#include "blueprint/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<blueprint::BlueprintSharedServices>(
      argc, argv, "blueprint-lsp", &blueprint::register_lsp_services);
}
