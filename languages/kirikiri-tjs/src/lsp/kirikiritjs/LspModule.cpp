#include "kirikiritjs/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "kirikiritjs/CoreServices.hpp"

namespace kirikiritjs {

void install_lsp_module(KirikiriTjsServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<KirikiriTjsServices,
                                KirikiriTjsSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace kirikiritjs
