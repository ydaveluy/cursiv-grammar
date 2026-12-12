#include "mumps/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "mumps/CoreServices.hpp"

namespace mumps {

void install_lsp_module(MumpsServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MumpsServices,
                                MumpsSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace mumps
