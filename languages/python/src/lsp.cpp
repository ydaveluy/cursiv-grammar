// The python language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "python/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      python::PythonSharedServices>(
      argc, argv, "python-lsp", &python::register_lsp_services);
}
