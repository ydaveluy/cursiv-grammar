#include "pascal/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "pascal/CoreServices.hpp"

namespace pascal {

void install_lsp_module(PascalServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PascalServices,
                                PascalSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace pascal
