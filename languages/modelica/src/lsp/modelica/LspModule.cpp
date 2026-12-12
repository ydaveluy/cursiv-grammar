#include "modelica/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "modelica/CoreServices.hpp"

namespace modelica {

void install_lsp_module(ModelicaServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ModelicaServices,
                                ModelicaSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace modelica
