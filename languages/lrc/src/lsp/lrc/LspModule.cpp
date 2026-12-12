#include "lrc/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "lrc/CoreServices.hpp"

namespace lrc {

void install_lsp_module(LrcServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LrcServices,
                                LrcSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace lrc
