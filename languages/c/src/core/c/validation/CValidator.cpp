#include "c/validation/CValidator.hpp"

#include <memory>
#include <string_view>

#include "c/CoreServices.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"

namespace c {

void CValidator::checkEnumBase(const ast::EnumType& type,
                               cursiv::ValidationAcceptor& accept) const {
  if (type.underlying && !type.hasUnderlyingColon)
    accept.error(type, "Expected ':' before the underlying enum type")
        .property<&ast::EnumType::underlying>();
}

namespace {

enum class Position { First, Element, Pointee };

struct SuffixContext {
  const cursiv::AstNode* owner;
  Position position;
};

// Parentheses are transparent until a pointer or a suffix binds the name.
SuffixContext context(const ast::Suffix& suffix) {
  const auto* decl = cursiv::ast_cast<ast::Declarator>(suffix.parent);
  if (!decl || decl->suffixes.empty()) return {};
  const auto* inner = decl->nested;
  while (inner && inner->pointers.empty() && inner->suffixes.empty())
    inner = inner->nested;
  auto position = Position::First;
  if (decl->suffixes.front() != &suffix || (inner && inner->pointers.empty()))
    position = Position::Element;
  else if (inner)
    position = Position::Pointee;
  while (const auto* parent = cursiv::ast_cast<ast::Declarator>(decl->parent))
    decl = parent;
  return {decl->parent, position};
}

// Directives are in the gaps. Comments and string literals are leaves.
struct ConditionalGroups {
  const cursiv::Cst& cst;
  cursiv::NodeId leaf = 0;
  cursiv::TextOffset offset = 0;
  unsigned depth = 0;

  void read(std::string_view gap) {
    constexpr std::string_view identifier =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789";
    bool continued = false;
    while (!gap.empty()) {
      const auto end = gap.find('\n');
      const auto line = gap.substr(0, end);
      const auto start = line.find_first_not_of(" \t\r\v\f#%:");
      if (!continued && start != line.npos) {
        const auto text = line.substr(start);
        const auto word = text.substr(0, text.find_first_not_of(identifier));
        if (word == "if" || word == "ifdef" || word == "ifndef")
          ++depth;
        else if (word == "endif" && depth)
          --depth;
      }
      if (end == gap.npos) break;
      continued = line.ends_with('\\') || line.ends_with("\\\r");
      gap.remove_prefix(end + 1);
    }
  }

  // Validation visits nodes in closing order. Read the gaps once, on demand.
  bool contains(cursiv::NodeId id) {
    while (leaf < id && leaf < cst.size()) {
      const auto& token = cst[leaf];
      if (offset < token.begin)
        read(cst.text().substr(offset, token.begin - offset));
      offset = token.end;
      leaf = cst.nextLeaf(leaf);
    }
    return depth != 0;
  }
};

void checkArray(const ast::ArraySuffix& array, ConditionalGroups& groups,
                cursiv::ValidationAcceptor& accept) {
  const bool qualified = array.isStatic || !array.qualifiers.empty();
  if (!qualified && !array.isStar && array.size) return;
  const auto [owner, position] = context(array);
  if (!owner) return;
  // The parser keeps both branches of a conditional directive.
  const auto report = [&](std::string_view message, std::string_view code) {
    const auto severity = groups.contains(array.cstNodeId)
                              ? cursiv::DiagnosticSeverity::Warning
                              : cursiv::DiagnosticSeverity::Error;
    return accept.diagnostic(array, severity, message, code);
  };
  if (!array.size && !array.isStar && position == Position::Element) {
    report("An array element needs a complete type.", "c.array-bound");
    return;
  }
  if (!qualified && !array.isStar) return;
  if (array.isStatic && array.isStar) {
    report("Static requires a size expression.", "c.array-static");
    return;
  }
  if (qualified && position != Position::First) {
    report("Only the outermost parameter array may be qualified.",
           "c.array-qualifier");
    return;
  }
  const auto* type = cursiv::ast_cast<ast::TypeName>(owner);
  const auto* function =
      type ? cursiv::ast_cast<ast::FunctionSuffix>(type->parent) : nullptr;
  const auto* item = cursiv::ast_cast<ast::InitDeclarator>(owner);
  const bool oldStyle =
      item && item->parent &&
      cursiv::ast_cast<ast::FunctionDef>(item->parent->parent);
  if (!function && !oldStyle) {
    report("Array modifiers require a function parameter.",
           "c.array-qualifier");
    return;
  }
  if (array.isStar) {
    const auto fn = function ? context(*function) : SuffixContext{};
    if (oldStyle || (fn.position == Position::First &&
                     cursiv::ast_cast<ast::FunctionDef>(fn.owner)))
      report("An unspecified array bound needs a prototype.", "c.array-bound");
  }
  if (array.isStatic && array.qualifiers.size() > 1) {
    const auto pos = accept.propertySpan(array, "isStatic", 0);
    if (pos &&
        accept.spanOfName(array.qualifiers.front(), array).end <= pos->begin &&
        pos->end <= accept.spanOfName(array.qualifiers.back(), array).begin)
      report("Static must precede or follow all array qualifiers.",
             "c.array-static")
          .property<&ast::ArraySuffix::isStatic>();
  }
}

}  // namespace

void CValidator::checkDocument(const cursiv::Document& document,
                               cursiv::ValidationAcceptor& accept,
                               const cursiv::CancellationToken& token) const {
  ConditionalGroups groups{document.parseResult.cst()};
  for (const auto* node : document.parseResult.nodes()) {
    cursiv::throwIfCancelled(token);
    if (node->type == &cursiv::kAstTypeTag<ast::Specifiers>)
      checkInference(*static_cast<const ast::Specifiers*>(node), accept);
    else if (node->type == &cursiv::kAstTypeTag<ast::EnumType>)
      checkEnumBase(*static_cast<const ast::EnumType*>(node), accept);
    else if (node->type == &cursiv::kAstTypeTag<ast::ArraySuffix>)
      checkArray(*static_cast<const ast::ArraySuffix*>(node), groups, accept);
  }
}

void CValidator::checkInference(const ast::Specifiers& node,
                                cursiv::ValidationAcceptor& accept) const {
  if (!node.inferred) return;
  const auto* declaration = cursiv::ast_cast<ast::Declaration>(node.parent);
  if (!declaration || declaration->declarators.size() != 1) {
    accept.error(node,
                 "C23 type inference needs one initialized object declaration.",
                 "c.inference");
    return;
  }
  const auto* item = declaration->declarators[0];
  const auto* declarator = item ? item->declarator : nullptr;
  if (!declarator || declarator->name.empty() || declarator->nested ||
      !declarator->pointers.empty() || !declarator->suffixes.empty() ||
      !cursiv::ast_cast<ast::ExprInit>(item->init))
    accept.error(
        *declaration,
        "An inferred object needs a plain name and an expression initializer.",
        "c.inference");
}

void register_validation_checks(CCoreServices& services) {
  using V = CValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerAfterDocument(
      [validator = services.validator.get()](const auto& document,
                                             auto& accept, const auto& token) {
        validator->checkDocument(document, accept, token);
      });
}

}  // namespace c
