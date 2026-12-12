#include "gml/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "gml/CoreServices.hpp"

namespace gml {

void install_lsp_module(GmlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<GmlServices,
                                GmlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace gml
