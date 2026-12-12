#include "parkingsign/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "parkingsign/CoreServices.hpp"

namespace parkingsign {

void install_lsp_module(ParkingsignServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ParkingsignServices,
                                ParkingsignSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace parkingsign
