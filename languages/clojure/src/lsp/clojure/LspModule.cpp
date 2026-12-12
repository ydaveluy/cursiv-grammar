#include "clojure/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "clojure/CoreServices.hpp"

namespace clojure {

void install_lsp_module(ClojureServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ClojureServices,
                                ClojureSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace clojure
