#pragma once

#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <string>

#if __has_include("monocypher.h")
    #define SFAL_HAS_MONOCYPHER 1
    extern "C" {
        #include "monocypher.h"
    }
#else
    #define SFAL_HAS_MONOCYPHER 0
#endif

namespace sfal::licensing {

enum class LicenseStatus : uint8_t {
    Licensed = 0,
    TrialActive,
    TrialExpired
};

class SfalLicenseManager {
public:
    static constexpr const char* kProductId  = "evoforge";
    static constexpr int64_t     kTrialDays  = 7;
    static constexpr int64_t     kTrialSecs  = kTrialDays * 86400;
    static constexpr juce::int64 kMaxLicenseFileBytes = 16 * 1024; // 16 KB cap

    // XOR-masked 32-byte Ed25519 PUBLIC key (XOR your real public key byte-for-byte with kKeyMask).
    // Reconstructed only on the stack inside verifyLicenseFile() and wiped immediately after use.
    static constexpr std::array<uint8_t, 32> kKeyMask = {
        0xA7, 0x3C, 0x91, 0x5E, 0x24, 0xD8, 0x6B, 0x0F,
        0xC3, 0x4A, 0x82, 0x19, 0xE5, 0x76, 0x31, 0xBD,
        0x52, 0xF4, 0x1D, 0x68, 0x9A, 0x07, 0xCE, 0x43,
        0x88, 0x2F, 0xB6, 0x59, 0x71, 0xDA, 0x04, 0xEC
    };

    // Replace with (realEd25519PublicKey[i] ^ kKeyMask[i]). Currently encodes all-zero placeholder.
    static constexpr std::array<uint8_t, 32> kPublicKeyMasked = {
        0xA7, 0x3C, 0x91, 0x5E, 0x24, 0xD8, 0x6B, 0x0F,
        0xC3, 0x4A, 0x82, 0x19, 0xE5, 0x76, 0x31, 0xBD,
        0x52, 0xF4, 0x1D, 0x68, 0x9A, 0x07, 0xCE, 0x43,
        0x88, 0x2F, 0xB6, 0x59, 0x71, 0xDA, 0x04, 0xEC
    };

    // Compiled-in 32-byte key for keyed BLAKE2b MAC on .trial_state
    static constexpr std::array<uint8_t, 32> kTrialMacSalt = {
        0x53, 0x46, 0x41, 0x4C, 0x2D, 0x45, 0x76, 0x6F,
        0x50, 0x6F, 0x6C, 0x79, 0x2D, 0x54, 0x72, 0x69,
        0x61, 0x6C, 0x2D, 0x4D, 0x41, 0x43, 0x2D, 0x53,
        0x61, 0x6C, 0x74, 0x2D, 0x32, 0x30, 0x32, 0x36
    };

    SfalLicenseManager() = default;

    // Call once on startup (PluginProcessor constructor — Message/Main thread)
    void initialize() {
        auto licFile = getLicenseDirectory().getChildFile("evoforge.sfalic");
        if (licFile.existsAsFile() && verifyLicenseFile(licFile)) {
            status.store(LicenseStatus::Licensed, std::memory_order_release);
            return;
        }
        evaluateTrial();
    }

    // Call from UI when user selects a .sfalic file via FileChooser
    bool installLicenseFile(const juce::File& sourceFile) {
        if (!verifyLicenseFile(sourceFile))
            return false;

        auto dest = getLicenseDirectory().getChildFile("evoforge.sfalic");
        if (!sourceFile.copyFileTo(dest))
            return false;

        status.store(LicenseStatus::Licensed, std::memory_order_release);
        return true;
    }

    // Strictly lock-free — safe to call inside processBlock()
    inline bool isAuthorized() const noexcept {
        const auto s = status.load(std::memory_order_acquire);
        return s == LicenseStatus::Licensed || s == LicenseStatus::TrialActive;
    }

    inline LicenseStatus getStatus() const noexcept {
        return status.load(std::memory_order_acquire);
    }

    int getTrialDaysRemaining() const noexcept {
        return trialDaysRemaining.load(std::memory_order_acquire);
    }

    juce::String getLicensedOwner() const {
        return licensedOwner;
    }

    static juce::File getLicenseDirectory() {
        auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                       .getChildFile("Signal Forge Audio Labs")
                       .getChildFile("EvoForge");
        if (!dir.exists())
            dir.createDirectory();
        return dir;
    }

private:
    static void secureWipe(void* ptr, std::size_t size) noexcept {
#if SFAL_HAS_MONOCYPHER
        crypto_wipe(ptr, size);
#else
        volatile uint8_t* p = static_cast<volatile uint8_t*>(ptr);
        for (std::size_t i = 0; i < size; ++i)
            p[i] = 0;
#endif
    }

    static std::array<uint8_t, 32> reconstructPublicKey() noexcept {
        std::array<uint8_t, 32> key{};
        for (std::size_t i = 0; i < key.size(); ++i)
            key[i] = static_cast<uint8_t>(kPublicKeyMasked[i] ^ kKeyMask[i]);
        return key;
    }

#if SFAL_HAS_MONOCYPHER
    static std::array<uint8_t, 32> computeTrialMac(juce::int64 firstRun, juce::int64 lastSeen) {
        const juce::String msg = juce::String(firstRun) + ":" + juce::String(lastSeen);
        const auto* msgBytes = reinterpret_cast<const uint8_t*>(msg.toRawUTF8());
        std::array<uint8_t, 32> mac{};
        crypto_blake2b_keyed(mac.data(), mac.size(),
                             kTrialMacSalt.data(), kTrialMacSalt.size(),
                             msgBytes, msg.getNumBytesAsUTF8());
        return mac;
    }

    static bool verifyTrialMac(juce::int64 firstRun, juce::int64 lastSeen, const juce::String& hexMac) {
        if (hexMac.length() != 64)
            return false;

        juce::MemoryBlock decoded;
        if (decoded.loadFromHexString(hexMac) == false || decoded.getSize() != 32)
            return false;

        auto expected = computeTrialMac(firstRun, lastSeen);
        const int diff = crypto_verify32(expected.data(), static_cast<const uint8_t*>(decoded.getData()));
        secureWipe(expected.data(), expected.size());
        return diff == 0;
    }
#endif

    bool verifyLicenseFile(const juce::File& file) {
        // Strict 16 KB cap before reading into memory
        const juce::int64 fileSize = file.getSize();
        if (fileSize <= 0 || fileSize > kMaxLicenseFileBytes)
            return false;

#if !SFAL_HAS_MONOCYPHER
        juce::ignoreUnused(file);
        return false; // Drop monocypher.c/.h into third_party/monocypher/ to enable Ed25519 verification
#else
        juce::StringArray lines;
        file.readLines(lines);
        lines.removeEmptyStrings(true);
        if (lines.size() < 2)
            return false;

        juce::MemoryOutputStream payloadBytes;
        juce::MemoryOutputStream sigBytes;

        if (!juce::Base64::convertFromBase64(payloadBytes, lines[0].trim()))
            return false;
        if (!juce::Base64::convertFromBase64(sigBytes, lines[1].trim()))
            return false;

        if (sigBytes.getDataSize() != 64 || payloadBytes.getDataSize() == 0)
            return false;

        // Reconstruct XOR-masked Ed25519 public key on stack and wipe immediately after verify
        auto pubKey = reconstructPublicKey();
        const int valid = crypto_eddsa_check(
            static_cast<const uint8_t*>(sigBytes.getData()),
            pubKey.data(),
            static_cast<const uint8_t*>(payloadBytes.getData()),
            payloadBytes.getDataSize()
        );
        secureWipe(pubKey.data(), pubKey.size());

        if (valid != 0)
            return false;

        // Parse JSON payload and verify product ID
        const juce::String jsonText = juce::String::fromUTF8(
            static_cast<const char*>(payloadBytes.getData()),
            static_cast<int>(payloadBytes.getDataSize())
        );

        const auto parsed = juce::JSON::parse(jsonText);
        if (!parsed.isObject())
            return false;

        const juce::String product = parsed.getProperty("product", "").toString();
        if (product != kProductId && product != "all_access")
            return false;

        licensedOwner = parsed.getProperty("owner", "Licensed User").toString();
        return true;
#endif
    }

    void evaluateTrial() {
        auto trialFile = getLicenseDirectory().getChildFile(".trial_state");
        const juce::int64 now = static_cast<juce::int64>(juce::Time::getCurrentTime().toMilliseconds() / 1000);

        juce::int64 firstRun = now;
        juce::int64 lastSeen = now;

        if (trialFile.existsAsFile()) {
            const auto parsed = juce::JSON::parse(trialFile.loadFileAsString());
            if (parsed.isObject()) {
                firstRun = static_cast<juce::int64>(parsed.getProperty("f", juce::var(now)));
                lastSeen = static_cast<juce::int64>(parsed.getProperty("l", juce::var(now)));
#if SFAL_HAS_MONOCYPHER
                const juce::String macHex = parsed.getProperty("m", "").toString();
                if (macHex.isEmpty() || !verifyTrialMac(firstRun, lastSeen, macHex)) {
                    trialDaysRemaining.store(0, std::memory_order_release);
                    status.store(LicenseStatus::TrialExpired, std::memory_order_release);
                    return;
                }
#endif
            }
        }

        // Clock-rollback check (allow up to 1 hour of NTP/DST drift)
        if (now + 3600 < lastSeen) {
            trialDaysRemaining.store(0, std::memory_order_release);
            status.store(LicenseStatus::TrialExpired, std::memory_order_release);
            return;
        }

        const juce::int64 newLastSeen = std::max(lastSeen, now);
        const juce::int64 elapsed = std::max<juce::int64>(0, now - firstRun);
        const juce::int64 remainingSecs = static_cast<juce::int64>(kTrialSecs) - elapsed;

        // Persist updated tamper-evident trial state
        auto* obj = new juce::DynamicObject();
        obj->setProperty("f", juce::var(firstRun));
        obj->setProperty("l", juce::var(newLastSeen));
#if SFAL_HAS_MONOCYPHER
        auto mac = computeTrialMac(firstRun, newLastSeen);
        obj->setProperty("m", juce::String::toHexString(mac.data(), static_cast<int>(mac.size()), 0));
        secureWipe(mac.data(), mac.size());
#endif
        trialFile.replaceWithText(juce::JSON::toString(juce::var(obj), true));

        if (remainingSecs > 0) {
            const int daysLeft = static_cast<int>((remainingSecs + 86399) / 86400);
            trialDaysRemaining.store(daysLeft, std::memory_order_release);
            status.store(LicenseStatus::TrialActive, std::memory_order_release);
        } else {
            trialDaysRemaining.store(0, std::memory_order_release);
            status.store(LicenseStatus::TrialExpired, std::memory_order_release);
        }
    }

    std::atomic<LicenseStatus> status { LicenseStatus::TrialExpired };
    std::atomic<int>           trialDaysRemaining { 0 };
    juce::String               licensedOwner;
};

} // namespace sfal::licensing
