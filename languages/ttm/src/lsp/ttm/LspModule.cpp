#include "ttm/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "ttm/CoreServices.hpp"

namespace ttm {

void install_lsp_module(TtmServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TtmServices,
                                TtmSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace ttm
