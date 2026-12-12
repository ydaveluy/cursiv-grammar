// The json language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "json/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      json::JsonSharedServices>(
      argc, argv, "json-lsp", &json::register_lsp_services);
}
