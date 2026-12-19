#include "acme/validation/AcmeValidator.hpp"

#include <memory>
#include <string>
#include <unordered_set>

#include "acme/CoreServices.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"

namespace acme {

template <class T>
void AcmeValidator::checkModifiers(const T& declaration,
                                   cursiv::ValidationAcceptor& accept) const {
  std::unordered_set<std::string> seen;
  for (std::size_t i = 0; i < declaration.modifiers.size(); ++i) {
    std::string name(declaration.modifiers[i]);
    for (char& c : name)
      if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if (!seen.insert(name).second)
      accept.error(declaration, "Duplicate type modifier: " + name)
          .template property<&T::modifiers>(i);
  }
}

void register_validation_checks(AcmeCoreServices& services) {
  services.validator = std::make_unique<const AcmeValidator>(services);
  services.validationRegistry
      ->registerChecks<&AcmeValidator::checkModifiers<ast::PortTypeDecl>,
                       &AcmeValidator::checkModifiers<ast::RoleTypeDecl>,
                       &AcmeValidator::checkModifiers<ast::ComponentTypeDecl>,
                       &AcmeValidator::checkModifiers<ast::ConnectorTypeDecl>,
                       &AcmeValidator::checkModifiers<ast::ElementTypeDecl>,
                       &AcmeValidator::checkModifiers<ast::GroupTypeDecl>>(
          *services.validator);
}

}  // namespace acme
