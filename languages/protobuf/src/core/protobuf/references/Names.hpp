// How protoc writes and looks up the names of types.
#pragma once

#include <string>
#include <string_view>

#include "protobuf/ast.hpp"

namespace protobuf {

inline std::string_view packageOf(const ast::Document& node) {
  return node.packages.empty() ? std::string_view{}
                               : node.packages.front()->name;
}

// The package, then `node` and the nodes around it that are messages.
inline std::string scopeOf(const cursiv::AstNode* node,
                           std::string_view package) {
  std::string scope;
  for (; node != nullptr; node = node->parent)
    if (const auto* message = cursiv::ast_cast<ast::MessageDef>(node))
      scope.insert(0, message->name).insert(0, 1, '.');
  scope.insert(0, package);
  if (scope.starts_with('.')) scope.erase(0, 1);
  return scope;
}

// Tries `name` in `scope`, then in each scope around it. `found(full)` takes a
// full name and says whether it is what is wanted. The first scope that
// `declares` the first part of the name is the last one tried.
template <class Found, class Declares>
void resolveName(std::string scope, std::string_view name, Found found,
                 Declares declares) {
  if (name.starts_with('.')) {
    found(std::string(name.substr(1)));
    return;
  }
  const std::string_view first = name.substr(0, name.find('.'));
  for (;;) {
    const std::string prefix = scope.empty() ? scope : scope + '.';
    if (found(prefix + std::string(name)) ||
        declares(prefix + std::string(first)) || scope.empty())
      return;
    const auto dot = scope.rfind('.');
    scope.resize(dot == std::string::npos ? 0 : dot);
  }
}

}  // namespace protobuf
