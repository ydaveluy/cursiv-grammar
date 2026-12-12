#include "peoplecode/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "peoplecode/CoreServices.hpp"

namespace peoplecode {

void install_lsp_module(PeoplecodeServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PeoplecodeServices,
                                PeoplecodeSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace peoplecode
