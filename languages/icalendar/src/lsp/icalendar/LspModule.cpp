#include "icalendar/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "icalendar/CoreServices.hpp"

namespace icalendar {

void install_lsp_module(IcalendarServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<IcalendarServices,
                                IcalendarSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace icalendar
