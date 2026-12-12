#include "stellaris/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "stellaris/CoreServices.hpp"

namespace stellaris {

void install_lsp_module(StellarisServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<StellarisServices,
                                StellarisSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace stellaris
