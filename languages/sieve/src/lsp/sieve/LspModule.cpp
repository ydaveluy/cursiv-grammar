#include "sieve/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "sieve/CoreServices.hpp"

namespace sieve {

void install_lsp_module(SieveServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SieveServices,
                                SieveSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace sieve
