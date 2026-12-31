#pragma once

#include <string_view>

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "gedcom/ast.hpp"

namespace gedcom {

// The tag of the record that the pointer of `tag` takes, empty for any record.
constexpr std::string_view recordTag(std::string_view tag) {
  if (tag == "FAMS" || tag == "FAMC") return "FAM";
  if (tag == "HUSB" || tag == "WIFE" || tag == "CHIL" || tag == "ALIA")
    return "INDI";
  if (tag == "SUBM" || tag == "ANCI" || tag == "DESI") return "SUBM";
  if (tag == "SOUR" || tag == "REPO" || tag == "NOTE" || tag == "OBJE" ||
      tag == "SUBN")
    return tag;
  return {};
}

// A file sees its own names only, each in the places that take its record.
class GedcomScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override {
    const auto wanted =
        recordTag(cursiv::ast_cast<ast::Line>(reference.container)->tag);
    return wanted.empty() ||
           cursiv::ast_cast<ast::Line>(target.node)->tag == wanted;
  }
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace gedcom
