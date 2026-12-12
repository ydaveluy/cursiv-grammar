#include "ply/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "ply/CoreServices.hpp"

namespace ply {

void install_lsp_module(PlyServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PlyServices,
                                PlySharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace ply
