#include "xpath/validation/XpathValidator.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_set>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "xpath/CoreServices.hpp"
namespace xpath {
namespace {
// Collapse whitespace in the URI. An empty URI denotes no namespace.
std::string parameterName(std::string_view name) {
  if (!name.starts_with("Q{")) return std::string(name);
  const auto close = name.find('}');
  const auto uri = name.substr(2, close - 2);
  const auto local = name.substr(close + 1);
  constexpr std::string_view space = " \t\n\r";
  auto first = uri.find_first_not_of(space);
  if (first == uri.npos) return std::string(local);
  std::string result = "Q{";
  while (first != uri.npos) {
    const auto end = uri.find_first_of(space, first);
    result.append(uri.substr(first, end - first));
    if (end == uri.npos) break;
    first = uri.find_first_not_of(space, end);
    if (first != uri.npos) result += ' ';
  }
  result += '}';
  result.append(local);
  return result;
}

bool reserved(std::string_view name) {
  constexpr std::string_view names[] = {"array",
                                        "attribute",
                                        "comment",
                                        "document-node",
                                        "element",
                                        "empty-sequence",
                                        "function",
                                        "if",
                                        "item",
                                        "map",
                                        "namespace-node",
                                        "node",
                                        "processing-instruction",
                                        "schema-attribute",
                                        "schema-element",
                                        "switch",
                                        "text",
                                        "typeswitch"};
  for (auto word : names)
    if (name == word) return true;
  return false;
}
}  // namespace
void XpathValidator::checkFunction(const ast::InlineFunctionExpr& f,
                                   cursiv::ValidationAcceptor& a) const {
  if (f.params.size() < 2) return;
  std::unordered_set<std::string> names;
  for (const auto* p : f.params)
    if (!names.insert(parameterName(p->name)).second)
      a.error(*p, "An inline function cannot declare the same parameter twice.")
          .property<&ast::Param::name>()
          .code("xpath.duplicate-parameter");
}
void XpathValidator::checkCall(const ast::CallExpr& f,
                               cursiv::ValidationAcceptor& a) const {
  if (reserved(f.name))
    a.error(f, "This unprefixed name is reserved and cannot name a function.")
        .property<&ast::CallExpr::name>()
        .code("xpath.reserved-function");
}
void XpathValidator::checkReference(const ast::NamedFunctionRef& f,
                                    cursiv::ValidationAcceptor& a) const {
  if (reserved(f.name))
    a.error(f, "This unprefixed name is reserved and cannot name a function.")
        .property<&ast::NamedFunctionRef::name>()
        .code("xpath.reserved-function");
}
void register_validation_checks(XpathCoreServices& services) {
  using V = XpathValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry
      ->registerChecks<&V::checkFunction, &V::checkCall, &V::checkReference>(
          *services.validator);
}
}  // namespace xpath
