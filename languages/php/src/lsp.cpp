// The php language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "php/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      php::PhpSharedServices>(
      argc, argv, "php-lsp", &php::register_lsp_services);
}
