#pragma once

#include "cursiv/services/SharedCoreServices.hpp"
#include "json5/LspServices.hpp"

namespace json5 {

// Installs your own editor services, such as a formatter or a hover
// provider, over the defaults. Add yours in LspModule.cpp.
void install_lsp_module(Json5Services& services);

// Adds this language to the workspace of the language server; `main` passes
// it to the server.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices);

}  // namespace json5
