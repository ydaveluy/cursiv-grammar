#include "metamath/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "metamath/CoreServices.hpp"

namespace metamath {

void install_lsp_module(MetamathServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MetamathServices,
                                MetamathSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace metamath
