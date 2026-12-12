#include "orwell/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "orwell/CoreServices.hpp"

namespace orwell {

void install_lsp_module(OrwellServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<OrwellServices,
                                OrwellSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace orwell
