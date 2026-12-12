// The mckeemanform language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "mckeemanform/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      mckeemanform::MckeemanFormSharedServices>(
      argc, argv, "mckeemanform-lsp", &mckeemanform::register_lsp_services);
}
