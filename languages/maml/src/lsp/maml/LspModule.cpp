#include "maml/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "maml/CoreServices.hpp"

namespace maml {

void install_lsp_module(MamlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MamlServices,
                                MamlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace maml
