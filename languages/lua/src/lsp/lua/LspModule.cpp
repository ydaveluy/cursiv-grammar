#include "lua/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "lua/CoreServices.hpp"

namespace lua {

void install_lsp_module(LuaServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LuaServices,
                                LuaSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace lua
