#include "z/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "z/CoreServices.hpp"

namespace z {

void install_lsp_module(ZServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ZServices,
                                ZSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace z
