#include "pegen/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "pegen/CoreServices.hpp"

namespace pegen {

void install_lsp_module(PegenServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PegenServices,
                                PegenSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace pegen
