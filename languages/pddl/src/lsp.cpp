// The pddl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "pddl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      pddl::PddlSharedServices>(
      argc, argv, "pddl-lsp", &pddl::register_lsp_services);
}
