#include "teal/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "teal/CoreServices.hpp"

namespace teal {

void install_lsp_module(TealServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TealServices,
                                TealSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace teal
