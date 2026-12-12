#include "unrealangelscript/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "unrealangelscript/CoreServices.hpp"

namespace unrealangelscript {

void install_lsp_module(UnrealAngelscriptServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<UnrealAngelscriptServices,
                                UnrealAngelscriptSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace unrealangelscript
