// The cpp language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "cpp/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      cpp::CppSharedServices>(
      argc, argv, "cpp-lsp", &cpp::register_lsp_services);
}
