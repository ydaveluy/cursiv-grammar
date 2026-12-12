#include "pii/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "pii/CoreServices.hpp"

namespace pii {

void install_lsp_module(PiiServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PiiServices,
                                PiiSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace pii
