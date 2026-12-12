#include "pest/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "pest/CoreServices.hpp"

namespace pest {

void install_lsp_module(PestServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PestServices,
                                PestSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace pest
