#include "focal/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "focal/CoreServices.hpp"

namespace focal {

void install_lsp_module(FocalServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<FocalServices,
                                FocalSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace focal
