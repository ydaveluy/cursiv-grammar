#pragma once
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "pf/CoreServices.hpp"
#include "pf/ast.hpp"

namespace pf_followup {
inline void run(const pf::PfCoreServices& services) {
  const auto result = cursiv::test::expectCleanParse(
      *services.parser,
      "pass in on 'em0' from host.example.org to any set tos 0x2e\n"
      "queue root on em0 bandwidth 1.5M, min 0.5M, max 2M\n"
      "include \"/etc/a\\\"b.conf\"\n");

  const auto* file = result.valueAs<pf::ast::File>();
  const auto* rule = file && file->lines.size() == 3
                         ? std::get_if<pf::ast::Rule*>(&file->lines[0])
                         : nullptr;
  const auto* queue = file && file->lines.size() == 3
                          ? std::get_if<pf::ast::QueueRule*>(&file->lines[1])
                          : nullptr;
  const auto* include = file && file->lines.size() == 3
                            ? std::get_if<pf::ast::Include*>(&file->lines[2])
                            : nullptr;

  REQUIRE(rule);
  REQUIRE(*rule);
  REQUIRE((*rule)->onIf);
  REQUIRE((*rule)->onIf->ifaces.size() == 1);
  CHECK((*rule)->onIf->ifaces[0]->name == "em0");
  REQUIRE((*rule)->hosts);
  REQUIRE((*rule)->hosts->from);
  REQUIRE((*rule)->hosts->from->hosts.size() == 1);
  CHECK((*rule)->hosts->from->hosts[0]->address == "host.example.org");
  REQUIRE((*rule)->filterOpts.size() == 1);
  REQUIRE((*rule)->filterOpts[0]->viaSet);
  CHECK((*rule)->filterOpts[0]->tos == "0x2e");
  REQUIRE(queue);
  REQUIRE(*queue);
  REQUIRE((*queue)->opts.size() == 3);
  REQUIRE((*queue)->opts[0]->bw);
  CHECK((*queue)->opts[0]->bw->value == 1.5);
  CHECK((*queue)->opts[0]->bw->unit == "M");
  REQUIRE((*queue)->opts[1]->bw);
  CHECK((*queue)->opts[1]->bw->value == 0.5);
  REQUIRE(include);
  REQUIRE(*include);
  CHECK((*include)->file == "/etc/a\"b.conf");
  CHECK((*queue)->opts[0]->bw->parent == (*queue)->opts[0]);
  {
    const auto extra = cursiv::test::expectCleanParse(
        *services.parser,
        "pass proto tcp flags any\n"
        "pass proto tcp flags /S\n"
        "pass route-to (em1 192.0.2.1) weight 2 round-robin\n"
        "anchor a in quick on em0\n"
        "set timeout { tcp.first 30 tcp.opening 20 }\n"
        "pass proto tcp from any os { Linux FreeBSD } to any\n"
        "pass proto icmp from any to any icmp-type { 1 2 }\n");

    const auto* root = extra.valueAs<pf::ast::File>();

    REQUIRE(root);
    REQUIRE(root->lines.size() == 7);
    const auto* a = std::get_if<pf::ast::Rule*>(&root->lines[0]);
    const auto* b = std::get_if<pf::ast::Rule*>(&root->lines[1]);
    const auto* c = std::get_if<pf::ast::Rule*>(&root->lines[2]);
    const auto* anchor = std::get_if<pf::ast::AnchorRule*>(&root->lines[3]);
    REQUIRE(a);
    REQUIRE(*a);
    REQUIRE((*a)->filterOpts.size() == 1);
    REQUIRE((*a)->filterOpts[0]->flagsAny);
    REQUIRE(!(*a)->filterOpts[0]->hasFlagMask);
    REQUIRE(b);
    REQUIRE(*b);
    REQUIRE((*b)->filterOpts.size() == 1);
    REQUIRE((*b)->filterOpts[0]->hasFlagMask);
    CHECK((*b)->filterOpts[0]->flags1.empty());
    CHECK((*b)->filterOpts[0]->flags2 == "S");
    REQUIRE(c);
    REQUIRE(*c);
    REQUIRE((*c)->filterOpts.size() == 1);
    REQUIRE((*c)->filterOpts[0]->targets.size() == 1);
    CHECK((*c)->filterOpts[0]->targets[0]->routeInterface == "em1");
    CHECK((*c)->filterOpts[0]->targets[0]->address == "192.0.2.1");
    CHECK((*c)->filterOpts[0]->targets[0]->weight == 2);
    REQUIRE(anchor);
    REQUIRE(*anchor);
    CHECK((*anchor)->quick);
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *services.parser, "pass log quick log all\n");
    const auto* file = parsed.valueAs<pf::ast::File>();
    const auto* slot = file && file->lines.size() == 1
                           ? std::get_if<pf::ast::Rule*>(&file->lines[0])
                           : nullptr;
    const auto* rule = slot ? *slot : nullptr;

    REQUIRE(rule);
    REQUIRE(rule->log());
    REQUIRE(rule->quick());
    REQUIRE(rule->modifiers.size() == 3);
    CHECK(rule->modifiers[0] == pf::ast::RuleModifier::log);
    CHECK(rule->modifiers[1] == pf::ast::RuleModifier::quick);
    CHECK(rule->modifiers[2] == pf::ast::RuleModifier::log);
  }
  for (const auto* invalid :
       {"match all scrub (no-df", "match all scrub (min-ttl 5"}) {
    const auto bad = services.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
  for (const auto* source :
       {"}", "anchor \"open\" {\npass\n", "set", "set optimization"}) {
    const auto validation = cursiv::test::validationHelper(services, source);
    CHECK(!validation.diagnostics.empty());
  }
  const auto balanced = cursiv::test::validationHelper(
      services, "anchor \"a\" {\nanchor \"b\" {\npass\n}\n}\n");
  CHECK(balanced.diagnostics.empty());
}
}  // namespace pf_followup
