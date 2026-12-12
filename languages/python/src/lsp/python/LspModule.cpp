#include "python/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "python/CoreServices.hpp"

namespace python {

void install_lsp_module(PythonServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PythonServices,
                                PythonSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace python
