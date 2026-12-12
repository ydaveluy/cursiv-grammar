#include "bdf/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "bdf/CoreServices.hpp"

namespace bdf {

void install_lsp_module(BdfServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BdfServices,
                                BdfSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace bdf
