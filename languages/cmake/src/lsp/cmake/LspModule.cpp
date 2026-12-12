#include "cmake/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "cmake/CoreServices.hpp"

namespace cmake {

void install_lsp_module(CmakeServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CmakeServices,
                                CmakeSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace cmake
