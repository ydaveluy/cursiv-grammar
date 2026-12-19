// The clojure language server. The editor starts it and talks to it
// over standard input and output.

#include "clojure/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<clojure::ClojureSharedServices>(
      argc, argv, "clojure-lsp", &clojure::register_lsp_services);
}
