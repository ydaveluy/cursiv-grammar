#include "javascript/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "javascript/CoreServices.hpp"

namespace javascript {

void install_lsp_module(JavaScriptServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<JavaScriptServices,
                                JavaScriptSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace javascript
