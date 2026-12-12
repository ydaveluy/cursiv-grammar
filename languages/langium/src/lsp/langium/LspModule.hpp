#pragma once

#include "cursiv/services/SharedCoreServices.hpp"
#include "langium/LspServices.hpp"

namespace langium {

// Installs your own editor services, such as a formatter or a hover
// provider, over the defaults. Add yours in LspModule.cpp.
void install_lsp_module(LangiumServices& services);

// Adds this language to the workspace of the language server; `main` passes
// it to the server.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices);

}  // namespace langium
