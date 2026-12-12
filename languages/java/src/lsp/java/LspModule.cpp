#include "java/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "java/CoreServices.hpp"

namespace java {

void install_lsp_module(JavaServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<JavaServices,
                                JavaSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace java
