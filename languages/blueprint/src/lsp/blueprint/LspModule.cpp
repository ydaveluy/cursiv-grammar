#include "blueprint/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "blueprint/CoreServices.hpp"

namespace blueprint {

void install_lsp_module(BlueprintServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BlueprintServices,
                                BlueprintSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace blueprint
