// Installs the services of the lucene language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "lucene/CoreServices.hpp"
#include "lucene/validation/LuceneValidator.hpp"
#include "lucene/generated/Lucene/Module.hpp"

namespace lucene {

void install_core_module(LuceneCoreServices& services) {
  lucene::generated::Lucene::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace lucene
