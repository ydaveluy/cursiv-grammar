#pragma once

#include <algorithm>
#include <string_view>

#include "flatbuffers/ast.hpp"

namespace flatbuffers {

// The namespace that `node` is written in: the last one before it.
inline std::string_view namespaceOf(const ast::Schema& schema,
                                    const cursiv::AstNode& node) {
  const auto after = std::ranges::upper_bound(
      schema.namespaces, node.cstNodeId, {},
      [](const ast::Namespace* space) { return space->cstNodeId; });
  return after == schema.namespaces.begin() ? std::string_view{}
                                            : (*(after - 1))->path;
}

// The namespace around `space`, empty around a single part.
inline std::string_view outerOf(std::string_view space) {
  const auto dot = space.rfind('.');
  return space.substr(0, dot == std::string_view::npos ? 0 : dot);
}

}  // namespace flatbuffers
