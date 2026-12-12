#include "properties/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "properties/CoreServices.hpp"

namespace properties {

void install_lsp_module(PropertiesServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PropertiesServices,
                                PropertiesSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace properties
