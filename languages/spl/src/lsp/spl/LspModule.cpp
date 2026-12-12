#include "spl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "spl/CoreServices.hpp"

namespace spl {

void install_lsp_module(SplServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SplServices,
                                SplSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace spl
