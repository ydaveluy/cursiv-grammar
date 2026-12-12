#include "clif/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "clif/CoreServices.hpp"

namespace clif {

void install_lsp_module(ClifServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ClifServices,
                                ClifSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace clif
