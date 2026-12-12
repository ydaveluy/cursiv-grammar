#include "fusiontables/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "fusiontables/CoreServices.hpp"

namespace fusiontables {

void install_lsp_module(FusionTablesServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<FusionTablesServices,
                                FusionTablesSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace fusiontables
