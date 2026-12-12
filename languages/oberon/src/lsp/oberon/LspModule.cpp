#include "oberon/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "oberon/CoreServices.hpp"

namespace oberon {

void install_lsp_module(OberonServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<OberonServices,
                                OberonSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace oberon
