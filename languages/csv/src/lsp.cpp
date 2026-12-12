// The csv language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "csv/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      csv::CsvSharedServices>(
      argc, argv, "csv-lsp", &csv::register_lsp_services);
}
