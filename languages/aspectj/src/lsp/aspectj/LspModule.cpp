#include "aspectj/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "aspectj/CoreServices.hpp"

namespace aspectj {

void install_lsp_module(AspectjServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AspectjServices,
                                AspectjSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace aspectj
