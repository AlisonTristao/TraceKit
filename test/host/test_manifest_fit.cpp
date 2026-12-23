// check_manifest_fit() against what a real btp::StaticNode does with the same
// catalogue: it must say "too large" exactly when the node sends nothing.

#include "protocol/ManifestFit.h"

#include <btp/node.hpp>

#include <cstdio>
#include <string>
#include <vector>

#include "check.h"

namespace {

constexpr std::size_t kScratch = 2048U;

struct CaptureConfig : btp::NodeConfig {
    std::size_t frames = 0U;
    CaptureConfig() {
        source_id = 0x11223344U;
        boot_id = 1U;
        transport = btp::kSerialTransport;
    }
    bool send(const std::uint8_t*, std::size_t) override {
        ++frames;
        return true;
    }
};

struct Capacities : btp::NodeCapacities {
    static const std::size_t ScratchBytes = kScratch;
    static const std::size_t CatalogTopics = 8U;
    static const std::size_t CatalogFields = 48U;
    static const std::size_t CatalogStringBytes = 1536U;
    static const std::size_t CatalogSourceInfo = 12U;
};

// `topics` topics of 6 fields each, with units, like the Medium preset holds.
struct Rig {
    CaptureConfig config;
    btp::NodeWith<Capacities> node{config};
    std::vector<std::string> names;

    explicit Rig(std::size_t topics) {
        names.reserve(topics * 7U);
        node.catalog().add_source_info("fw_version", "Firmware", "1.0.0");
        for (std::size_t t = 0U; t < topics; ++t) {
            names.push_back("topic_" + std::to_string(t));
            auto topic = node.catalog().topic(static_cast<std::uint16_t>(0x100U + t), 1U, names.back().c_str());
            for (int f = 0; f < 6; ++f) {
                names.push_back("field_" + std::to_string(f));
                topic.f32(names.back().c_str(), "m/s");
            }
            CHECK(topic.end() == btp::MessageError::Ok);
        }
        node.catalog().set_config_revision_auto();
        node.serve_catalog(static_cast<std::uint8_t>(btp::Role::Producer));
        node.begin();
        config.frames = 0U;
    }
};

void agrees_with_the_node() {
    bool saw_fit = false;
    bool saw_too_large = false;
    for (std::size_t topics = 1U; topics <= 8U; ++topics) {
        Rig rig(topics);
        std::size_t size = 0U;
        const auto fit = tracekit::check_manifest_fit(rig.node.catalog(), nullptr, kScratch, &size);
        rig.node.announce_catalog();
        const bool sent = rig.config.frames != 0U;
        CHECK((fit == tracekit::ManifestFit::Fits) == sent);
        CHECK((size != 0U) == sent);
        saw_fit = saw_fit || sent;
        saw_too_large = saw_too_large || !sent;
        std::printf("%zu topics: %zu bytes, %s\n", topics, size, sent ? "sent" : "not sent");
    }
    // Both sides of the limit were exercised.
    CHECK(saw_fit);
    CHECK(saw_too_large);
}

void limit_is_exact() {
    Rig rig(2U);
    std::size_t size = 0U;
    CHECK(tracekit::check_manifest_fit(rig.node.catalog(), "robot", kScratch, &size) ==
          tracekit::ManifestFit::Fits);
    const std::size_t exact = size;
    CHECK(tracekit::check_manifest_fit(rig.node.catalog(), "robot", exact, &size) ==
          tracekit::ManifestFit::Fits);
    CHECK(tracekit::check_manifest_fit(rig.node.catalog(), "robot", exact - 1U, &size) ==
          tracekit::ManifestFit::TooLarge);
    CHECK(size == 0U);
}

}  // namespace

int main() {
    agrees_with_the_node();
    limit_is_exact();
    return test_result("test_manifest_fit");
}
