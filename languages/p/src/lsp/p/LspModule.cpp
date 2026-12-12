#include "p/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "p/CoreServices.hpp"

namespace p {

void install_lsp_module(PServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PServices,
                                PSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace p
