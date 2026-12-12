#include "useragent/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "useragent/CoreServices.hpp"

namespace useragent {

void install_lsp_module(UseragentServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<UseragentServices,
                                UseragentSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace useragent
