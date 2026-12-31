// The pf language: its AST. pf.conf is a flat sequence of directives --
// options, filter rules, tables, anchors, queues -- so File.lines is the
// only real hierarchy; everything else is one node per directive.
#pragma once

#include <cstdint>
#include <string_view>
#include <variant>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace pf::ast {

enum class RuleModifier { log, quick };

template <class T>
bool has_modifier(const std::vector<T>& values, T wanted) {
  for (const auto value : values)
    if (value == wanted) return true;
  return false;
}

struct Var : cursiv::Extends<cursiv::AstNode> {
  string name;   // with its `$`, as the uses write it
  string value;  // unquoted
};

struct TableRule;

// A `$name` or a `<name>` that stands for its declaration.
struct MacroRef : cursiv::Extends<cursiv::AstNode> {
  reference<Var> macro;
};
struct TableRef : cursiv::Extends<cursiv::AstNode> {
  multi_reference<TableRule> table;
};

struct Include : cursiv::Extends<cursiv::AstNode> {
  string file;  // unquoted
};

struct LoadAnchor : cursiv::Extends<cursiv::AstNode> {
  string name;
  string file;  // unquoted
};

struct AnchorClose : cursiv::Extends<cursiv::AstNode> {};

// `timeout` reads a name (`tcp.first`, `interval`...) and its NUMBER; shared
// by `set timeout` and a state option.
struct Timeout : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  std::int64_t value = 0;
};

struct LimitItem : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  std::int64_t value = 0;
};

struct StateOpt : cursiv::Extends<cursiv::AstNode> {
  string_view kind;
  Timeout* timeout = nullptr;  // kind == "timeout"
  optional<std::int64_t> num1;
  optional<std::int64_t> num2;
  string text;                // source-track's rule/global
  TableRef* table = nullptr;  // overload
  bool flush = false;
  bool global = false;
};

// One `set` statement. `kind` names which clause fired; a bare `set` with
// nothing after remains parseable (kind empty) for a runtime diagnostic.
struct Option : cursiv::Extends<cursiv::AstNode> {
  string_view kind;
  vector<Timeout*> timeouts;
  string word;  // none/basic/profile, default/normal/..., drop/return,
                // if-bound/floating, emerg/../urgent, yes/no
  bool noDf = false;
  vector<LimitItem*> limits;
  vector<StateOpt*> stateOpts;      // state-defaults
  MacroRef* macro = nullptr;        // instead of `word`, for loginterface
  string file;                      // fingerprints filename, unquoted
  struct IfSpec* ifspec = nullptr;  // skip on
};

struct IfaceRef : cursiv::Extends<cursiv::AstNode> {
  MacroRef* macro = nullptr;  // instead of `name`
  bool negated = false;
  string name;
};

// A single interface, or a `{ ... }` list of them -- both an `on` clause's
// target and an antispoof rule's target take this shape.
struct IfSpec : cursiv::Extends<cursiv::AstNode> {
  vector<IfaceRef*> ifaces;
};

struct Host : cursiv::Extends<cursiv::AstNode> {
  bool negated = false;
  bool iface = false;         // address written `(name)`: route through it
  TableRef* table = nullptr;  // address written `<name>`
  MacroRef* macro = nullptr;  // instead of `address`
  string address;
  optional<std::int64_t> maskBits;
  optional<std::int64_t> weight;
};

struct RedirHost : cursiv::Extends<cursiv::AstNode> {
  bool iface = false;
  MacroRef* macro = nullptr;  // instead of `address`
  string address;
  string routeInterface;           // route target (interface [gateway])
  MacroRef* routeMacro = nullptr;  // instead of `routeInterface`
  optional<std::int64_t> weight;
  optional<std::int64_t> maskBits;
};

struct PortItem : cursiv::Extends<cursiv::AstNode> {
  string_view op;  // "", "=", "!=", "<", "<=", ">", ">=", "<>", "><", ":"
  MacroRef* macro = nullptr;  // instead of `value1`
  string value1;
  string_view value2;  // set only for a two-operand (range) comparison
};

// The shape `port`, `user` and `group` all share: one comparison, or a
// `{ ... }` list of them.
struct OpSpec : cursiv::Extends<cursiv::AstNode> {
  vector<PortItem*> items;
};

struct OsSpec : cursiv::Extends<cursiv::AstNode> {
  vector<string> names;  // unquoted
  vector<MacroRef*> macros;
};

struct FromSpec : cursiv::Extends<cursiv::AstNode> {
  string_view kind;  // any/no-route/urpf-failed/self/route, empty for a host
  vector<Host*> hosts;
  string routeName;  // kind == "route"
  OpSpec* port = nullptr;
  OsSpec* os = nullptr;
};

struct ToSpec : cursiv::Extends<cursiv::AstNode> {
  string_view kind;  // any/no-route/self/route, empty for a host
  vector<Host*> hosts;
  string routeName;
  OpSpec* port = nullptr;
};

struct Hosts : cursiv::Extends<cursiv::AstNode> {
  bool all = false;
  FromSpec* from = nullptr;
  ToSpec* to = nullptr;
};

struct IcmpTypeCode : cursiv::Extends<cursiv::AstNode> {
  string type;
  string code;
  MacroRef* macro = nullptr;      // instead of `type`
  MacroRef* codeMacro = nullptr;  // instead of `code`
};

struct ScrubOpt : cursiv::Extends<cursiv::AstNode> {
  string_view kind;
  optional<std::int64_t> num;
};

struct PortSpec : cursiv::Extends<cursiv::AstNode> {
  string value1;                 // NUMBER or name
  string value2;                 // '*', NUMBER or name
  MacroRef* macro = nullptr;     // instead of `value1`
  MacroRef* endMacro = nullptr;  // instead of `value2`
};

// The long tail of filter options: ~25 keyword-led clauses. One class,
// `kind` names the clause, and the fields below are shared across clauses
// that need them rather than one struct per keyword.
struct FilterOpt : cursiv::Extends<cursiv::AstNode> {
  string_view kind;
  bool viaSet = false;  // `set delay`/`set prio`/`set queue`/`set tos`: the
                        // literal `set` distinguishes these from the bare
                        // `prio`/`tos` clauses, which share the same kind
  OpSpec* opspec = nullptr;  // user, group
  bool flagsAny = false;
  bool hasFlagMask = false;
  string_view flags1;
  string_view flags2;  // flags a/b
  vector<IcmpTypeCode*> icmpCodes;
  string_view tos;
  vector<StateOpt*> stateOpts;  // .../state (...), scrub's own tcp state opts
  vector<ScrubOpt*> scrubOpts;
  string text1;  // label/tag/tagged text, af-to's af, route's verb,
                 // pooltype, source-hash's key
  string text2;
  bool negated = false;  // tagged '!', received-on '!'
  optional<std::int64_t> num1;
  optional<std::int64_t> num2;
  vector<RedirHost*> targets;   // redirect/route target(s)
  vector<RedirHost*> targets2;  // af-to's `to`
  Host* target = nullptr;       // divert-to's host
  PortSpec* portspec = nullptr;
  bool staticPort = false;
  bool stickyAddress = false;
  vector<string> words;      // set queue/set prio's 1-2 names or numbers
  vector<MacroRef*> macros;  // tag/tagged/received-on/set queue names
};

struct Protospec : cursiv::Extends<cursiv::AstNode> {
  vector<string> protos;
  vector<MacroRef*> macros;
};

struct LogOpt : cursiv::Extends<cursiv::AstNode> {
  string_view kind;           // all, matches, user, to
  string iface;               // kind == "to"
  MacroRef* macro = nullptr;  // instead of `iface`
};

struct Rule : cursiv::Extends<cursiv::AstNode> {
  vector<RuleModifier> modifiers;
  string_view action;       // pass, match, block, scrub
  string_view blockReturn;  // drop/return/return-rst/return-icmp/return-icmp6
  optional<std::int64_t> returnTtl;
  string returnIcmpCode1;
  string returnIcmpCode2;
  MacroRef* returnIcmpMacro1 = nullptr;  // instead of `returnIcmpCode1`
  MacroRef* returnIcmpMacro2 = nullptr;  // instead of `returnIcmpCode2`
  string_view direction;                 // in, out
  bool log() const { return has_modifier(modifiers, RuleModifier::log); }
  vector<LogOpt*> logOpts;
  bool quick() const { return has_modifier(modifiers, RuleModifier::quick); }
  IfSpec* onIf = nullptr;
  optional<std::int64_t> onRdomain;
  string_view af;  // inet, inet6
  Protospec* proto = nullptr;
  Hosts* hosts = nullptr;
  vector<FilterOpt*> filterOpts;
};

struct AntispoofRule : cursiv::Extends<cursiv::AstNode> {
  bool log = false;
  bool quick = false;
  IfSpec* ifspec = nullptr;
  string_view af;
  string label;
};

struct TableAddr : cursiv::Extends<cursiv::AstNode> {
  bool negated = false;
  string text;                // hostname, self, ipv4 or ipv6 spelling
  MacroRef* macro = nullptr;  // instead of `text`
  IfSpec* ifspec = nullptr;   // the `{ ... }` interface-list form
  optional<std::int64_t> maskBits;
};

struct TableOpt : cursiv::Extends<cursiv::AstNode> {
  bool persist = false;
  bool constFlag = false;
  bool counters = false;
  string file;               // the `file` clause, unquoted
  vector<TableAddr*> addrs;  // the `{ ... }` clause
};

struct TableRule : cursiv::Extends<cursiv::AstNode> {
  string name;
  vector<TableOpt*> opts;
};

struct Bandwidth : cursiv::Extends<cursiv::AstNode> {
  double value = 0;
  string_view unit;  // K, M, G
  optional<double> burstValue;
  string_view burstUnit;
  optional<std::int64_t> burstMs;
};

struct QueueOpt : cursiv::Extends<cursiv::AstNode> {
  string_view
      kind;  // bandwidth, min, max, parent, default, flows, quantum, qlimit
  Bandwidth* bw = nullptr;
  string text;  // parent's name
  optional<std::int64_t> num;
};

struct QueueRule : cursiv::Extends<cursiv::AstNode> {
  string name;
  string iface;
  MacroRef* macro = nullptr;  // instead of `iface`
  vector<QueueOpt*> opts;
};

struct AnchorRule : cursiv::Extends<cursiv::AstNode> {
  string name;  // unquoted when written as a QUOTED_STRING
  string_view direction;
  bool quick = false;
  IfSpec* onIf = nullptr;
  string_view af;
  Protospec* proto = nullptr;
  Hosts* hosts = nullptr;
  vector<FilterOpt*> filterOpts;
  bool opensBlock = false;
};

using Line =
    std::variant<Option*, Rule*, AntispoofRule*, QueueRule*, AnchorRule*,
                 AnchorClose*, LoadAnchor*, TableRule*, Include*, Var*>;

struct File : cursiv::Extends<cursiv::AstNode> {
  vector<Line> lines;
};

}  // namespace pf::ast
