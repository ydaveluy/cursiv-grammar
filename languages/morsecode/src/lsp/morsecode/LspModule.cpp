#include "morsecode/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "morsecode/CoreServices.hpp"

namespace morsecode {

void install_lsp_module(MorsecodeServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MorsecodeServices,
                                MorsecodeSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace morsecode
