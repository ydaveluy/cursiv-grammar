#include "apt/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "apt/CoreServices.hpp"

namespace apt {

void install_lsp_module(AptServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AptServices,
                                AptSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace apt
