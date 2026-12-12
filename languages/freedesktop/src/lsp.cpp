// The desktopentry language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "desktopentry/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      desktopentry::DesktopEntrySharedServices>(
      argc, argv, "desktopentry-lsp", &desktopentry::register_lsp_services);
}
