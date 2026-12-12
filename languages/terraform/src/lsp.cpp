// The terraform language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "terraform/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      terraform::TerraformSharedServices>(
      argc, argv, "terraform-lsp", &terraform::register_lsp_services);
}
