#include "unrealangelscript/validation/UnrealAngelscriptValidator.hpp"

#include <memory>

#include "unrealangelscript/CoreServices.hpp"

namespace unrealangelscript {

void register_validation_checks(UnrealAngelscriptCoreServices& services) {
  services.validator =
      std::make_unique<const UnrealAngelscriptValidator>(services);
}

}  // namespace unrealangelscript
