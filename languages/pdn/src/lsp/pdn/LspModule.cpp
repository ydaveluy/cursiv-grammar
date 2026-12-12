#include "pdn/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "pdn/CoreServices.hpp"

namespace pdn {

void install_lsp_module(PdnServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PdnServices,
                                PdnSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace pdn
