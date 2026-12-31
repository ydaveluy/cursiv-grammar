#pragma once

#include <variant>

#include "spass/ast.hpp"

namespace spass {

// What a term stands for: a formula or a sort, an argument of a predicate or
// of a function, or a label of a proof.
enum class Position { formula, argument, label };

inline Position positionOf(const ast::AppTerm& term) {
  if (const auto* outer = cursiv::ast_cast<ast::AppTerm>(term.parent))
    return outer->connective.empty() || outer->connective == "equal"
               ? Position::argument
               : Position::formula;
  if (const auto* step = cursiv::ast_cast<ast::Step>(term.parent)) {
    const auto* const result = std::get_if<ast::Term*>(&step->result);
    return result && *result == &term ? Position::formula : Position::label;
  }
  return cursiv::ast_cast<ast::ParentList>(term.parent) ||
                 cursiv::ast_cast<ast::AssocEntry>(term.parent)
             ? Position::label
             : Position::formula;
}

}  // namespace spass
