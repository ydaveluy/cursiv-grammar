// The objc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "objc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      objc::ObjcSharedServices>(
      argc, argv, "objc-lsp", &objc::register_lsp_services);
}
