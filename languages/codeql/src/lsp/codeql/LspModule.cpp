#include "codeql/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "codeql/CoreServices.hpp"

namespace codeql {

void install_lsp_module(CodeqlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CodeqlServices,
                                CodeqlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace codeql
