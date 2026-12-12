#include "moo/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "moo/CoreServices.hpp"

namespace moo {

void install_lsp_module(MooServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MooServices,
                                MooSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace moo
