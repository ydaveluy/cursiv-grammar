#include "callable/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "callable/CoreServices.hpp"

namespace callable {

void install_lsp_module(CallableServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CallableServices,
                                CallableSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace callable
