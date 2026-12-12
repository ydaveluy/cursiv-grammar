#include "newick/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "newick/CoreServices.hpp"

namespace newick {

void install_lsp_module(NewickServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<NewickServices,
                                NewickSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace newick
