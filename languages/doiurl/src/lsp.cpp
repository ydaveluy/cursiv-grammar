// The doiurl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "doiurl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      doiurl::DoiurlSharedServices>(
      argc, argv, "doiurl-lsp", &doiurl::register_lsp_services);
}
