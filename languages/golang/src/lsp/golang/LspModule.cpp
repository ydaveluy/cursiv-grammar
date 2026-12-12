#include "golang/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "golang/CoreServices.hpp"

namespace golang {

void install_lsp_module(GolangServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<GolangServices,
                                GolangSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace golang
