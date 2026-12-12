#include "joss/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "joss/CoreServices.hpp"

namespace joss {

void install_lsp_module(JossServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<JossServices,
                                JossSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace joss
