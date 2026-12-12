#include "kotlin/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "kotlin/CoreServices.hpp"

namespace kotlin {

void install_lsp_module(KotlinServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<KotlinServices,
                                KotlinSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace kotlin
