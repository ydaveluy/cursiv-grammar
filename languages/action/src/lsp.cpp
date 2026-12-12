// The action language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "action/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      action::ActionSharedServices>(
      argc, argv, "action-lsp", &action::register_lsp_services);
}
