#include "rpn/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "rpn/CoreServices.hpp"

namespace rpn {

void install_lsp_module(RpnServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RpnServices,
                                RpnSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace rpn
