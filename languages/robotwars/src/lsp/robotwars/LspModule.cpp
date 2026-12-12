#include "robotwars/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "robotwars/CoreServices.hpp"

namespace robotwars {

void install_lsp_module(RobotwarsServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RobotwarsServices,
                                RobotwarsSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace robotwars
