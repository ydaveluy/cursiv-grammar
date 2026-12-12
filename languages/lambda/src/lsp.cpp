// The lambda language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "lambda/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      lambda::LambdaSharedServices>(
      argc, argv, "lambda-lsp", &lambda::register_lsp_services);
}
