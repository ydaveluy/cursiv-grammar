#include "xml/validation/XmlValidator.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"
#include "xml/CoreServices.hpp"

namespace xml {

void XmlValidator::checkCloseTagMatches(
    const ast::Element& element, cursiv::ValidationAcceptor& accept) const {
  if (element.closeName.empty() || element.closeName == element.name) return;
  const std::string message =
      "Closing tag </" + std::string(element.closeName) + "> does not match <" +
      std::string(element.name) + ">.";
  accept.error(element, message).property<&ast::Element::closeName>();
}

void XmlValidator::checkUniqueAttributes(
    const ast::Element& element, cursiv::ValidationAcceptor& accept) const {
  if (element.attributes.size() < 2) return;
  std::unordered_set<std::string_view> names;
  for (const auto* attribute : element.attributes)
    if (!names.insert(attribute->name).second)
      accept
          .error(*attribute, "An attribute may occur only once in a start tag.",
                 "xml.duplicate-attribute")
          .property<&ast::Attribute::name>();
}

void XmlValidator::checkDeclaration(const ast::Declaration& declaration,
                                    cursiv::ValidationAcceptor& accept) const {
  // XMLDecl is version, then optional encoding, then optional standalone.
  unsigned previous = 0;
  for (const auto* attribute : declaration.attributes) {
    const unsigned position = attribute->name == "version"      ? 1
                              : attribute->name == "encoding"   ? 2
                              : attribute->name == "standalone" ? 3
                                                                : 0;
    if (position == 0 || position <= previous ||
        (previous == 0 && position != 1))
      accept
          .error(
              *attribute,
              "Expected version, optional encoding, then optional standalone.",
              "xml.declaration-order")
          .property<&ast::Attribute::name>();
    previous = position;
    const auto value = attribute->value;
    bool valid = true;
    if (position == 1) {
      valid = value.starts_with("1.") && value.size() > 2;
      for (char c : value.substr(value.size() >= 2 ? 2 : value.size()))
        valid = valid && c >= '0' && c <= '9';
    } else if (position == 2) {
      const auto letter = [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
      };
      valid = !value.empty() && letter(value.front());
      for (char c : value)
        valid = valid && (letter(c) || (c >= '0' && c <= '9') || c == '.' ||
                          c == '_' || c == '-');
    } else if (position == 3) {
      valid = value == "yes" || value == "no";
    }
    if (!valid)
      accept
          .error(*attribute, "Invalid XML declaration value.",
                 "xml.declaration-value")
          .property<&ast::Attribute::value>();
  }
}

void XmlValidator::checkEntityReferences(
    const ast::Document& doc, cursiv::ValidationAcceptor& accept) const {
  const auto* document = doc.getDocument();
  if (!document || !doc.root || document->parseResult.cst().recovered()) return;
  const auto source = document->textDocument().getText();
  if (source.find('&') == source.npos) return;
  constexpr std::string_view space = " \t\r\n";
  const auto trim = [&](std::string_view text) {
    return text.substr(std::min(text.find_first_not_of(space), text.size()));
  };
  enum class Entity { Internal, External, Unparsed };
  std::unordered_map<std::string_view, Entity> entities;
  bool undeclaredMayBeExternal = false;
  for (auto dtd : doc.doctypes) {
    if (!dtd.starts_with("<!DOCTYPE")) continue;
    dtd = trim(dtd.substr(9));
    dtd =
        trim(dtd.substr(std::min(dtd.find_first_of(" \t\r\n[>"), dtd.size())));
    undeclaredMayBeExternal |=
        dtd.starts_with("SYSTEM") || dtd.starts_with("PUBLIC");
    // Keep internal general declarations and notice unexpanded parameter
    // references.
    while (!dtd.empty()) {
      const auto skip = [&](std::size_t prefix, std::string_view end) {
        const auto at = dtd.find(end, prefix);
        dtd.remove_prefix(at == dtd.npos ? dtd.size() : at + end.size());
      };
      if (dtd.starts_with("<!--")) {
        skip(4, "-->");
      } else if (dtd.starts_with("<?")) {
        skip(2, "?>");
      } else if (dtd.front() == '\'' || dtd.front() == '"') {
        skip(1, dtd.substr(0, 1));
      } else if (dtd.starts_with("<!ENTITY") && dtd.size() > 8 &&
                 space.find(dtd[8]) != space.npos) {
        dtd = trim(dtd.substr(8));
        const auto end = dtd.find_first_of(space);
        if (end != dtd.npos && end != 0 && !dtd.starts_with('%')) {
          const auto name = dtd.substr(0, end);
          dtd = trim(dtd.substr(end));
          if (dtd.starts_with('\'') || dtd.starts_with('"')) {
            entities.try_emplace(name, Entity::Internal);
          } else if (dtd.starts_with("SYSTEM") || dtd.starts_with("PUBLIC")) {
            const int literals = dtd.starts_with("PUBLIC") ? 2 : 1;
            dtd = trim(dtd.substr(6));
            for (int i = 0; i < literals; ++i) {
              if (!dtd.starts_with('\'') && !dtd.starts_with('"')) break;
              skip(1, dtd.substr(0, 1));
              dtd = trim(dtd);
            }
            entities.try_emplace(name, dtd.starts_with("NDATA")
                                           ? Entity::Unparsed
                                           : Entity::External);
          }
        }
      } else {
        if (dtd.starts_with('%')) {
          const auto end = dtd.find_first_of(" \t\r\n;[]<>%'\"", 1);
          undeclaredMayBeExternal |=
              end != dtd.npos && end > 1 && dtd[end] == ';';
        }
        dtd.remove_prefix(1);
      }
    }
  }
  if (undeclaredMayBeExternal) {
    bool standalone = false;
    if (doc.declaration)
      for (const auto* attribute : doc.declaration->attributes)
        standalone |=
            attribute->name == "standalone" && attribute->value == "yes";
    undeclaredMayBeExternal = !standalone;
  }

  const auto check = [&](std::string_view text, bool attribute) {
    for (auto at = text.find('&'); at != text.npos;) {
      const auto end = text.find(';', at + 1);
      if (end == text.npos) break;
      const auto name = text.substr(at + 1, end - at - 1);
      if (!name.starts_with('#') && name != "amp" && name != "lt" &&
          name != "gt" && name != "apos" && name != "quot") {
        const auto found = entities.find(name);
        const auto begin =
            static_cast<cursiv::TextOffset>(text.data() - source.data() + at);
        const auto past = static_cast<cursiv::TextOffset>(
            text.data() - source.data() + end + 1);
        const cursiv::TextRange range{begin, past};
        if (found == entities.end()) {
          if (!undeclaredMayBeExternal)
            accept.error(range, "Undeclared XML entity.",
                         "xml.undeclared-entity");
        } else if (found->second == Entity::Unparsed) {
          accept.error(range, "An unparsed entity cannot be referenced.",
                       "xml.unparsed-entity");
        } else if (attribute && found->second == Entity::External) {
          accept.error(range, "An attribute cannot reference an external entity.",
                       "xml.external-attribute");
        }
      }
      at = text.find('&', end + 1);
    }
  };
  std::vector<const ast::Element*> pending{doc.root};
  while (!pending.empty()) {
    const auto* element = pending.back();
    pending.pop_back();
    for (const auto* attribute : element->attributes) check(attribute->value, true);
    for (const auto& child : element->children) {
      if (const auto* nested = std::get_if<ast::Element*>(&child)) {
        if (*nested) pending.push_back(*nested);
      } else if (const auto text = std::get<std::string_view>(child);
                 text.starts_with('&')) {
        const auto offset =
            static_cast<std::size_t>(text.data() - source.data());
        if (offset < 9 || source.substr(offset - 9, 9) != "<![CDATA[")
          check(text, false);
      }
    }
  }
}

void register_validation_checks(XmlCoreServices& services) {
  using V = XmlValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry
      ->registerChecks<&V::checkCloseTagMatches, &V::checkUniqueAttributes,
                       &V::checkDeclaration, &V::checkEntityReferences>(
          *services.validator);
}

}  // namespace xml
