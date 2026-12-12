#include "datalog/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "datalog/CoreServices.hpp"

namespace datalog {

void install_lsp_module(DatalogServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<DatalogServices,
                                DatalogSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace datalog
