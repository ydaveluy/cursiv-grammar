#include "rcs/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "rcs/CoreServices.hpp"

namespace rcs {

void install_lsp_module(RcsServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RcsServices,
                                RcsSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace rcs
