// The cpp language server. The editor starts it and talks to it
// over standard input and output.

#include "cpp/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<cpp::CppSharedServices>(
      argc, argv, "cpp-lsp", &cpp::register_lsp_services);
}
