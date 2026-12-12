// The racketbsl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "racketbsl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      racketbsl::RacketBslSharedServices>(
      argc, argv, "racketbsl-lsp", &racketbsl::register_lsp_services);
}
