#include "velocity/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "velocity/CoreServices.hpp"

namespace velocity {

void install_lsp_module(VelocityServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<VelocityServices,
                                VelocitySharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace velocity
