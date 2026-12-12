#include "miniscript/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "miniscript/CoreServices.hpp"

namespace miniscript {

void install_lsp_module(MiniscriptServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MiniscriptServices,
                                MiniscriptSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace miniscript
