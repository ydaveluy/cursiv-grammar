#include "oncrpc/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "oncrpc/CoreServices.hpp"

namespace oncrpc {

void install_lsp_module(OncrpcServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<OncrpcServices,
                                OncrpcSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace oncrpc
