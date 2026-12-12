#include "eiffel/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "eiffel/CoreServices.hpp"

namespace eiffel {

void install_lsp_module(EiffelServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<EiffelServices,
                                EiffelSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace eiffel
