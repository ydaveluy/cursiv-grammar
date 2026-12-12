// The mdx language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "mdx/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      mdx::MdxSharedServices>(
      argc, argv, "mdx-lsp", &mdx::register_lsp_services);
}
