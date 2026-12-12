#include "sexpression/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "sexpression/CoreServices.hpp"

namespace sexpression {

void install_lsp_module(SexpressionServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SexpressionServices,
                                SexpressionSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace sexpression
