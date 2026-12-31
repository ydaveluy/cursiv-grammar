#include "pcre/validation/PcreValidator.hpp"

#include <algorithm>
#include <iterator>
#include <memory>
#include <optional>
#include <string_view>
#include <unordered_map>

#include "cursiv/text/unicode/UnicodeRanges.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "pcre/CoreServices.hpp"

namespace pcre {
namespace {
bool inClass(const cursiv::AstNode& node) {
  for (auto parent = node.parent; parent; parent = parent->parent)
    if (cursiv::ast_cast<ast::CharacterClass>(parent) ||
        cursiv::ast_cast<ast::ExtendedCharacterClass>(parent))
      return true;
  return false;
}
std::optional<unsigned> number(std::string_view text, unsigned base) {
  unsigned value = 0;
  bool found = false, tail = false;
  for (unsigned char c : text) {
    if (c == ' ' || c == '\t') {
      if (found) tail = true;
      continue;
    }
    unsigned digit = c >= '0' && c <= '9'   ? c - '0'
                     : c >= 'a' && c <= 'f' ? c - 'a' + 10
                     : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                            : 99;
    if (tail || digit >= base || value > (0xffffffffu - digit) / base)
      return {};
    value = value * base + digit;
    found = true;
  }
  return found ? std::optional<unsigned>(value) : std::nullopt;
}
std::optional<unsigned> character(std::string_view text) {
  if (text.empty()) return {};
  if (text[0] != '\\') {
    unsigned char c = text[0];
    unsigned value = c;
    std::size_t length = 1;
    if (c >= 0xc0) {
      length = c < 0xe0 ? 2 : c < 0xf0 ? 3 : 4;
      value = c & (0x7f >> length);
    }
    if (text.size() != length) return {};
    for (std::size_t i = 1; i < length; ++i)
      value = (value << 6) | (static_cast<unsigned char>(text[i]) & 0x3f);
    return value;
  }
  if (text.size() < 2) return {};
  if (text[1] == 'x' || text[1] == 'o') {
    if (text.size() >= 4 && text[2] == '{' && text.back() == '}')
      return number(text.substr(3, text.size() - 4), text[1] == 'o' ? 8 : 16);
    if (text[1] == 'x') return number(text.substr(2), 16);
    return {};
  }
  if (text.starts_with("\\N{U+") && text.back() == '}')
    return number(text.substr(5, text.size() - 6), 16);
  if (text[1] >= '0' && text[1] <= '7') return number(text.substr(1), 8);
  if (text[1] == 'c' && text.size() == 3)
    return static_cast<unsigned char>(text[2] >= 'a' && text[2] <= 'z'
                                          ? text[2] - 'a' + 'A'
                                          : text[2]) ^
           0x40;
  if (text.size() != 2) return {};
  switch (text[1]) {
    case 'a':
      return 7;
    case 'b':
      return 8;
    case 'e':
      return 27;
    case 'f':
      return 12;
    case 'n':
      return 10;
    case 'r':
      return 13;
    case 't':
      return 9;
    default:
      return static_cast<unsigned char>(text[1]);
  }
}

bool isDirective(const ast::OptionSetting& option,
                 const cursiv::Document& document) {
  const auto& cst = document.parseResult.cst();
  return option.cstNodeId != cursiv::kNoNode &&
         cst.text().substr(cst[option.cstNodeId].begin, 2) == "(*";
}

struct CaptureFlags {
  bool duplicates = false;
  bool namedOnly = false;

  void apply(bool reset, std::string_view on, std::string_view off) {
    if (reset) namedOnly = false;
    if (on.find('J') != on.npos) duplicates = true;
    if (on.find('n') != on.npos) namedOnly = true;
    if (off.find('J') != off.npos) duplicates = false;
    if (off.find('n') != off.npos) namedOnly = false;
  }
};
}  // namespace

PcreValidator::StartOptions PcreValidator::startOptions(
    const cursiv::Document& document) const {
  return _startOptions.get(document.id, [&] {
    StartOptions options;
    const auto* root = document.parseResult.valueAs<ast::Pcre>();
    if (!root || !root->pattern || root->pattern->branches.empty() ||
        !root->pattern->branches.front())
      return options;
    std::string_view width;
    for (const auto* item : root->pattern->branches.front()->items) {
      const auto* setting = cursiv::ast_cast<ast::OptionSetting>(item);
      if (!setting || !isDirective(*setting, document)) break;
      if (setting->text.starts_with("UTF")) {
        const auto size = setting->text.substr(3);
        if (!size.empty()) {
          if (!width.empty() && size != width) break;
          width = size;
        }
        options.utf = true;
      }
      options.end = document.parseResult.cst()[setting->cstNodeId].end;
    }
    return options;
  });
}

void PcreValidator::checkOption(const ast::OptionSetting& node,
                                cursiv::ValidationAcceptor& accept) const {
  const auto& document = accept.document();
  if (isDirective(node, document) &&
      document.parseResult.cst()[node.cstNodeId].begin >=
          startOptions(document).end)
    accept
        .error(node,
               "Start directives must precede the pattern and use one "
               "character width",
               "pcre.start-option")
        .property<&ast::OptionSetting::text>();
}

void PcreValidator::checkPattern(const ast::Pcre& root,
                                 cursiv::ValidationAcceptor& accept) const {
  if (!root.pattern) return;
  // Scope computation records every named capture, including duplicates.
  const auto& document = accept.document();
  if (document.state >= cursiv::DocumentState::ComputedScopes &&
      document.localSymbols.size() < 2)
    return;
  std::unordered_map<std::string_view, std::size_t> numbers;
  std::unordered_map<std::size_t, std::string_view> names;
  std::size_t next = 1;
  const auto sequence = [&](auto&& self, const ast::Sequence* items,
                            CaptureFlags& flags) -> void {
    if (!items) return;
    for (const auto* item : items->items) {
      if (const auto* repeat = cursiv::ast_cast<ast::Quantified>(item))
        item = repeat->operand;
      if (const auto* setting = cursiv::ast_cast<ast::OptionSetting>(item)) {
        if (isDirective(*setting, document)) continue;
        const auto text = setting->text;
        const auto split = text.find('-');
        flags.apply(
            text.starts_with('^'), text.substr(0, split),
            split == text.npos ? std::string_view{} : text.substr(split + 1));
      } else if (const auto* group = cursiv::ast_cast<ast::Group>(item)) {
        if (!group->name.empty()) {
          const auto number = numbers.try_emplace(group->name, next).first;
          const auto name = names.try_emplace(next, group->name).first;
          if (name->second != group->name)
            accept
                .error(*group, "A capture number cannot have different names",
                       "pcre.capture-number")
                .property<&ast::Group::name>();
          else if (number->second != next && !flags.duplicates)
            accept
                .error(*group, "A duplicate capture name requires the J option",
                       "pcre.duplicate-name")
                .property<&ast::Group::name>();
          ++next;
        } else if (group->kind == ast::GroupKind::capturing &&
                   !flags.namedOnly) {
          ++next;
        }
        if (!group->body) continue;
        auto inner = flags;
        inner.apply(group->resetFlags, group->onFlags, group->offFlags);
        // Branch reset reuses the same capture numbers in each alternative.
        const auto start = next;
        auto high = next;
        for (const auto* branch : group->body->branches) {
          if (group->kind == ast::GroupKind::alt_group) next = start;
          self(self, branch, inner);
          high = std::max(high, next);
        }
        next = high;
      } else if (const auto* condition =
                     cursiv::ast_cast<ast::ConditionalPattern>(item)) {
        auto inner = flags;
        if (const auto* test =
                cursiv::ast_cast<ast::Group>(condition->conditionNode);
            test && test->body) {
          auto testFlags = flags;
          for (const auto* branch : test->body->branches)
            self(self, branch, testFlags);
        }
        self(self, condition->thenBranch, inner);
        self(self, condition->elseBranch, inner);
      }
    }
  };
  CaptureFlags flags;
  for (const auto* branch : root.pattern->branches)
    sequence(sequence, branch, flags);
}

void PcreValidator::checkQuantified(const ast::Quantified& node,
                                    cursiv::ValidationAcceptor& accept) const {
  if (node.kind == ast::QuantifierKind::range) {
    if (node.from > 65535)
      accept
          .error(node, "A repeat count cannot exceed 65535",
                 "pcre.repeat-limit")
          .property<&ast::Quantified::from>();
    if (node.to && *node.to > 65535)
      accept
          .error(node, "A repeat count cannot exceed 65535",
                 "pcre.repeat-limit")
          .property<&ast::Quantified::to>();
    if (node.to && *node.to < node.from)
      accept
          .error(node, "The maximum repeat count is smaller than the minimum",
                 "pcre.repeat-order")
          .property<&ast::Quantified::to>();
  }
  if (cursiv::ast_cast<ast::Anchor>(node.operand) ||
      cursiv::ast_cast<ast::MatchPointReset>(node.operand) ||
      cursiv::ast_cast<ast::OptionSetting>(node.operand) ||
      cursiv::ast_cast<ast::Callout>(node.operand))
    accept.error(node, "This item cannot be repeated", "pcre.repeat-target")
        .property<&ast::Quantified::operand>();
}
void PcreValidator::checkLiteral(const ast::Literal& node,
                                 cursiv::ValidationAcceptor& accept) const {
  auto text = std::string_view(node.text);
  if (text.size() < 2 || text[0] != '\\') return;
  bool invalid = false;
  const bool namedCode = text.starts_with("\\N{U+");
  if (text[1] == 'x' || text[1] == 'o' || namedCode) {
    const auto value = character(text);
    if (!value) {
      invalid = true;
    } else if (namedCode || *value > 0xff) {
      const auto& document = accept.document();
      const bool utf = startOptions(document).utf;
      invalid = (namedCode && !utf) ||
                (utf &&
                 (*value > 0x10ffff || (*value >= 0xd800 && *value <= 0xdfff)));
    }
  } else if (text[1] == 'c')
    invalid = text.size() != 3 || static_cast<unsigned char>(text[2]) >= 128;
  else if ((text[1] >= 'A' && text[1] <= 'Z') ||
           (text[1] >= 'a' && text[1] <= 'z'))
    invalid =
        std::string_view("abefnrt").find(text[1]) == std::string_view::npos &&
        !(inClass(node) && (text[1] == 'g' || text[1] == 'k'));
  if (invalid)
    accept
        .error(node,
               "This escape is incomplete or unsupported in PCRE2 default mode",
               "pcre.escape")
        .property<&ast::Literal::text>();
}
void PcreValidator::checkClass(const ast::CharacterClass& node,
                               cursiv::ValidationAcceptor& accept) const {
  if (node.atoms.empty())
    accept.error(node, "A character class must contain an item",
                 "pcre.class-empty");
}
void PcreValidator::checkClassType(const ast::CharacterType& node,
                                   cursiv::ValidationAcceptor& accept) const {
  if (inClass(node) && (node.text == "\\N" || node.text == "\\R" ||
                        node.text == "\\X" || node.text == "\\C"))
    accept
        .error(node, "This escape is not allowed in a character class",
               "pcre.class-escape")
        .property<&ast::CharacterType::text>();
}
void PcreValidator::checkRange(const ast::CharacterClassRange& node,
                               cursiv::ValidationAcceptor& accept) const {
  if (!node.from || !node.to) return;
  auto from = character(node.from->text), to = character(node.to->text);
  if (from && to && *from > *to)
    accept
        .error(node, "The end of a character range precedes its start",
               "pcre.class-range")
        .property<&ast::CharacterClassRange::to>();
}
void PcreValidator::checkPosix(const ast::PosixCharacterClass& node,
                               cursiv::ValidationAcceptor& accept) const {
  constexpr std::string_view names[] = {
      "alnum", "alpha", "ascii", "blank", "cntrl", "digit", "graph",
      "lower", "print", "punct", "space", "upper", "word",  "xdigit"};
  bool found = false;
  for (auto name : names) found |= name == node.name;
  if (!found)
    accept.error(node, "Unknown POSIX character class", "pcre.posix-name")
        .property<&ast::PosixCharacterClass::name>();
  if (!inClass(node))
    accept.error(node, "A POSIX class belongs inside a character class",
                 "pcre.posix-context");
}
namespace {
enum class Width { empty, consuming, unbounded };

bool lookbehind(ast::GroupKind kind) {
  return kind == ast::GroupKind::lookbehind ||
         kind == ast::GroupKind::neg_lookbehind ||
         kind == ast::GroupKind::non_atomic_lookbehind;
}

Width width(const ast::Node* node);

Width width(const ast::Sequence* sequence) {
  auto result = Width::empty;
  if (sequence)
    for (const auto* item : sequence->items) {
      const auto itemWidth = width(item);
      if (itemWidth == Width::unbounded) return itemWidth;
      if (itemWidth == Width::consuming) result = itemWidth;
    }
  return result;
}

Width width(const ast::Alternation* alternation) {
  auto result = Width::empty;
  if (alternation)
    for (const auto* branch : alternation->branches) {
      const auto branchWidth = width(branch);
      if (branchWidth == Width::unbounded) return branchWidth;
      if (branchWidth == Width::consuming) result = branchWidth;
    }
  return result;
}

Width width(const ast::Node* node) {
  if (const auto* group = cursiv::ast_cast<ast::Group>(node)) {
    if (lookbehind(group->kind) || group->kind == ast::GroupKind::lookahead ||
        group->kind == ast::GroupKind::neg_lookahead ||
        group->kind == ast::GroupKind::non_atomic_lookahead)
      return Width::empty;
    return width(group->body);
  }
  if (const auto* repeated = cursiv::ast_cast<ast::Quantified>(node)) {
    if (repeated->kind == ast::QuantifierKind::range &&
        (repeated->to == 0 || (!repeated->hasComma && repeated->from == 0)))
      return Width::empty;
    const auto itemWidth = width(repeated->operand);
    if (itemWidth == Width::consuming &&
        (repeated->kind == ast::QuantifierKind::star ||
         repeated->kind == ast::QuantifierKind::plus ||
         (repeated->kind == ast::QuantifierKind::range && repeated->hasComma &&
          !repeated->to)))
      return Width::unbounded;
    return itemWidth;
  }
  if (const auto* condition = cursiv::ast_cast<ast::ConditionalPattern>(node))
    return std::max(width(condition->thenBranch), width(condition->elseBranch));
  if (const auto* type = cursiv::ast_cast<ast::CharacterType>(node))
    return type->text == "\\X" ? Width::unbounded : Width::consuming;
  if (cursiv::ast_cast<ast::Literal>(node) ||
      cursiv::ast_cast<ast::CharacterClass>(node) ||
      cursiv::ast_cast<ast::ExtendedCharacterClass>(node))
    return Width::consuming;
  // References have no local width; this check diagnoses provably unbounded
  // terms.
  return Width::empty;
}

bool startsWithDigit(std::string_view text) {
  if (text.empty()) return false;
  const auto lead = static_cast<unsigned char>(text.front());
  const std::size_t length = lead < 0x80   ? 1
                             : lead < 0xe0 ? 2
                             : lead < 0xf0 ? 3
                                           : 4;
  const auto first = character(text.substr(0, length));
  return first &&
         cursiv::unicode::within(cursiv::unicode::kNd,
                                 std::size(cursiv::unicode::kNd), *first);
}
}  // namespace

void PcreValidator::checkGroup(const ast::Group& node,
                               cursiv::ValidationAcceptor& accept) const {
  if (lookbehind(node.kind) && width(node.body) == Width::unbounded)
    accept
        .error(node, "The lookbehind must have a finite maximum match length.",
               "pcre.lookbehind-width")
        .property<&ast::Group::body>();
  if (node.kind != ast::GroupKind::named_angle &&
      node.kind != ast::GroupKind::named_quote &&
      node.kind != ast::GroupKind::named_python)
    return;
  if (node.name.empty() || node.name.size() > 128 || startsWithDigit(node.name))
    accept
        .error(node,
               "A group name must start with a letter or '_' and contain at "
               "most 128 bytes",
               "pcre.group-name")
        .property<&ast::Group::name>();
}
void PcreValidator::checkCallout(const ast::Callout& node,
                                 cursiv::ValidationAcceptor& accept) const {
  if (node.number && *node.number > 255)
    accept
        .error(node, "A callout number cannot exceed 255",
               "pcre.callout-number")
        .property<&ast::Callout::number>();
}
void PcreValidator::checkVerb(const ast::BacktrackingControl& node,
                              cursiv::ValidationAcceptor& accept) const {
  if ((node.verb.empty() || node.verb == "MARK") && node.name.empty())
    accept.error(node, "MARK needs a name", "pcre.mark-name");
}
void register_validation_checks(PcreCoreServices& services) {
  services.validator = std::make_unique<const PcreValidator>(services);
  using V = PcreValidator;
  services.validationRegistry->registerChecks<
      &V::checkPattern, &V::checkOption, &V::checkQuantified, &V::checkLiteral,
      &V::checkClass, &V::checkClassType, &V::checkRange, &V::checkPosix,
      &V::checkGroup, &V::checkCallout, &V::checkVerb>(*services.validator);
}
}  // namespace pcre
