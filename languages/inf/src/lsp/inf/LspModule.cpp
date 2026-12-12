#include "inf/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "inf/CoreServices.hpp"

namespace inf {

void install_lsp_module(InfServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<InfServices,
                                InfSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace inf
