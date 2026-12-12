#include "prolog/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "prolog/CoreServices.hpp"

namespace prolog {

void install_lsp_module(PrologServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PrologServices,
                                PrologSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace prolog
