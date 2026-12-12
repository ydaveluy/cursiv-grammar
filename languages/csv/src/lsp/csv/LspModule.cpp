#include "csv/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "csv/CoreServices.hpp"

namespace csv {

void install_lsp_module(CsvServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CsvServices,
                                CsvSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace csv
