#include "squirrel/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "squirrel/CoreServices.hpp"

namespace squirrel {

void install_lsp_module(SquirrelServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SquirrelServices,
                                SquirrelSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace squirrel
