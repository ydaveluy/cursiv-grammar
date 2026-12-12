#include "powerbuilder/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "powerbuilder/CoreServices.hpp"

namespace powerbuilder {

void install_lsp_module(PowerbuilderServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PowerbuilderServices,
                                PowerbuilderSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace powerbuilder
