#include "less/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "less/CoreServices.hpp"

namespace less {

void install_lsp_module(LessServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LessServices,
                                LessSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace less
