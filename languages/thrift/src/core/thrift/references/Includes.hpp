#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "cursiv/workspace/Document.hpp"

namespace thrift {

// The name of a file without its folders and extension. A file that includes
// it writes it before the names it declares: `shared.Type`.
[[nodiscard]] std::string_view programName(std::string_view path);

// The URIs of the files that `document` includes, whether they exist or not.
// With a `name`, only those that `name` starts with.
[[nodiscard]] std::vector<std::string> includedFiles(
    const cursiv::Document& document, std::string_view name);

}  // namespace thrift
