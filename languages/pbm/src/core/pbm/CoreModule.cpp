#include <memory>
#include <string>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "cursiv/syntax-tree/SourceTranslation.hpp"
#include "pbm/CoreServices.hpp"
#include "pbm/Frames.hpp"
#include "pbm/generated/Pbm/Module.hpp"
#include "pbm/validation/PbmValidator.hpp"

namespace pbm {
namespace {

// Prefix ambiguous rasters with their byte count. The P4! token selects
// the length-prefixed scanner without reserving any pixel value.
class FrameTranslator final : public cursiv::SourceTranslator {
 public:
  void translate(std::string_view, std::string_view source,
                 cursiv::SourceTranslation& out,
                 const cursiv::CancellationToken& token) const override {
    if (source.starts_with("P1") && source.find("P4") == source.npos) return;
    auto text = source;
    while (text.starts_with("P4") || text.starts_with("P1")) {
      cursiv::throwIfCancelled(token);
      const bool binary = text[1] == '4';
      text.remove_prefix(2);
      const auto header = source.size() - text.size();
      if (binary && text.starts_with('!')) {
        out.error(header, header + 1, "Invalid PBM width.");
        return;
      }
      const auto count = detail::rasterSize(text, binary);
      if (!count || *count > text.size()) return;
      if (!binary) {
        while (true) {
          const auto at = text.find_first_of("#P");
          if (at == text.npos) return;
          text.remove_prefix(at);
          if (text.front() == 'P') break;
          detail::separator(text);
        }
        continue;
      }
      const auto at = detail::nextFrame(text, *count);
      if (at == text.npos) return;
      if (at != 0 && detail::raster(text) != at) {
        out.replace(header, header, "!");
        const auto start = source.size() - text.size();
        out.replace(start, start, std::to_string(at) + ":");
      }
      text.remove_prefix(at);
    }
  }
};

}  // namespace

void install_core_module(PbmCoreServices& services) {
  pbm::generated::Pbm::installGeneratedModule(services);
  services.sourceTranslator = std::make_unique<FrameTranslator>();
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace pbm
