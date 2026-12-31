#include "turtle/LspModule.hpp"

#include <memory>

#include "cursiv/services/LspLanguage.hpp"
#include "turtle/CoreServices.hpp"
#include "turtle/TurtleRenameProvider.hpp"

namespace turtle {

void install_lsp_module(TurtleServices& services) {
  services.renameProvider = std::make_unique<TurtleRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TurtleServices, TurtleSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace turtle
