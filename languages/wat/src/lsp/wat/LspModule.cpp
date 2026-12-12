#include "wat/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "wat/CoreServices.hpp"

namespace wat {

void install_lsp_module(WatServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<WatServices,
                                WatSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace wat
