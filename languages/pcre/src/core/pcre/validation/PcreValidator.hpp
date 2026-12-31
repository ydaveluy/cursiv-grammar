#pragma once

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/utils/DocumentCache.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"
#include "pcre/ast.hpp"

namespace pcre {
class PcreValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;
  void checkPattern(const ast::Pcre&, cursiv::ValidationAcceptor&) const;
  void checkOption(const ast::OptionSetting&,
                   cursiv::ValidationAcceptor&) const;
  void checkQuantified(const ast::Quantified&,
                       cursiv::ValidationAcceptor&) const;
  void checkLiteral(const ast::Literal&, cursiv::ValidationAcceptor&) const;
  void checkClass(const ast::CharacterClass&,
                  cursiv::ValidationAcceptor&) const;
  void checkClassType(const ast::CharacterType&,
                      cursiv::ValidationAcceptor&) const;
  void checkRange(const ast::CharacterClassRange&,
                  cursiv::ValidationAcceptor&) const;
  void checkPosix(const ast::PosixCharacterClass&,
                  cursiv::ValidationAcceptor&) const;
  void checkGroup(const ast::Group&, cursiv::ValidationAcceptor&) const;
  void checkCallout(const ast::Callout&, cursiv::ValidationAcceptor&) const;
  void checkVerb(const ast::BacktrackingControl&,
                 cursiv::ValidationAcceptor&) const;

 private:
  struct StartOptions {
    std::size_t end = 0;
    bool utf = false;
  };
  StartOptions startOptions(const cursiv::Document& document) const;
  cursiv::DocumentCache<StartOptions> _startOptions{shared};
};
struct PcreCoreServices;
void register_validation_checks(PcreCoreServices& services);
}  // namespace pcre
