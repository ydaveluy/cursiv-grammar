#include "snobol/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "snobol/CoreServices.hpp"

namespace snobol {

void install_lsp_module(SnobolServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SnobolServices,
                                SnobolSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace snobol
