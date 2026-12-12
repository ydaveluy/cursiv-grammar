// The cookie language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "cookie/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      cookie::CookieSharedServices>(
      argc, argv, "cookie-lsp", &cookie::register_lsp_services);
}
