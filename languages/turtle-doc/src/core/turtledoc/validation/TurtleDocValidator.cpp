#include "turtledoc/validation/TurtleDocValidator.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/utils/Utf8.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"
#include "turtledoc/CoreServices.hpp"

namespace turtledoc {

namespace {

std::string_view spelling(const cursiv::AstNode& node, std::string_view source,
                          cursiv::ValidationAcceptor& accept) {
  const auto span = accept.spanOf(node);
  return span.begin <= span.end && span.end <= source.size()
             ? source.substr(span.begin, span.end - span.begin)
             : std::string_view{};
}

constexpr std::string_view kHex = "0123456789abcdefABCDEF";
constexpr std::string_view kDigits = "0123456789";

constexpr std::string_view kIpFutureChars =
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-._~!$&'()*+"
    ",;=:";
constexpr auto kPlainIriByte = [] {
  std::array<bool, 256> allowed{};
  for (const char c : kIpFutureChars)
    allowed[static_cast<unsigned char>(c)] = true;
  allowed['/'] = allowed['@'] = true;
  return allowed;
}();

bool validIpLiteral(std::string_view host) {
  if (host.starts_with('v') || host.starts_with('V')) {
    const auto dot = host.find('.');
    return dot != host.npos && dot > 1 && dot + 1 < host.size()
           && host.substr(1, dot - 1).find_first_not_of(kHex) == host.npos
           && host.substr(dot + 1).find_first_not_of(kIpFutureChars)
                  == host.npos;
  }
  bool compressed = host.starts_with("::");
  if (compressed) host.remove_prefix(2);
  unsigned groups = 0;
  while (!host.empty()) {
    const auto colon = host.find(':');
    const auto group = host.substr(0, colon);
    if (colon == host.npos && group.find('.') != host.npos) {
      for (int i = 0; i < 4; ++i) {
        const auto dot = host.find('.');
        if ((dot == host.npos) != (i == 3)) return false;
        const auto octet = host.substr(0, dot);
        if (octet.empty() || octet.size() > 3
            || octet.find_first_not_of(kDigits) != octet.npos
            || (octet.size() > 1 && octet.front() == '0')
            || (octet.size() == 3 && octet > "255"))
          return false;
        if (i != 3) host.remove_prefix(dot + 1);
      }
      groups += 2;
      break;
    }
    if (group.empty() || group.size() > 4
        || group.find_first_not_of(kHex) != group.npos)
      return false;
    ++groups;
    if (colon == host.npos) break;
    host.remove_prefix(colon + 1);
    if (host.empty()) return false;
    if (host.front() == ':') {
      if (compressed) return false;
      compressed = true;
      host.remove_prefix(1);
    }
  }
  return compressed ? groups < 8 : groups == 8;
}

// How long the scheme of an IRI is, or npos for a relative one.
std::size_t schemeLength(std::string_view iri) {
  const auto end = iri.find_first_of(":/?#");
  return end != iri.npos && iri[end] == ':' ? end : iri.npos;
}

bool validScheme(std::string_view iri) {
  const auto length = schemeLength(iri);
  if (length == iri.npos) return true;
  const auto alpha = [](char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
  };
  return length != 0 && alpha(iri.front()) &&
         std::ranges::all_of(iri.substr(1, length - 1), [&](char c) {
           return alpha(c) || (c >= '0' && c <= '9') || c == '+' || c == '-' ||
                  c == '.';
         });
}

// Check the authority separately from the path, query and fragment.
bool validIriCharacters(std::string_view iri) {
  auto rest = iri;
  if (const auto length = schemeLength(iri); length != iri.npos)
    rest.remove_prefix(length + 1);
  auto open = iri.npos;
  auto close = iri.npos;
  if (rest.starts_with("//")) {
    rest.remove_prefix(2);
    const auto end = std::min({rest.find('/'), rest.find('?'), rest.find('#')});
    auto host = rest.substr(0, end);
    const auto at = host.find('@');
    if (at != host.npos) {
      host.remove_prefix(at + 1);
      if (host.find('@') != host.npos) return false;
    }
    if (host.starts_with('[')) {
      const auto end = host.find(']');
      if (end == host.npos || !validIpLiteral(host.substr(1, end - 1)))
        return false;
      open = host.data() - iri.data();
      close = open + end;
      host.remove_prefix(end + 1);
      if (!host.empty() && !host.starts_with(':')) return false;
    }
    const auto port = host.find(':');
    if (port != host.npos
        && host.substr(port + 1).find_first_not_of(kDigits) != host.npos)
      return false;
  }
  bool fragment = false, query = false;
  for (std::size_t i = 0; i < iri.size(); ++i) {
    const unsigned char c = iri[i];
    if (kPlainIriByte[c]) continue;
    if (c >= 0x80) {
      const auto width = cursiv::utf8Width(iri[i]);
      if (width > iri.size() - i) return false;
      std::uint32_t cp = c & (0x7f >> width);
      for (std::size_t j = 1; j < width; ++j) cp = (cp << 6) | (iri[++i] & 63);
      // U+FFFD stands for an escape that is reported on its own.
      if (cp < 0xa0 || (cp >= 0xfdd0 && cp <= 0xfdef)
          || (cp >= 0xfff0 && cp <= 0xfffc) || (cp & 0xffff) >= 0xfffe
          || (cp >= 0xe0000 && cp < 0xe1000))
        return false;
      if ((!query || fragment)
          && ((cp >= 0xe000 && cp <= 0xf8ff) || cp >= 0xf0000))
        return false;
      continue;
    }
    switch (c) {
      case '%':
        if (i + 2 >= iri.size() || kHex.find(iri[i + 1]) == kHex.npos
            || kHex.find(iri[i + 2]) == kHex.npos)
          return false;
        i += 2;
        break;
      case '?':
        query = true;
        break;
      case '#':
        if (fragment) return false;
        fragment = true;
        break;
      case '[':
        if (i != open) return false;
        break;
      case ']':
        if (i != close) return false;
        break;
      default:
        return false;
    }
  }
  return true;
}

// RFC 5646 syntax over the ASCII subtags already recognized by LANGTAG.
bool validLanguageTag(std::string_view tag) {
  if (tag.find('-') == tag.npos) return tag.size() >= 2 && tag.size() <= 8;
  const auto next = [&] {
    const auto end = tag.find('-');
    const auto part = tag.substr(0, end);
    tag.remove_prefix(end == tag.npos ? tag.size() : end + 1);
    return part;
  };
  const auto original = tag;
  const auto language = next();
  if (language.size() > 8) return false;
  const auto privateUse = [](std::string_view part) {
    return part == "x" || part == "X";
  };
  if (!privateUse(language)) {
    if (language.size() <= 3) {
      constexpr std::string_view irregular[] = {
          "en-gb-oed", "i-ami", "i-bnn",     "i-default", "i-enochian", "i-hak",
          "i-klingon", "i-lux", "i-mingo",   "i-navajo",  "i-pwn",      "i-tao",
          "i-tay",     "i-tsu", "sgn-be-fr", "sgn-be-nl", "sgn-ch-de"};
      for (const auto name : irregular)
        if (std::ranges::equal(original, name, [](char a, char b) {
              return a == b || (a >= 'A' && a <= 'Z' && a + ('a' - 'A') == b);
            }))
          return true;
      if (language.size() == 1) return false;
    }
    auto part = next();
    const auto letters = [&] {
      return part.find_first_of("0123456789") == part.npos;
    };
    if (language.size() <= 3)
      for (int n = 0; n < 3 && part.size() == 3 && letters(); ++n)
        part = next();
    if (part.size() == 4 && letters()) part = next();
    if ((part.size() == 2 && letters())
        || (part.size() == 3
            && part.find_first_not_of("0123456789") == part.npos))
      part = next();
    while ((part.size() >= 5 && part.size() <= 8)
           || (part.size() == 4 && part[0] >= '0' && part[0] <= '9'))
      part = next();
    while (part.size() == 1 && !privateUse(part)) {
      part = next();
      if (part.size() < 2) return false;
      while (part.size() >= 2 && part.size() <= 8) part = next();
    }
    if (part.empty()) return true;
    if (!privateUse(part) || tag.empty()) return false;
  }
  while (!tag.empty())
    if (next().size() > 8) return false;
  return true;
}

void checkValue(const cursiv::AstNode& node, std::string_view member,
                std::string_view value, std::string_view source,
                cursiv::ValidationAcceptor& accept) {
  const bool invalidIri =
      !cursiv::ast_cast<ast::RdfLiteral>(&node) &&
      !(validScheme(value) && validIriCharacters(value));
  // Invalid scalar escapes decode to U+FFFD. Locate them in the original text.
  if (!invalidIri && value.find("\xef\xbf\xbd") == value.npos) return;
  const auto span =
      accept.propertySpan(node, member, 0).value_or(accept.spanOf(node));
  if (span.begin > span.end || span.end > source.size()) return;
  if (invalidIri)
    accept.error(span, "Invalid character or escape in IRI.", "turtledoc.iri");
  const auto text = source.substr(span.begin, span.end - span.begin);
  for (std::size_t i = 0; i + 1 < text.size(); ++i) {
    if (text[i] != '\\') continue;
    const char kind = text[++i];
    if (kind != 'u' && kind != 'U') continue;
    const std::size_t digits = kind == 'u' ? 4 : 8;
    if (i + 1 + digits > text.size()) continue;
    std::uint32_t scalar = 0;
    const auto parsed = std::from_chars(
        text.data() + i + 1, text.data() + i + 1 + digits, scalar, 16);
    if (parsed.ec == std::errc{} && parsed.ptr == text.data() + i + 1 + digits
        && (scalar > 0x10ffff || (scalar >= 0xd800 && scalar <= 0xdfff))) {
      const auto begin = span.begin + static_cast<std::uint32_t>(i - 1);
      accept
          .error(node, "Unicode escape is not a Unicode scalar value",
                 "turtledoc.unicode-scalar")
          .range({begin, begin + static_cast<std::uint32_t>(digits + 2)});
    }
    i += digits;
  }
}

void check_term(const ast::Term* term, std::string_view source,
                cursiv::ValidationAcceptor& accept);

void check_properties(const ast::PredicateObjectList* properties,
                      std::string_view source,
                      cursiv::ValidationAcceptor& accept) {
  if (properties == nullptr) return;
  for (const ast::PredicateObject* const po : properties->items) {
    if (po == nullptr) continue;
    check_term(po->predicate, source, accept);
    for (const ast::Term* const object : po->objects)
      check_term(object, source, accept);
  }
}

void check_term(const ast::Term* term, std::string_view source,
                cursiv::ValidationAcceptor& accept) {
  if (term == nullptr) return;
  if (term->type == &cursiv::kAstTypeTag<ast::IriRef>) {
    const auto* iri = static_cast<const ast::IriRef*>(term);
    checkValue(*iri, "value", iri->value, source, accept);
  } else if (term->type == &cursiv::kAstTypeTag<ast::PrefixedTerm>) {
    const auto* name = static_cast<const ast::PrefixedTerm*>(term);
    if (name->local.find('\\') == name->local.npos) return;
    std::string expanded;
    if (const auto* decl = name->prefix.get<ast::PrefixDecl>())
      expanded = decl->iri;
    else if (const auto* decl = name->prefix.get<ast::SparqlPrefixDecl>())
      expanded = decl->iri;
    else
      return;
    for (const char c : name->local)
      if (c != '\\') expanded += c;
    if (!validIriCharacters(expanded))
      accept
          .error(*name, "Escaped local name expands to an invalid IRI.",
                 "turtledoc.expanded-iri")
          .property<&ast::PrefixedTerm::local>();
  } else if (term->type == &cursiv::kAstTypeTag<ast::BoolLit>) {
    const auto text = spelling(*term, source, accept);
    if (!text.empty() && text != "true" && text != "false")
      accept.error(*term, "Turtle booleans must be lowercase");
  } else if (term->type == &cursiv::kAstTypeTag<ast::Collection>) {
    for (const ast::Term* const item :
         static_cast<const ast::Collection*>(term)->items)
      check_term(item, source, accept);
  } else if (term->type == &cursiv::kAstTypeTag<ast::BlankNodePropertyList>) {
    check_properties(
        static_cast<const ast::BlankNodePropertyList*>(term)->properties,
        source, accept);
  } else if (const auto* literal = cursiv::ast_cast<ast::RdfLiteral>(term)) {
    checkValue(*literal, "value", literal->value, source, accept);
    if (!literal->lang.empty() && !validLanguageTag(literal->lang))
      accept
          .error(*literal, "Malformed BCP 47 language tag.",
                 "turtledoc.language-tag")
          .property<&ast::RdfLiteral::lang>();
    check_term(literal->datatype, source, accept);
  }
}

}  // namespace

void TurtleDocValidator::checkDocument(
    const ast::Document& document, cursiv::ValidationAcceptor& accept,
    const cursiv::CancellationToken& token) const {
  const auto* owner = document.getDocument();
  const std::string_view source =
      owner ? owner->textDocument().getText() : std::string_view{};
  for (const ast::Statement* const statement : document.statements) {
    cursiv::throwIfCancelled(token);
    if (statement == nullptr) continue;
    if (const auto* prefix = cursiv::ast_cast<ast::PrefixDecl>(statement)) {
      checkValue(*prefix, "iri", prefix->iri, source, accept);
      const auto text = spelling(*statement, source, accept);
      if (!text.empty() && !text.starts_with("@prefix"))
        accept.error(*statement, "use lowercase @prefix");
    } else if (const auto* base = cursiv::ast_cast<ast::BaseDecl>(statement)) {
      checkValue(*base, "iri", base->iri, source, accept);
      const auto text = spelling(*statement, source, accept);
      if (!text.empty() && !text.starts_with("@base"))
        accept.error(*statement, "use lowercase @base");
    } else if (const auto* prefix =
                   cursiv::ast_cast<ast::SparqlPrefixDecl>(statement)) {
      checkValue(*prefix, "iri", prefix->iri, source, accept);
    } else if (const auto* base =
                   cursiv::ast_cast<ast::SparqlBaseDecl>(statement)) {
      checkValue(*base, "iri", base->iri, source, accept);
    } else if (statement->type == &cursiv::kAstTypeTag<ast::Triples>) {
      const auto& triples = *static_cast<const ast::Triples*>(statement);
      check_term(triples.subject, source, accept);
      check_properties(triples.properties, source, accept);
      const auto* blank = cursiv::ast_cast<ast::BlankNode>(triples.subject);
      if (!triples.properties && !(blank && blank->label.empty())
          && !cursiv::ast_cast<ast::BlankNodePropertyList>(triples.subject))
        accept.error(triples,
                     "expected a predicate and object after the subject");
    }
  }
}

void register_validation_checks(TurtleDocCoreServices& services) {
  using V = TurtleDocValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerBeforeDocument(
      [validator = services.validator.get()](const cursiv::Document& document,
                                             cursiv::ValidationAcceptor& accept,
                                             const cursiv::CancellationToken&
                                                 token) {
        if (const auto* root = document.parseResult.valueAs<ast::Document>())
          validator->checkDocument(*root, accept, token);
      });
}

}  // namespace turtledoc
