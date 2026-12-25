#pragma once
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "tinyosnesc/ast.hpp"
namespace tinyosnesc_native_followup {
template <class Language>
void run(const Language& language) {
  namespace a = tinyosnesc::ast;

  constexpr std::string_view source =
      R"nc(generic module M(typedef T) @safe() @custom(1) {
  provides command int value();
  uses { async event void done(); interface I as I0; }
} implementation {
  task void run() {
    char *s="a\"{b";
    char c='}';
    if ((data.field >> 1) & ~1) call I0.run(s);
  }
})nc";
  const auto r =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  const auto* root = r.template valueAs<a::Document>();
  CHECK(root);

  const auto* module = root && root->components.size() == 1
                           ? cursiv::ast_cast<a::Module>(root->components[0])
                           : nullptr;
  CHECK(module && module->hasParameters && module->isGeneric &&
        module->parameters.find("T") != std::string_view::npos &&
        module->attribute.find("@safe()") != std::string_view::npos &&
        module->attribute.find("@custom(1)") != std::string_view::npos);
  bool bare = false, async = false, character = false, string = false,
       shift = false, bitwise = false, negate = false, member = false;
  for (const auto* node : r.nodes()) {
    if (const auto* p = cursiv::ast_cast<a::UsesProvides>(node))
      bare |= p->isProvides && p->members.size() == 1 && p->interfaces.empty();
    if (const auto* p = cursiv::ast_cast<a::InterfaceMember>(node))
      async |= p->isAsync && p->isEvent;
    if (const auto* p = cursiv::ast_cast<a::FuncStat>(node)) {
      character |= p->signature.find("'}'") != std::string_view::npos;
      string |= p->signature.find(R"nc("a\"{b")nc") != std::string_view::npos;
    }
    if (const auto* p = cursiv::ast_cast<a::BinaryExpr>(node)) {
      shift |= p->op == ">>";
      bitwise |= p->op == "&";
    }
    if (const auto* p = cursiv::ast_cast<a::UnaryExpr>(node))
      negate |= p->op == "~";
    if (const auto* p = cursiv::ast_cast<a::AtomExpr>(node))
      member |= p->text == "data.field";
  }
  CHECK(bare && async && character && string && shift && bitwise && negate &&
        member);
  if (root && !r.cst().recovered()) {
    std::unordered_set<const cursiv::AstNode*> seen;
    bool owned = true;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &node &&
                     r.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *root);
    CHECK(owned && seen.size() == r.nodes().size());
  }
  const auto q = cursiv::test::expectCleanParse(
      *language.language.parser,
      "interface Queue<t> { async command void push(t x); async event t "
      "done(); }");
  const auto* d = q.template valueAs<a::Document>();
  const auto* i = d && d->components.size() == 1
                      ? cursiv::ast_cast<a::InterfaceDecl>(d->components[0])
                      : nullptr;
  CHECK(i && i->typeParameters.size() == 1 && i->typeParameters[0] == "t" &&
        i->members.size() == 2 && i->members[0]->isAsync &&
        i->members[1]->isAsync && i->members[1]->isEvent);
  for (const auto bad :
       {"module M {uses interface;} implementation{}",
        "generic module M @safe()(typedef T){} implementation{}",
        "module M @bare {} implementation{}"}) {
    const auto p = language.language.parser->parse(bad, cursiv::kNoCancel);
    CHECK(!p.accepted || p.cst().recovered() || !p.diagnostics.empty());
  }
  for (const auto source : {"generic module M{} implementation{}",
                            "module M(int n){} implementation{}",
                            "generic configuration C{} implementation{}",
                            "configuration C(int n){} implementation{}"}) {
    const auto v = cursiv::test::validationHelper(language.language, source);
    bool code = false;
    for (const auto& d : v.diagnostics)
      code |= d.code == "tinyosnesc.generic-parameters";
    CHECK(v.document->parseResult.accepted &&
          !v.document->parseResult.cst().recovered() && code);
  }
  const auto multiple = cursiv::test::validationHelper(
      language.language,
      "module A{} implementation{} module B{} implementation{}");
  bool definition = false;
  for (const auto& d : multiple.diagnostics)
    definition |= d.code == "tinyosnesc.source-definition";
  CHECK(definition);
}
}  // namespace tinyosnesc_native_followup
