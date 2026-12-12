// The scala language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "scala/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      scala::ScalaSharedServices>(
      argc, argv, "scala-lsp", &scala::register_lsp_services);
}
