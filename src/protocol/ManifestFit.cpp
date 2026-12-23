#include "protocol/ManifestFit.h"

#include <btp/messages.hpp>

#include <cstdint>
#include <cstring>
#include <memory>
#include <new>

namespace tracekit {

ManifestFit check_manifest_fit(const btp::Catalog& catalog, const char* source_name,
                               std::size_t max_size, std::size_t* size) noexcept {
    *size = 0U;
    const std::unique_ptr<std::uint8_t[]> buffer(new (std::nothrow) std::uint8_t[max_size]);
    if (!buffer) return ManifestFit::NoMemory;

    // Only what changes the size matters here: the format, the counts and
    // the name. The rest of the header is fixed-size.
    btp::ManifestHeader header{};
    header.status = static_cast<std::uint8_t>(btp::ResultStatus::Success);
    header.flags = btp::kManifestCatalogComplete;
    header.manifest_format_version =
        catalog.has_field_ranges() ? 3U : (catalog.has_source_info() ? 2U : 1U);
    header.config_revision = catalog.config_revision();
    header.described_source_id = 1U;
    header.described_boot_id = 1U;
    header.source_role = static_cast<std::uint8_t>(btp::Role::Producer);
    header.source_flags = btp::kSourceOnline;
    header.catalog_count = 1U;
    header.topic_count = static_cast<std::uint16_t>(catalog.topic_count());
    header.action_count = static_cast<std::uint16_t>(catalog.action_count());
    if (source_name != nullptr) {
        header.source_name = btp::ByteView{reinterpret_cast<const std::uint8_t*>(source_name),
                                           std::strlen(source_name)};
    }

    btp::ManifestWriter writer(buffer.get(), max_size);
    std::size_t written = 0U;
    if (writer.begin(header) != btp::MessageError::Ok ||
        (catalog.has_source_info() && catalog.write_source_info(&writer) != btp::MessageError::Ok) ||
        catalog.write_topics(&writer) != btp::MessageError::Ok ||
        catalog.write_actions(&writer) != btp::MessageError::Ok ||
        writer.finish(&written) != btp::MessageError::Ok) {
        return ManifestFit::TooLarge;
    }
    *size = written;
    return ManifestFit::Fits;
}

}  // namespace tracekit
