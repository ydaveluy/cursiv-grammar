#include "muparser/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "muparser/CoreServices.hpp"

namespace muparser {

void install_lsp_module(MuparserServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MuparserServices,
                                MuparserSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace muparser
