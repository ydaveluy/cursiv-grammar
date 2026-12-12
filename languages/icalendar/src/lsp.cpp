// The icalendar language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "icalendar/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      icalendar::IcalendarSharedServices>(
      argc, argv, "icalendar-lsp", &icalendar::register_lsp_services);
}
