#include "tnt/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "tnt/CoreServices.hpp"

namespace tnt {

void install_lsp_module(TntServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TntServices,
                                TntSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace tnt
