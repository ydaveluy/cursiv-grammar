#include "cookie/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "cookie/CoreServices.hpp"

namespace cookie {

void install_lsp_module(CookieServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CookieServices,
                                CookieSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace cookie
