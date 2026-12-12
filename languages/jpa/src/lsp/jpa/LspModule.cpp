#include "jpa/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "jpa/CoreServices.hpp"

namespace jpa {

void install_lsp_module(JpaServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<JpaServices,
                                JpaSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace jpa
