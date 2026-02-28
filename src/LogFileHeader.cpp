#include "logging/LogFileHeader.hpp"

namespace logging {

// Header is packed; size() is sizeof(LogFileHeader)
static_assert(LogFileHeader::size() == sizeof(LogFileHeader), "LogFileHeader size mismatch");

}  // namespace logging
