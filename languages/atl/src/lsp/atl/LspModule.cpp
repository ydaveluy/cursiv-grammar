#include "atl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "atl/CoreServices.hpp"

namespace atl {

void install_lsp_module(AtlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AtlServices,
                                AtlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace atl
