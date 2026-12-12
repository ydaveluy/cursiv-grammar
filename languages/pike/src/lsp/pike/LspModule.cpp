#include "pike/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "pike/CoreServices.hpp"

namespace pike {

void install_lsp_module(PikeServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PikeServices,
                                PikeSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace pike
