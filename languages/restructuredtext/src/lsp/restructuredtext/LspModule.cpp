#include "restructuredtext/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "restructuredtext/CoreServices.hpp"

namespace restructuredtext {

void install_lsp_module(RestructuredtextServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RestructuredtextServices,
                                RestructuredtextSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace restructuredtext
