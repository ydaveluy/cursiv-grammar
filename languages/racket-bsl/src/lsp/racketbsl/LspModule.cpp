#include "racketbsl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "racketbsl/CoreServices.hpp"

namespace racketbsl {

void install_lsp_module(RacketBslServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RacketBslServices,
                                RacketBslSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace racketbsl
