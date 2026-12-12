#include "typescript/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "typescript/CoreServices.hpp"

namespace typescript {

void install_lsp_module(TypeScriptServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TypeScriptServices,
                                TypeScriptSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace typescript
