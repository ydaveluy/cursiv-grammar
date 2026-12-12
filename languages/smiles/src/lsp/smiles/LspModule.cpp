#include "smiles/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "smiles/CoreServices.hpp"

namespace smiles {

void install_lsp_module(SmilesServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SmilesServices,
                                SmilesSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace smiles
