#include "propcalc/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "propcalc/CoreServices.hpp"

namespace propcalc {

void install_lsp_module(PropcalcServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PropcalcServices,
                                PropcalcSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace propcalc
