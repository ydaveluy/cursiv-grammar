// The callable language server. The editor starts it and talks to it
// over standard input and output.

#include "callable/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<callable::CallableSharedServices>(
      argc, argv, "callable-lsp", &callable::register_lsp_services);
}
