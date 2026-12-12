#include "stl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "stl/CoreServices.hpp"

namespace stl {

void install_lsp_module(StlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<StlServices,
                                StlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace stl
