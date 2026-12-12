#include "molecule/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "molecule/CoreServices.hpp"

namespace molecule {

void install_lsp_module(MoleculeServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MoleculeServices,
                                MoleculeSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace molecule
