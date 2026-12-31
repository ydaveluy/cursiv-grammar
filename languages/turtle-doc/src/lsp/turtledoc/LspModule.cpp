#include "turtledoc/LspModule.hpp"

#include <memory>

#include "cursiv/services/LspLanguage.hpp"
#include "turtledoc/CoreServices.hpp"
#include "turtledoc/TurtleDocRenameProvider.hpp"

namespace turtledoc {

void install_lsp_module(TurtleDocServices& services) {
  services.renameProvider = std::make_unique<TurtleDocRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TurtleDocServices, TurtleDocSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace turtledoc
