#include "provn/LspModule.hpp"

#include <memory>

#include "cursiv/services/LspLanguage.hpp"
#include "provn/CoreServices.hpp"
#include "provn/ProvNRenameProvider.hpp"

namespace provn {

void install_lsp_module(ProvNServices& services) {
  services.renameProvider = std::make_unique<ProvNRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ProvNServices, ProvNSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace provn
