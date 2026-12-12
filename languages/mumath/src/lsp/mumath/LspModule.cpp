#include "mumath/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "mumath/CoreServices.hpp"

namespace mumath {

void install_lsp_module(MumathServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MumathServices,
                                MumathSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace mumath
