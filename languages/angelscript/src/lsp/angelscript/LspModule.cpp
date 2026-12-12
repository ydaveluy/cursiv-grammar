#include "angelscript/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "angelscript/CoreServices.hpp"

namespace angelscript {

void install_lsp_module(AngelscriptServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AngelscriptServices,
                                AngelscriptSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace angelscript
