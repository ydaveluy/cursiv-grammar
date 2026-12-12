#include "informix/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "informix/CoreServices.hpp"

namespace informix {

void install_lsp_module(InformixServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<InformixServices,
                                InformixSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace informix
