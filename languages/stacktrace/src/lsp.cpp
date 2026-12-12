// The stacktrace language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "stacktrace/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      stacktrace::StacktraceSharedServices>(
      argc, argv, "stacktrace-lsp", &stacktrace::register_lsp_services);
}
