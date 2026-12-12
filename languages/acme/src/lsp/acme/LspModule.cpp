#include "acme/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "acme/CoreServices.hpp"

namespace acme {

void install_lsp_module(AcmeServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AcmeServices,
                                AcmeSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace acme
