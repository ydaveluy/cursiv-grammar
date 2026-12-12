#include "mckeemanform/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "mckeemanform/CoreServices.hpp"

namespace mckeemanform {

void install_lsp_module(MckeemanFormServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MckeemanFormServices,
                                MckeemanFormSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace mckeemanform
