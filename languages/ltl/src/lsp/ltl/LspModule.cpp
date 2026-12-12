#include "ltl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "ltl/CoreServices.hpp"

namespace ltl {

void install_lsp_module(LtlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LtlServices,
                                LtlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace ltl
