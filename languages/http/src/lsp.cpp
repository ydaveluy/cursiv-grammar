// The http language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "http/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      http::HttpSharedServices>(
      argc, argv, "http-lsp", &http::register_lsp_services);
}
