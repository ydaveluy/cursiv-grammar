#include "mps/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "mps/CoreServices.hpp"

namespace mps {

void install_lsp_module(MpsServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MpsServices,
                                MpsSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace mps
