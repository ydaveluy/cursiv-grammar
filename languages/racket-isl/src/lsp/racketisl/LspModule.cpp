#include "racketisl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "racketisl/CoreServices.hpp"

namespace racketisl {

void install_lsp_module(RacketIslServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RacketIslServices,
                                RacketIslSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace racketisl
