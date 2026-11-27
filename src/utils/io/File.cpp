#include "File.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace swish::util::io {

std::vector<char> read_binary(const std::string& filepath) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(filepath, ec))
        throw std::runtime_error("io::read_binary: not a regular file: " + filepath);

    std::ifstream file(filepath, std::ios::ate | std::ios::binary);
    if (!file.is_open()) { throw std::runtime_error("failed to open file: " + filepath); }

    const std::streampos endPos = file.tellg();
    if (endPos < 0) { throw std::runtime_error("io::read_binary: failed to determine size: " + filepath); }

    const auto byteCount = static_cast<std::streamsize>(endPos);

    std::vector<char> buffer(static_cast<size_t>(byteCount));
    file.seekg(0);

    if (byteCount > 0) { file.read(buffer.data(), byteCount); }

    if (!file || file.gcount() != byteCount) {
        throw std::runtime_error("io::read_binary: partial read of " + filepath + " (expected " +
                                 std::to_string(byteCount) + " bytes)");
    }
    return buffer;
}
}  // namespace swish::util::io
