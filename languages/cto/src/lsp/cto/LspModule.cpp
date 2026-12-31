#include "cto/LspModule.hpp"

#include <memory>

#include "cto/CoreServices.hpp"
#include "cto/CtoRenameProvider.hpp"
#include "cursiv/services/LspLanguage.hpp"

namespace cto {

void install_lsp_module(CtoServices& services) {
  services.renameProvider = std::make_unique<CtoRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CtoServices, CtoSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace cto
