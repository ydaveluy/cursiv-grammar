#include "plantuml/validation/PlantUMLValidator.hpp"

#include <memory>

#include "plantuml/CoreServices.hpp"

namespace plantuml {

// No check is registered yet, but the slot and the container both exist so a
// future one has somewhere to land.
void register_validation_checks(PlantUMLCoreServices& services) {
  services.validator = std::make_unique<const PlantUMLValidator>(services);
}

}  // namespace plantuml
