#include "logo/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "logo/CoreServices.hpp"

namespace logo {

void install_lsp_module(LogoServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LogoServices,
                                LogoSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace logo
