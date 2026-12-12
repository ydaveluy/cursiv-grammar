#include "vba/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "vba/CoreServices.hpp"

namespace vba {

void install_lsp_module(VbaServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<VbaServices,
                                VbaSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace vba
