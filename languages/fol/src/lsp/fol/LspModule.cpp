#include "fol/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "fol/CoreServices.hpp"

namespace fol {

void install_lsp_module(FolServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<FolServices,
                                FolSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace fol
