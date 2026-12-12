#include "infosapient/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "infosapient/CoreServices.hpp"

namespace infosapient {

void install_lsp_module(InfosapientServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<InfosapientServices,
                                InfosapientSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace infosapient
