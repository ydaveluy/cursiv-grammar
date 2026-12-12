#include "plantuml/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "plantuml/CoreServices.hpp"

namespace plantuml {

void install_lsp_module(PlantUMLServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PlantUMLServices,
                                PlantUMLSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace plantuml
