#include "gdscript/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "gdscript/CoreServices.hpp"

namespace gdscript {

void install_lsp_module(GdscriptServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<GdscriptServices,
                                GdscriptSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace gdscript
