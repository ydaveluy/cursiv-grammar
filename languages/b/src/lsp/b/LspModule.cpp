#include "b/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "b/CoreServices.hpp"

namespace b {

void install_lsp_module(BServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BServices,
                                BSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace b
