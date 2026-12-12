#include "awk/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "awk/CoreServices.hpp"

namespace awk {

void install_lsp_module(AwkServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AwkServices,
                                AwkSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace awk
