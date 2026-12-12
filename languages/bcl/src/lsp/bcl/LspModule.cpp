#include "bcl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "bcl/CoreServices.hpp"

namespace bcl {

void install_lsp_module(BclServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BclServices,
                                BclSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace bcl
