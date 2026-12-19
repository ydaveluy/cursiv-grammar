// The cookie language server. The editor starts it and talks to it
// over standard input and output.

#include "cookie/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<cookie::CookieSharedServices>(
      argc, argv, "cookie-lsp", &cookie::register_lsp_services);
}
