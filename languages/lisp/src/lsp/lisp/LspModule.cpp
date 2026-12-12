#include "lisp/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "lisp/CoreServices.hpp"

namespace lisp {

void install_lsp_module(LispServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LispServices,
                                LispSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace lisp
