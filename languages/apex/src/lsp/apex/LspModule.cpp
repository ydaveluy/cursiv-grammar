#include "apex/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "apex/CoreServices.hpp"

namespace apex {

void install_lsp_module(ApexServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ApexServices,
                                ApexSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace apex
