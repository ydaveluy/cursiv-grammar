#include "pdn/validation/PdnValidator.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "pdn/CoreServices.hpp"

namespace pdn {

void PdnValidator::checkUniqueTags(const ast::Game& game,
                                   cursiv::ValidationAcceptor& accept) const {
  if (game.tags.size() < 2) return;
  std::unordered_map<std::string_view, const ast::Tag*> names;
  for (const auto* tag : game.tags) {
    if (!tag) continue;
    const auto [it, inserted] = names.try_emplace(tag->name, tag);
    if (inserted) continue;
    const std::string message = "Duplicate tag: " + std::string(tag->name);
    if (const auto* first = std::exchange(it->second, nullptr))
      accept.error(*first, message).property<&ast::Tag::name>();
    accept.error(*tag, message).property<&ast::Tag::name>();
  }
}

void PdnValidator::checkDocument(const ast::Document& document,
                                 cursiv::ValidationAcceptor& accept) const {
  if (document.games.empty())
    accept.error(document, "A PDN file needs a game.", "pdn.empty");
  for (std::size_t i = 1; i < document.games.size(); ++i)
    if (document.games[i - 1] && document.games[i] &&
        document.games[i - 1]->results.empty())
      accept.error(*document.games[i],
                   "A result marker or '*' is required between games.",
                   "pdn.separator");
}

void PdnValidator::checkVariation(const ast::Variation& variation,
                                  cursiv::ValidationAcceptor& accept) const {
  if (variation.items.empty())
    accept.error(variation, "A variation needs a body.", "pdn.variation");
}

void PdnValidator::checkResults(const ast::Game& game,
                                cursiv::ValidationAcceptor& accept) const {
  if (game.results.size() > 1)
    accept.error(game, "A game can have only one result marker.", "pdn.results")
        .property<&ast::Game::results>();
}

void register_validation_checks(PdnCoreServices& services) {
  using V = PdnValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry
      ->registerChecks<&V::checkUniqueTags, &V::checkDocument,
                       &V::checkVariation, &V::checkResults>(
          *services.validator);
}

}  // namespace pdn
