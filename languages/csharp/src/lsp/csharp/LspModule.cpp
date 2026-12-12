#include "csharp/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "csharp/CoreServices.hpp"

namespace csharp {

void install_lsp_module(CSharpServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CSharpServices,
                                CSharpSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace csharp
