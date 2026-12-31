#include "metamath/validation/MetamathValidator.hpp"

#include <algorithm>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"
#include "metamath/CoreServices.hpp"

namespace metamath {
namespace {
constexpr auto kProofLabel =
    "A proof label must contain letters, digits, '.', '_' or '-'";
bool known(const auto& items) {
  for (const auto& item : items)
    if (std::holds_alternative<ast::IncludeStmt*>(item)) return false;
  return true;
}
bool whitespace(unsigned char c) {
  return c == ' ' || (c >= '\t' && c <= '\r');
}
}  // namespace

bool validLabel(std::string_view label) {
  if (label.empty()) return false;
  for (char c : label)
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
          (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
      return false;
  return true;
}

void MetamathValidator::checkDatabase(
    const ast::Database& node, cursiv::ValidationAcceptor& accept) const {
  const auto* document = node.getDocument();
  if (!document) return;
  const auto text = document->textDocument().getText();
  std::vector<cursiv::TextRange> filenames;
  if (text.find("$[") != text.npos)
    for (auto child : document->parseResult.nodes())
      if (auto include = cursiv::ast_cast<ast::IncludeStmt>(child))
        if (auto range = accept.propertySpan(*include, "filename", 0))
          filenames.push_back(*range);
  std::unordered_set<std::string_view> labels;
  struct Scope {
    const ast::ScopeOpen* open;
    std::vector<std::string_view> variables;
  };
  // Only a variable can be redeclared after its block ends.
  std::unordered_map<std::string_view, bool> active;
  std::vector<Scope> scopes;
  const cursiv::AstNode* previous = nullptr;
  for (const auto& statement : node.stmts) {
    std::visit(
        [&](const cursiv::AstNode* child) {
          if (auto labeled = cursiv::ast_cast<ast::LabeledStatement>(child)) {
            if (labeled->name.empty()
                && !cursiv::ast_cast<ast::IncludeStmt>(previous))
              accept
                  .error(*labeled, "This statement needs a label",
                         "metamath.label")
                  .property<&ast::LabeledStatement::name>();
            else if (!labeled->name.empty()
                     && !labels.insert(labeled->name).second)
              accept
                  .error(*labeled, "This label is already declared",
                         "metamath.duplicate-label")
                  .property<&ast::LabeledStatement::name>();
          }
          if (filenames.empty()) {
            if (auto open = cursiv::ast_cast<ast::ScopeOpen>(child)) {
              scopes.push_back({open, {}});
            } else if (auto close = cursiv::ast_cast<ast::ScopeClose>(child)) {
              if (scopes.empty())
                accept.error(*close, "This scope has no opening marker",
                             "metamath.scope-close");
              else {
                for (auto name : scopes.back().variables)
                  active.at(name) = false;
                scopes.pop_back();
              }
            } else if (const auto* variable =
                           cursiv::ast_cast<ast::VariableStmt>(child);
                       variable || cursiv::ast_cast<ast::ConstantStmt>(child)) {
              const auto* math = cursiv::ast_cast<ast::MathStatement>(child);
              if (!variable && !scopes.empty())
                accept.error(
                    *child, "Constants must be declared in the outermost scope",
                    "metamath.constant-scope");
              for (const auto& item : math->math) {
                const auto* symbol = std::get_if<ast::Symbol*>(&item);
                if (!symbol || !*symbol) continue;
                const auto name = (*symbol)->name;
                auto [it, fresh] = active.try_emplace(name, true);
                if (!fresh && (!variable || it->second)) {
                  accept.error(**symbol, "This symbol is already declared",
                               "metamath.duplicate-symbol");
                  continue;
                }
                it->second = true;
                if (variable && !scopes.empty())
                  scopes.back().variables.push_back(name);
              }
            }
          }
          previous = child;
        },
        statement);
  }
  for (const auto& scope : scopes)
    accept.error(*scope.open, "This scope has no closing marker",
                 "metamath.scope-open");
  std::ranges::sort(filenames, {}, &cursiv::TextRange::begin);
  auto filename = filenames.begin();
  bool comment = false;
  for (std::size_t i = 0; i < text.size(); ++i) {
    const auto c = static_cast<unsigned char>(text[i]);
    if (!(c >= 33 && c <= 126) && !whitespace(c))
      accept
          .error(node, "Only printable ASCII and ASCII whitespace are allowed",
                 "metamath.character")
          .range({static_cast<cursiv::TextOffset>(i),
                  static_cast<cursiv::TextOffset>(i + 1)});
    if (c != '$' || i + 1 == text.size()) continue;
    while (filename != filenames.end() && filename->end <= i) ++filename;
    if (filename != filenames.end() && filename->begin <= i) continue;
    if ((!comment || text[i + 1] == ')') &&
        ((i && !whitespace(static_cast<unsigned char>(text[i - 1]))) ||
         (i + 2 < text.size() &&
          !whitespace(static_cast<unsigned char>(text[i + 2])))))
      accept
          .error(node, "A keyword must be separated by whitespace",
                 "metamath.keyword-space")
          .range({static_cast<cursiv::TextOffset>(i),
                  static_cast<cursiv::TextOffset>(i + 2)});
    if (text[i + 1] == '(') {
      if (comment)
        accept
            .error(node, "Comments cannot be nested",
                   "metamath.comment-nesting")
            .range({static_cast<cursiv::TextOffset>(i),
                    static_cast<cursiv::TextOffset>(i + 2)});
      comment = true;
    } else if (text[i + 1] == ')') {
      comment = false;
    }
  }
}

void MetamathValidator::checkMath(const ast::MathStatement& node,
                                  cursiv::ValidationAcceptor& accept) const {
  const auto* labeled = cursiv::ast_cast<ast::LabeledStatement>(&node);
  if (labeled && !labeled->name.empty() && !validLabel(labeled->name))
    accept
        .error(*labeled,
               "A label must contain letters, digits, '.', '_' or '-'",
               "metamath.label")
        .property<&ast::LabeledStatement::name>();
  if (!known(node.math)) return;
  const bool floating = cursiv::ast_cast<ast::FloatingStmt>(&node);
  const bool disjoint = cursiv::ast_cast<ast::DisjointStmt>(&node);
  if (floating) {
    if (node.math.size() != 2)
      accept.error(node, "A floating hypothesis needs exactly two math symbols",
                   "metamath.floating-size");
  } else if (disjoint) {
    if (node.math.size() < 2)
      accept.error(node, "A disjoint declaration needs at least two variables",
                   "metamath.disjoint-size");
  } else if (node.math.empty()) {
    accept.error(node, "This statement needs at least one math symbol",
                 "metamath.math-empty");
  }
  if (!floating && !disjoint) return;
  std::unordered_set<std::string_view> seen;
  for (std::size_t i = 0; i < node.math.size(); ++i) {
    const auto* ref = std::get_if<ast::SymbolRef*>(&node.math[i]);
    if (!ref || !*ref) continue;
    const auto& symbol = (*ref)->symbol;
    if (disjoint && !seen.insert(symbol.refText).second)
      accept.error(**ref, "Disjoint variables must be distinct",
                   "metamath.disjoint-repeat");
    const auto* target = symbol.get();
    if (!target) continue;
    const bool typecode = floating && i == 0;
    if (typecode != bool(cursiv::ast_cast<ast::ConstantStmt>(target->parent)))
      accept.error(**ref,
                   typecode ? "A typecode must be a constant"
                            : "A variable is required here",
                   "metamath.symbol-kind");
  }
}

void MetamathValidator::checkStep(const ast::ProofStep& node,
                                  cursiv::ValidationAcceptor& accept) const {
  if ((!node.name.empty() && !validLabel(node.name)) ||
      (!node.target.refText.empty() && !validLabel(node.target.refText)))
    accept.error(node, kProofLabel, "metamath.proof-label");
}

void MetamathValidator::checkLabelRef(
    const ast::LabelRef& node, cursiv::ValidationAcceptor& accept) const {
  if (!validLabel(node.target.refText))
    accept.error(node, kProofLabel, "metamath.proof-label");
}

void MetamathValidator::checkPlain(const ast::UncompressedProof& node,
                                   cursiv::ValidationAcceptor& accept) const {
  if (node.steps.empty())
    accept.error(node, "An empty proof must be written as '?'",
                 "metamath.proof-empty");
}

void MetamathValidator::checkCompressed(
    const ast::CompressedProof& node,
    cursiv::ValidationAcceptor& accept) const {
  if (node.blocks.empty())
    accept.error(node, "An empty proof must be written as '?'",
                 "metamath.proof-empty");
  for (std::size_t i = 0; i < node.blocks.size(); ++i)
    if (auto text = std::get_if<std::string_view>(&node.blocks[i]))
      for (char c : *text)
        if (!(c >= 'A' && c <= 'Z') && c != '?') {
          accept
              .error(node, "Compressed proof data may contain only A-Z and '?'",
                     "metamath.compressed-code")
              .property<&ast::CompressedProof::blocks>(i);
          break;
        }
}

void register_validation_checks(MetamathCoreServices& services) {
  services.validator = std::make_unique<const MetamathValidator>(services);
  using V = MetamathValidator;
  services.validationRegistry
      ->registerChecks<&V::checkDatabase, &V::checkMath, &V::checkStep,
                       &V::checkLabelRef, &V::checkPlain, &V::checkCompressed>(
          *services.validator);
}

}  // namespace metamath
