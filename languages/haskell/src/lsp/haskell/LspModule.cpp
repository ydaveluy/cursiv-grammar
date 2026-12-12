#include "haskell/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "haskell/CoreServices.hpp"

namespace haskell {

void install_lsp_module(HaskellServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<HaskellServices,
                                HaskellSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace haskell
