#include "pmmn/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "pmmn/CoreServices.hpp"

namespace pmmn {

void install_lsp_module(PmmnServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PmmnServices,
                                PmmnSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace pmmn
