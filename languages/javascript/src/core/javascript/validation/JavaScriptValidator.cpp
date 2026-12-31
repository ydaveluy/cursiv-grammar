#include "javascript/validation/JavaScriptValidator.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/text/scalar_at.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"
#include "javascript/CoreServices.hpp"

namespace javascript {

namespace {

// A directive prologue opening with "use strict", in either quote.
template <class Body>
bool prologue_strict(const Body& body) {
  for (const ast::Stmt* const stmt : body) {
    const auto* const expr = cursiv::ast_cast<ast::ExprStmt>(stmt);
    if (expr == nullptr) return false;
    const auto* const lit = cursiv::ast_cast<ast::StringLit>(expr->expression);
    if (lit == nullptr) return false;
    if (lit->text == "\"use strict\"" || lit->text == "'use strict'")
      return true;
  }
  return false;
}

// Module code is strict throughout.
bool is_module(const ast::Program& program) {
  for (const ast::Stmt* const stmt : program.body)
    if (cursiv::ast_cast<ast::ImportStmt>(stmt) != nullptr ||
        cursiv::ast_cast<ast::ExportStmt>(stmt) != nullptr)
      return true;
  return false;
}

bool introduces_strict(const cursiv::AstNode& node) {
  const ast::BlockStmt* body = nullptr;
  if (const auto* f = cursiv::ast_cast<ast::FunctionDecl>(&node))
    body = f->body;
  else if (const auto* f = cursiv::ast_cast<ast::FunctionExpr>(&node))
    body = f->body;
  else if (const auto* f = cursiv::ast_cast<ast::ArrowFunctionExpr>(&node))
    body = f->block;
  else if (const auto* p = cursiv::ast_cast<ast::Program>(&node))
    return is_module(*p) || prologue_strict(p->body);
  else
    return cursiv::ast_cast<ast::ClassDecl>(&node) ||
           cursiv::ast_cast<ast::ClassExpr>(&node);
  return body && prologue_strict(body->body);
}

bool is_strict(const cursiv::AstNode* node) {
  for (const auto* p = node->parent; p; p = p->parent)
    if (introduces_strict(*p)) return true;
  return false;
}

bool strict_only(std::string_view name) {
  for (const std::string_view w :
       {"implements", "let", "private", "public", "interface", "package",
        "protected", "static", "yield"})
    if (name == w) return true;
  return false;
}

// A property name is any word: `o.static`, `{let: 1}`, `class { static(){} }`.
bool is_property_name(const ast::Ident& ident) {
  const cursiv::AstNode* const p = ident.parent;
  if (const auto* const m = cursiv::ast_cast<ast::MemberExpr>(p))
    return !m->computed && m->property == &ident;
  if (const auto* const prop = cursiv::ast_cast<ast::Prop>(p))
    return !prop->computed && prop->key == &ident;
  if (const auto* const member = cursiv::ast_cast<ast::ClassMember>(p))
    return !member->computed && member->key == &ident;
  return false;
}

// A binding pattern descends through values, never keys or initializers.
bool is_target(const ast::Expr& expr, bool lexicalOnly = false) {
  for (const cursiv::AstNode* n = &expr; n->parent; n = n->parent) {
    const auto* p = n->parent;
    if (const auto* d = cursiv::ast_cast<ast::Declarator>(p)) {
      if (d->id != n) return false;
      const auto* decl = cursiv::ast_cast<ast::VarDecl>(d->parent);
      return !lexicalOnly || (decl && decl->kind != "var");
    }
    if (const auto* a = cursiv::ast_cast<ast::AssignExpr>(p)) {
      if (a->target != n) return false;
      if (!lexicalOnly) return true;
      continue;
    }
    if (const auto* prop = cursiv::ast_cast<ast::Prop>(p)) {
      if (prop->value != n) return false;
      continue;
    }
    if (cursiv::ast_cast<ast::ArraySlot>(p)
        || cursiv::ast_cast<ast::ArrayLit>(p)
        || cursiv::ast_cast<ast::ObjectLit>(p)
        || cursiv::ast_cast<ast::Spread>(p))
      continue;
    if (lexicalOnly) return false;
    if (const auto* param = cursiv::ast_cast<ast::Param>(p))
      return param->pattern == n;
    if (const auto* clause = cursiv::ast_cast<ast::CatchClause>(p))
      return clause->param == n;
    if (const auto* loop = cursiv::ast_cast<ast::ForInStmt>(p))
      return loop->leftExpr == n;
    if (const auto* loop = cursiv::ast_cast<ast::ForOfStmt>(p))
      return loop->leftExpr == n;
    return cursiv::ast_cast<ast::PrefixUpdateExpr>(p)
           || cursiv::ast_cast<ast::PostfixUpdateExpr>(p);
  }
  return false;
}

// In a script, await can be a name followed by a call, index, tag or operator.
bool await_as_name(const ast::AwaitExpr& expr) {
  const auto* doc = expr.getDocument();
  if (!doc || expr.cstNodeId == cursiv::kNoNode) return false;
  const auto& cst = doc->parseResult.cst();
  auto word = cst.subtreeBegin(expr.cstNodeId);
  while (word < expr.cstNodeId && cst.text(word) != "await")
    word = cst.nextLeaf(word);
  auto next = cst.nextLeaf(word);
  while (next < expr.cstNodeId && cst[next].isHidden())
    next = cst.nextLeaf(next);
  if (next >= expr.cstNodeId) return false;
  const auto token = cst.text(next);
  const auto gap =
      cst.text().substr(cst[word].end, cst[next].begin - cst[word].end);
  return token == "(" || token == "[" || token.starts_with('`') || token == "+"
         || token == "-" || gap.find_first_of("\r\n") != gap.npos
         || gap.find("\xe2\x80\xa8") != gap.npos
         || gap.find("\xe2\x80\xa9") != gap.npos;
}

bool legacy_octal(std::string_view text) {
  return text.size() > 1 && text[0] == '0' && text[1] >= '0' && text[1] <= '9';
}

void checkClassNames(const auto& members, cursiv::ValidationAcceptor& accept) {
  struct PrivateName {
    bool isStatic;
    unsigned accessors;
  };
  std::unordered_map<std::string_view, PrivateName> names;
  for (const auto* member : members) {
    if (!member || member->computed) continue;
    const auto* key = cursiv::ast_cast<ast::Ident>(member->key);
    if (!key || !key->name.starts_with('#')) continue;
    const unsigned accessors = member->isGetter   ? 1u
                               : member->isSetter ? 2u
                                                  : 3u;
    const auto [found, inserted] =
        names.try_emplace(key->name, PrivateName{member->isStatic, accessors});
    if (!inserted && (found->second.isStatic != member->isStatic ||
                      (found->second.accessors & accessors)))
      accept.error(*key, "This private name is already declared in the class.",
                   "javascript.duplicate-private-name");
    found->second.accessors |= accessors;
  }
}

bool hard_reserved(std::string_view name) {
  static constexpr std::string_view words[] = {
      "break",    "do",     "instanceof", "typeof",  "case",     "else",
      "new",      "var",    "catch",      "finally", "return",   "void",
      "continue", "for",    "switch",     "while",   "debugger", "function",
      "this",     "with",   "default",    "if",      "throw",    "delete",
      "in",       "try",    "class",      "enum",    "extends",  "super",
      "const",    "export", "import",     "null",    "true",     "false"};
  return std::ranges::find(words, name) != std::end(words);
}

struct EscapeState {
  bool invalid = false;
  bool legacy = false;
};
bool hexadecimal(char c) {
  return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
         (c >= 'A' && c <= 'F');
}
EscapeState escapes(std::string_view body, std::u16string* cooked = nullptr) {
  EscapeState state;
  const auto append = [&](char32_t scalar) {
    if (!cooked) return;
    if (scalar > 0xffff) {
      scalar -= 0x10000;
      cooked->push_back(static_cast<char16_t>(0xd800 + (scalar >> 10)));
      cooked->push_back(static_cast<char16_t>(0xdc00 + (scalar & 0x3ff)));
    } else
      cooked->push_back(static_cast<char16_t>(scalar));
  };
  const auto character = [&](std::size_t& i) {
    std::size_t width = 0;
    const auto scalar =
        cursiv::scalarAt(body.data() + i, body.size() - i, width);
    if (width > 0) i += width - 1;
    return scalar;
  };
  for (std::size_t i = 0; i < body.size(); ++i) {
    if (body[i] != '\\') {
      if (cooked) append(character(i));
      continue;
    }
    if (++i == body.size()) {
      state.invalid = true;
      break;
    }
    const char c = body[i];
    if (c >= '1' && c <= '9') state.legacy = true;
    if (c == '0' && i + 1 < body.size() && body[i + 1] >= '0' &&
        body[i + 1] <= '9')
      state.legacy = true;
    if (c != 'u' && c != 'x') {
      if (!cooked) continue;
      switch (c) {
        case '0':
          append(0);
          break;
        case 'b':
          append('\b');
          break;
        case 'f':
          append('\f');
          break;
        case 'n':
          append('\n');
          break;
        case 'r':
          append('\r');
          break;
        case 't':
          append('\t');
          break;
        case 'v':
          append('\v');
          break;
        case '\r':
          if (i + 1 < body.size() && body[i + 1] == '\n') ++i;
          break;
        case '\n':
          break;
        default:
          if (const auto scalar = character(i);
              scalar != 0x2028 && scalar != 0x2029)
            append(scalar);
      }
      continue;
    }
    const bool braced = c == 'u' && i + 1 < body.size() && body[i + 1] == '{';
    if (braced) ++i;
    const unsigned limit = c == 'x' ? 2u : 4u;
    unsigned count = 0, value = 0;
    while (i + 1 < body.size() &&
           (braced ? body[i + 1] != '}' : count < limit)) {
      const char h = body[++i];
      if (!hexadecimal(h)) {
        state.invalid = true;
        break;
      }
      const unsigned digit =
          h <= '9' ? unsigned(h - '0') : unsigned((h | 32) - 'a' + 10);
      if (value > (0x10ffffu - digit) / 16) {
        state.invalid = true;
        break;
      }
      value = value * 16 + digit;
      ++count;
    }
    if (!count ||
        (braced ? i + 1 == body.size() || body[i + 1] != '}' : count != limit))
      state.invalid = true;
    if (braced && i + 1 < body.size() && body[i + 1] == '}') ++i;
    append(value);
  }
  return state;
}

void checkImportAttributes(const auto& attributes,
                           cursiv::ValidationAcceptor& accept) {
  std::unordered_set<std::u16string> keys;
  for (const auto* attribute : attributes) {
    if (!attribute || attribute->key.empty()) continue;
    auto key = attribute->key;
    if ((key.starts_with('"') || key.starts_with('\'')) && key.size() >= 2)
      key = key.substr(1, key.size() - 2);
    std::u16string cooked;
    const auto keyEscapes = escapes(key, &cooked);
    if (keyEscapes.invalid || keyEscapes.legacy)
      accept
          .error(*attribute, "Invalid escape in an import attribute name.",
                 "javascript.import-attribute-escape")
          .template property<&ast::ImportAttribute::key>();
    else if (!keys.insert(std::move(cooked)).second)
      accept
          .error(*attribute, "This import attribute name is already present.",
                 "javascript.duplicate-import-attribute")
          .template property<&ast::ImportAttribute::key>();
    if (attribute->value.size() < 2) continue;
    const auto valueEscapes =
        escapes(attribute->value.substr(1, attribute->value.size() - 2));
    if (valueEscapes.invalid || valueEscapes.legacy)
      accept
          .error(*attribute, "Invalid escape in an import attribute value.",
                 "javascript.import-attribute-escape")
          .template property<&ast::ImportAttribute::value>();
  }
}

template <class Params>
void parameters(const Params& list, const ast::BlockStmt* body,
                cursiv::ValidationAcceptor& accept) {
  bool simple = true;
  for (std::size_t i = 0; i < list.size(); ++i) {
    const auto* p = list[i];
    if (!p) continue;
    simple &= !p->rest && !p->defaultValue &&
              cursiv::ast_cast<ast::Ident>(p->pattern);
    if (p->rest && (i + 1 != list.size() || p->defaultValue ||
                    (!cursiv::ast_cast<ast::Ident>(p->pattern) &&
                     !cursiv::ast_cast<ast::ArrayLit>(p->pattern) &&
                     !cursiv::ast_cast<ast::ObjectLit>(p->pattern))))
      accept.error(
          *p, "A rest parameter must be a final binding without a default.",
          "javascript.rest-parameter");
  }
  if (!simple && body && prologue_strict(body->body))
    accept.error(*body,
                 "A function with non-simple parameters cannot contain a use "
                 "strict directive.",
                 "javascript.strict-parameters");
}

void accessor(bool get, bool set, const ast::Expr* value,
              const cursiv::AstNode& owner,
              cursiv::ValidationAcceptor& accept) {
  const auto* f = cursiv::ast_cast<ast::FunctionExpr>(value);
  if (!f) return;
  if ((get && !f->params.empty()) ||
      (set && (f->params.size() != 1 || f->params[0]->rest)))
    accept.error(
        owner,
        "A getter has no parameters; a setter has one non-rest parameter.",
        "javascript.accessor-parameters");
}
std::string_view property_name(const ast::Expr* key) {
  if (const auto* id = cursiv::ast_cast<ast::Ident>(key)) return id->name;
  if (const auto* string = cursiv::ast_cast<ast::StringLit>(key);
      string && string->text.size() >= 2 &&
      string->text.find('\\') == string->text.npos)
    return string->text.substr(1, string->text.size() - 2);
  return {};
}

}  // namespace

void JavaScriptValidator::checkLegacyOctal(
    const ast::NumberLit& lit, cursiv::ValidationAcceptor& accept) const {
  if (!legacy_octal(lit.text) || !is_strict(&lit)) return;
  accept.error(lit, "legacy octal literals are not allowed in strict mode");
}

void JavaScriptValidator::checkNames(const ast::Program& program,
                                     cursiv::ValidationAcceptor& accept) const {
  struct Context {
    bool strict = false;
    bool async = false;
    bool generator = false;
    bool parameter = false;
    bool staticBlock = false;
    bool topLevel = false;
  };
  struct Visit {
    const cursiv::AstNode* node;
    Context context;
  };
  const bool module = is_module(program);
  std::vector<Visit> pending{
      {&program,
       {.strict = module || prologue_strict(program.body), .topLevel = true}}};
  while (!pending.empty()) {
    auto [node, binding] = pending.back();
    pending.pop_back();
    if (node != &program && !binding.strict)
      binding.strict = introduces_strict(*node);
    auto children = binding;
    const ast::Expr* field = nullptr;
    std::string_view name;
    bool declares = false;
    if (const auto* f = cursiv::ast_cast<ast::FunctionDecl>(node)) {
      name = f->name;
      declares = true;
      children = {binding.strict, f->isAsync, f->isGenerator, false};
    } else if (const auto* f = cursiv::ast_cast<ast::FunctionExpr>(node)) {
      name = f->name;
      declares = true;
      children = {binding.strict, f->isAsync, f->isGenerator, false};
      if (const auto* p = cursiv::ast_cast<ast::Prop>(f->parent);
          p && p->value == f) {
        children.async |= p->isAsync;
        children.generator |= p->isGenerator;
      } else if (const auto* p = cursiv::ast_cast<ast::ClassMember>(f->parent);
                 p && p->value == f) {
        children.async |= p->isAsync;
        children.generator |= p->isGenerator;
      }
      binding = children;
    } else if (const auto* f = cursiv::ast_cast<ast::ArrowFunctionExpr>(node)) {
      children = {binding.strict, f->isAsync, false, false};
    } else if (cursiv::ast_cast<ast::Param>(node)) {
      children.parameter = true;
    } else if (const auto* member = cursiv::ast_cast<ast::ClassMember>(node)) {
      if (member->staticBlock)
        children = {.strict = true, .staticBlock = true};
      else if (!member->isMethod)
        field = member->value;
    } else if (const auto* expr = cursiv::ast_cast<ast::AwaitExpr>(node)) {
      if (binding.staticBlock)
        accept.error(*node, "A class static block cannot await.",
                     "javascript.static-block");
      else if (binding.parameter && binding.async)
        accept.error(*node, "A parameter cannot contain an await expression.",
                     "javascript.await-parameter");
      else if (!binding.async && !binding.topLevel
               && (module || !await_as_name(*expr)))
        accept.error(*node, "Await requires async code or a module.",
                     "javascript.await-context");
    } else if (const auto* loop = cursiv::ast_cast<ast::ForOfStmt>(node);
               loop && loop->isAwait && !binding.async && !binding.topLevel) {
      accept.error(*loop, "For await requires async code or a module.",
                   "javascript.await-context");
    } else if (binding.staticBlock && cursiv::ast_cast<ast::ReturnStmt>(node)) {
      accept.error(*node, "A class static block cannot return.",
                   "javascript.static-block");
    } else if (binding.parameter && cursiv::ast_cast<ast::YieldExpr>(node)) {
      accept.error(*node, "A parameter cannot contain a yield expression.",
                   "javascript.yield-parameter");
    } else if (const auto* n = cursiv::ast_cast<ast::ThisExpr>(node)) {
      if (is_target(*n))
        accept.error(*n, "Cannot assign to this.", "javascript.assignment");
    } else if (const auto* n = cursiv::ast_cast<ast::Ident>(node);
               n && !is_property_name(*n)) {
      name = n->name;
      if (binding.strict && (name == "eval" || name == "arguments"))
        declares = is_target(*n);
      if (!binding.strict && name == "let" && is_target(*n, true))
        accept.error(*n, "A lexical binding cannot be named let.",
                     "javascript.reserved-name");
    } else if (const auto* n = cursiv::ast_cast<ast::ClassDecl>(node)) {
      name = n->name;
      declares = true;
      checkClassNames(n->members, accept);
    } else if (const auto* n = cursiv::ast_cast<ast::ClassExpr>(node)) {
      name = n->name;
      declares = true;
      checkClassNames(n->members, accept);
    } else if (const auto* n = cursiv::ast_cast<ast::ImportStmt>(node))
      checkImportAttributes(n->attributes, accept);
    else if (const auto* n = cursiv::ast_cast<ast::ExportStmt>(node))
      checkImportAttributes(n->attributes, accept);
    else if (const auto* n = cursiv::ast_cast<ast::LabeledStmt>(node))
      name = n->label;
    else if (const auto* n = cursiv::ast_cast<ast::BreakStmt>(node))
      name = n->label;
    else if (const auto* n = cursiv::ast_cast<ast::ContinueStmt>(node))
      name = n->label;
    else if (const auto* n = cursiv::ast_cast<ast::ImportSpecifier>(node)) {
      name = n->local.empty() ? n->imported : n->local;
      declares = true;
      binding.strict = binding.async = true;
      if (name.starts_with('\'') || name.starts_with('"')) {
        accept.error(*n, "A string-named import requires a local binding.",
                     "javascript.import-binding");
        name = {};
      }
    }
    if (declares && binding.strict && (name == "eval" || name == "arguments"))
      accept.error(*node,
                   "Strict code cannot bind or assign eval or arguments.",
                   "javascript.strict-target");
    else if (!name.empty()
             && (hard_reserved(name) || (binding.strict && strict_only(name))
                 || (name == "await"
                     && (module || binding.async || binding.staticBlock))
                 || (name == "yield" && binding.generator)))
      accept.error(*node, "A reserved word cannot be used as this name.",
                   "javascript.reserved-name");

    const auto first = pending.size();
    services.astReflection->visitProperties(
        *node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          pending.push_back(
              {&child, &child == field ? Context{.strict = true} : children});
        });
    std::reverse(pending.begin() + first, pending.end());
  }
}
void JavaScriptValidator::checkString(const ast::StringLit& n,
                                      cursiv::ValidationAcceptor& a) const {
  if (n.text.size() < 2) return;
  const auto state = escapes(n.text.substr(1, n.text.size() - 2));
  if (state.invalid)
    a.error(n, "Invalid string escape.", "javascript.escape");
  else if (state.legacy && is_strict(&n))
    a.error(n, "Legacy string escapes are not allowed in strict mode.",
            "javascript.strict-escape");
}
void JavaScriptValidator::checkTemplate(const ast::TemplateLit& n,
                                        cursiv::ValidationAcceptor& a) const {
  if (n.tag) return;
  for (const auto& quasi : n.quasis) {
    const auto state = escapes(quasi);
    if (state.invalid || state.legacy) {
      a.error(n, "Invalid escape in an untagged template.",
              "javascript.template-escape");
      break;
    }
  }
}
void JavaScriptValidator::checkRegex(const ast::RegexLit& n,
                                     cursiv::ValidationAcceptor& a) const {
  const auto slash = n.text.rfind('/');
  if (slash == n.text.npos) return;
  std::string flags;
  for (const char c : n.text.substr(slash + 1)) {
    if (std::string_view("dgimsuvy").find(c) == std::string_view::npos ||
        flags.find(c) != flags.npos ||
        (c == 'u' && flags.find('v') != flags.npos) ||
        (c == 'v' && flags.find('u') != flags.npos)) {
      a.error(n, "Invalid or duplicate regular-expression flags.",
              "javascript.regex-flags");
      return;
    }
    flags += c;
  }
}
void JavaScriptValidator::checkFunction(const ast::FunctionDecl& n,
                                        cursiv::ValidationAcceptor& a) const {
  parameters(n.params, n.body, a);
}
void JavaScriptValidator::checkFunctionExpr(
    const ast::FunctionExpr& n, cursiv::ValidationAcceptor& a) const {
  parameters(n.params, n.body, a);
}
void JavaScriptValidator::checkArrow(const ast::ArrowFunctionExpr& n,
                                     cursiv::ValidationAcceptor& a) const {
  parameters(n.params, n.block, a);
}
void JavaScriptValidator::checkProperty(const ast::Prop& n,
                                        cursiv::ValidationAcceptor& a) const {
  accessor(n.isGetter, n.isSetter, n.value, n, a);
}
void JavaScriptValidator::checkMember(const ast::ClassMember& n,
                                      cursiv::ValidationAcceptor& a) const {
  accessor(n.isGetter, n.isSetter, n.value, n, a);
  if (n.computed) return;
  const auto name = property_name(n.key);
  const bool field =
      !n.isMethod && !n.isGetter && !n.isSetter && !n.staticBlock;
  const auto* id = cursiv::ast_cast<ast::Ident>(n.key);
  if ((id && id->name == "#constructor") ||
      (name == "constructor" &&
       (field || (!n.isStatic &&
                  (n.isAsync || n.isGenerator || n.isGetter || n.isSetter)))))
    a.error(n, "Invalid constructor class element.", "javascript.constructor");
  if (n.isStatic && name == "prototype")
    a.error(n, "A static class element cannot be named prototype.",
            "javascript.static-prototype");
}
void JavaScriptValidator::checkWith(const ast::WithStmt& n,
                                    cursiv::ValidationAcceptor& a) const {
  if (is_strict(&n))
    a.error(n, "with is not allowed in strict mode.", "javascript.strict-with");
}
void JavaScriptValidator::checkNewTarget(const ast::NewTargetExpr& n,
                                         cursiv::ValidationAcceptor& a) const {
  for (const auto* p = n.parent; p; p = p->parent)
    if (cursiv::ast_cast<ast::FunctionDecl>(p) ||
        cursiv::ast_cast<ast::FunctionExpr>(p) ||
        cursiv::ast_cast<ast::ClassMember>(p))
      return;
  a.error(n, "new.target requires a function or class-element context.",
          "javascript.new-target");
}

void register_validation_checks(JavaScriptCoreServices& services) {
  using V = JavaScriptValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerChecks<
      &V::checkNames, &V::checkLegacyOctal, &V::checkString, &V::checkTemplate,
      &V::checkRegex, &V::checkFunction, &V::checkFunctionExpr, &V::checkArrow,
      &V::checkProperty, &V::checkMember, &V::checkWith, &V::checkNewTarget>(
      *services.validator);
}

}  // namespace javascript
