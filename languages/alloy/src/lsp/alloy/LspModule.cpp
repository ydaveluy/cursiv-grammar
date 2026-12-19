#include "alloy/LspModule.hpp"

#include "alloy/CoreServices.hpp"
#include "cursiv/services/LspLanguage.hpp"

namespace alloy {

void install_lsp_module(AlloyServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AlloyServices, AlloySharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace alloy
