#include "itn/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "itn/CoreServices.hpp"

namespace itn {

void install_lsp_module(ItnServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ItnServices,
                                ItnSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace itn
