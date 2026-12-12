#include "ruleworks/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "ruleworks/CoreServices.hpp"

namespace ruleworks {

void install_lsp_module(RuleworksServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RuleworksServices,
                                RuleworksSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace ruleworks
