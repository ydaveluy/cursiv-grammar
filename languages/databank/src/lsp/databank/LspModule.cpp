#include "databank/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "databank/CoreServices.hpp"

namespace databank {

void install_lsp_module(DatabankServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<DatabankServices,
                                DatabankSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace databank
