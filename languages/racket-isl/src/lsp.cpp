// The racketisl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "racketisl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      racketisl::RacketIslSharedServices>(
      argc, argv, "racketisl-lsp", &racketisl::register_lsp_services);
}
