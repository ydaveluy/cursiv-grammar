#include "url/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "url/CoreServices.hpp"

namespace url {

void install_lsp_module(UrlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<UrlServices,
                                UrlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace url
