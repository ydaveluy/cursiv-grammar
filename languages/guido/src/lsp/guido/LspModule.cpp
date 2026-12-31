#include "guido/LspModule.hpp"

#include <memory>

#include "cursiv/services/LspLanguage.hpp"
#include "guido/CoreServices.hpp"
#include "guido/GuidoRenameProvider.hpp"

namespace guido {

void install_lsp_module(GuidoServices& services) {
  services.renameProvider = std::make_unique<GuidoRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<GuidoServices, GuidoSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace guido
