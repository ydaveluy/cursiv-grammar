#include "graphemes/validation/GraphemesValidator.hpp"

#include <memory>

#include "graphemes/CoreServices.hpp"

namespace graphemes {

void register_validation_checks(GraphemesCoreServices& services) {
  services.validator = std::make_unique<const GraphemesValidator>(services);
}

}  // namespace graphemes
