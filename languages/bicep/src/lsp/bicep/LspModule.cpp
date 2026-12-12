#include "bicep/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "bicep/CoreServices.hpp"

namespace bicep {

void install_lsp_module(BicepServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BicepServices,
                                BicepSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace bicep
