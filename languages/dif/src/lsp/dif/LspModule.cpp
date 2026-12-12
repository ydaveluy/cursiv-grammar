#include "dif/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "dif/CoreServices.hpp"

namespace dif {

void install_lsp_module(DifServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<DifServices,
                                DifSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace dif
