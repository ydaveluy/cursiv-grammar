#include "cayenne/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "cayenne/CoreServices.hpp"

namespace cayenne {

void install_lsp_module(CayenneServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CayenneServices,
                                CayenneSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace cayenne
