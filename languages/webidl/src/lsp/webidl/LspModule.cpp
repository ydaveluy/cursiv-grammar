#include "webidl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "webidl/CoreServices.hpp"

namespace webidl {

void install_lsp_module(WebidlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<WebidlServices,
                                WebidlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace webidl
