#include "json/validation/JsonValidator.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "json/CoreServices.hpp"

namespace json {

void JsonValidator::checkUniqueMemberNames(
    const ast::Object& object, cursiv::ValidationAcceptor& accept) const {
  if (object.members.size() < 2) return;
  std::unordered_map<std::string_view, const ast::Member*> names;
  names.reserve(object.members.size());
  for (const auto* member : object.members) {
    if (!member) continue;
    const auto [it, inserted] = names.try_emplace(member->name, member);
    if (inserted) continue;
    const std::string message = "Duplicate object key: " + member->name;
    if (const auto* first = std::exchange(it->second, nullptr))
      accept.warning(*first, message).property<&ast::Member::name>();
    accept.warning(*member, message).property<&ast::Member::name>();
  }
}

void register_validation_checks(JsonCoreServices& services) {
  using V = JsonValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerChecks<&V::checkUniqueMemberNames>(
      *services.validator);
}

}  // namespace json
