#ifndef TRACEKIT_MANIFEST_FIT_H
#define TRACEKIT_MANIFEST_FIT_H

// Whether the served catalogue fits the message that carries it. btp::Node
// drops a MANIFEST_DATA larger than its buffer without an error, and
// TraceView then shows a connected device with no topics, so begin() checks
// it and says so. Portable, covered by test/host/test_manifest_fit.cpp.

#include <btp/catalog.hpp>

#include <cstddef>

namespace tracekit {

enum class ManifestFit : unsigned char {
    Fits,
    TooLarge,  ///< the catalogue needs more than `max_size` bytes
    NoMemory,  ///< the check itself could not allocate its buffer
};

/// Encodes the whole manifest, as btp::Node does, into a temporary buffer of
/// `max_size` bytes. `size` gets the encoded size when it fits, 0 otherwise.
ManifestFit check_manifest_fit(const btp::Catalog& catalog, const char* source_name,
                               std::size_t max_size, std::size_t* size) noexcept;

}  // namespace tracekit

#endif  // TRACEKIT_MANIFEST_FIT_H
