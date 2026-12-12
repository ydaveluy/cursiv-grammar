#include "idl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "idl/CoreServices.hpp"

namespace idl {

void install_lsp_module(IdlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<IdlServices,
                                IdlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace idl
