// The tinyosnesc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "tinyosnesc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      tinyosnesc::TinyosNescSharedServices>(
      argc, argv, "tinyosnesc-lsp", &tinyosnesc::register_lsp_services);
}
