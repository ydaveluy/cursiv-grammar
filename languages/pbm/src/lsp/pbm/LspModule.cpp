#include "pbm/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "pbm/CoreServices.hpp"

namespace pbm {

void install_lsp_module(PbmServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PbmServices,
                                PbmSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace pbm
