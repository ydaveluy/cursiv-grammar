#include "bdf/LspModule.hpp"

#include "bdf/CoreServices.hpp"
#include "cursiv/services/LspLanguage.hpp"

namespace bdf {

void install_lsp_module(BdfServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BdfServices, BdfSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace bdf
