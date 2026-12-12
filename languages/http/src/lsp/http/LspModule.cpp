#include "http/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "http/CoreServices.hpp"

namespace http {

void install_lsp_module(HttpServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<HttpServices,
                                HttpSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace http
