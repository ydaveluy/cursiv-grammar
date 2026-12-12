#include "refal/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "refal/CoreServices.hpp"

namespace refal {

void install_lsp_module(RefalServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RefalServices,
                                RefalSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace refal
