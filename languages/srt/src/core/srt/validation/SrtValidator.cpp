#include "srt/validation/SrtValidator.hpp"

#include <charconv>
#include <cstdint>
#include <memory>
#include <string_view>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "srt/CoreServices.hpp"

namespace srt {

void SrtValidator::checkSubtitle(const ast::Subtitle& n,
                                 cursiv::ValidationAcceptor& a) const {
  for (auto time : {n.start, n.end}) {
    while (!time.empty()) {
      const auto begin = time.find_first_of("+-0123456789");
      if (begin == std::string_view::npos) break;
      time.remove_prefix(begin);
      const auto* first = time.data() + (time.front() == '+');
      std::int32_t value;
      const auto [ptr, ec] =
          std::from_chars(first, time.data() + time.size(), value);
      if (ptr == first) break;
      const auto length = ptr - time.data();
      if (ec == std::errc::result_out_of_range)
        a.error(n, "A timestamp component must fit a signed 32-bit integer.")
            .range(a.spanOfName(time.substr(0, length), n));
      time.remove_prefix(length);
    }
  }
}

void register_validation_checks(SrtCoreServices& services) {
  using V = SrtValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry->registerChecks<&V::checkSubtitle>(
      *services.validator);
}

}  // namespace srt
