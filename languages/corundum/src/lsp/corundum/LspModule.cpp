#include "corundum/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "corundum/CoreServices.hpp"

namespace corundum {

void install_lsp_module(CorundumServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CorundumServices,
                                CorundumSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace corundum
