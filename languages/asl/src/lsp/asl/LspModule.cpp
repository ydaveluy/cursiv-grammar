#include "asl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "asl/CoreServices.hpp"

namespace asl {

void install_lsp_module(AslServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AslServices,
                                AslSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace asl
