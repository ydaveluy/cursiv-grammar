#include "graphemes/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "graphemes/CoreServices.hpp"

namespace graphemes {

void install_lsp_module(GraphemesServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<GraphemesServices,
                                GraphemesSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace graphemes
