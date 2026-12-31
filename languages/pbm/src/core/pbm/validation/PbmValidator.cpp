#include "pbm/validation/PbmValidator.hpp"

#include "cursiv/validation/ValidationRegistry.hpp"
#include "pbm/Bitmap.hpp"
#include "pbm/CoreServices.hpp"
namespace pbm {
void PbmValidator::checkImage(const ast::Image& image,
                              cursiv::ValidationAcceptor& accept) const {
  const auto bitmap = validateBitmap(image);
  if (bitmap) return;
  auto diagnostic = accept.error(image, bitmap.message, bitmap.code);
  if (bitmap.code == "pbm.magic") {
    diagnostic.property<&ast::Image::magic>();
  } else if (bitmap.code == "pbm.dimension" && !dimension(image.width) &&
             !image.width.empty()) {
    diagnostic.property<&ast::Image::width>();
  } else if (bitmap.code == "pbm.dimension" && !image.height.empty()) {
    diagnostic.property<&ast::Image::height>();
  } else if (bitmap.code == "pbm.header" && !image.separator.empty()) {
    diagnostic.property<&ast::Image::separator>();
  } else if (bitmap.code == "pbm.trailing" && image.magic == "P4") {
    if (auto span = accept.propertySpan(image, "raster", 0)) {
      span->begin +=
          static_cast<cursiv::TextOffset>(bitmap.stride() * bitmap.height);
      diagnostic.range(*span);
    }
  } else if (bitmap.code == "pbm.trailing" &&
             image.table.size() > bitmap.pixelCount()) {
    diagnostic.property<&ast::Image::table>(bitmap.pixelCount());
  } else if (!image.raster.empty()) {
    diagnostic.property<&ast::Image::raster>();
  } else {
    const auto end = accept.spanOf(image).end;
    diagnostic.range({end, end});
  }
}
void PbmValidator::checkDocument(const ast::Document& doc,
                                 cursiv::ValidationAcceptor& accept) const {
  if (!doc.trailing.empty()) {
    auto range = accept.spanOf(doc);
    if (range.end - range.begin > 2) range.end = range.begin + 2;
    accept.error(range, "Expected a P1 or P4 bitmap.", "pbm.magic");
  } else if (doc.images.empty())
    accept.error(doc, "A PBM stream needs at least one image.", "pbm.empty");
}
void register_validation_checks(PbmCoreServices& services) {
  using V = PbmValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry
      ->registerChecks<&V::checkImage, &V::checkDocument>(*services.validator);
}
}  // namespace pbm
