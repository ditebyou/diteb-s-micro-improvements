// .cml writer ported from the "AML to CML Converter" mod (itself a port of the web converter).
// The field order, the string scrambling and the bit format are kept identical.
#include "CmlWriter.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstring>
#include <iterator>
#include <string>

namespace diteb::macro {
namespace {

constexpr double kGameVersion = 2.2081; // как в веб-версии; для GD 2.2091 уточнить под версию xdBot
constexpr int64_t kSubtick = 1'000'000;

class BitWriter {
public:
    void bit(bool value) {
        m_acc = (m_acc << 1) | (value ? 1u : 0u);
        if (++m_count == 8) {
            m_out.push_back(static_cast<uint8_t>(m_acc));
            m_acc = 0;
            m_count = 0;
        }
    }

    void bits(uint32_t value, int count) {
        for (int i = count - 1; i >= 0; i--) bit((value >> i) & 1u);
    }

    void float32(float value) {
        uint32_t raw;
        std::memcpy(&raw, &value, sizeof(raw));
        bits(raw, 32);
    }

    void uint(uint64_t value) {
        do {
            uint64_t low = value % 128;
            value /= 128;
            bit(value > 0);
            bits(static_cast<uint32_t>(low), 7);
        } while (value > 0);
    }

    void integer(int64_t value) {
        uint(value >= 0 ? static_cast<uint64_t>(value) * 2
                        : static_cast<uint64_t>(-(value + 1)) * 2 + 1);
    }

    void text(const std::string& value) {
        uint(value.size());
        for (size_t i = 0; i < value.size(); i++) {
            uint32_t key = (static_cast<uint32_t>(i) * 0x3d + 0xa7 +
                            (static_cast<uint32_t>(i >> 1)) * 0x11) & 0xff;
            bits(static_cast<uint32_t>(static_cast<uint8_t>(value[i])) ^ key, 8);
        }
    }

    std::vector<uint8_t> finish() {
        std::vector<uint8_t> out = m_out;
        if (m_count) out.push_back(static_cast<uint8_t>((m_acc << (8 - m_count)) & 0xff));
        return out;
    }

private:
    std::vector<uint8_t> m_out;
    uint32_t m_acc = 0;
    int m_count = 0;
};

std::string jsonEscape(const std::string& value) {
    std::string out;
    out.reserve(value.size() + 2);
    for (unsigned char c : value) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            default:
                if (c < 0x20) {
                    const char* hex = "0123456789abcdef";
                    out += "\\u00";
                    out += hex[(c >> 4) & 0xf];
                    out += hex[c & 0xf];
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

std::string formatDouble(double value) {
    char buf[64];
    auto result = std::to_chars(buf, buf + sizeof(buf), value);
    return std::string(buf, result.ptr);
}

// gzip из stored-блоков DEFLATE (без сжатия). MTIME=0, как в веб-версии.
std::vector<uint8_t> gzipStored(const std::vector<uint8_t>& body) {
    std::vector<uint8_t> out;
    const uint8_t header[10] = {0x1f, 0x8b, 0x08, 0x00, 0, 0, 0, 0, 0, 0xff};
    out.insert(out.end(), std::begin(header), std::end(header));

    size_t offset = 0;
    if (body.empty()) {
        out.push_back(0x01); // BFINAL=1, BTYPE=00
        out.push_back(0); out.push_back(0);   // LEN
        out.push_back(0xff); out.push_back(0xff); // NLEN
    }
    while (offset < body.size()) {
        size_t chunk = std::min<size_t>(body.size() - offset, 65535);
        bool last = offset + chunk == body.size();
        out.push_back(last ? 0x01 : 0x00);
        out.push_back(static_cast<uint8_t>(chunk & 0xff));
        out.push_back(static_cast<uint8_t>((chunk >> 8) & 0xff));
        uint16_t nlen = static_cast<uint16_t>(~static_cast<uint16_t>(chunk));
        out.push_back(static_cast<uint8_t>(nlen & 0xff));
        out.push_back(static_cast<uint8_t>((nlen >> 8) & 0xff));
        out.insert(out.end(), body.begin() + static_cast<ptrdiff_t>(offset),
                   body.begin() + static_cast<ptrdiff_t>(offset + chunk));
        offset += chunk;
    }

    uint32_t crc = crc32(body.data(), body.size());
    uint32_t isize = static_cast<uint32_t>(body.size());
    for (int i = 0; i < 4; i++) out.push_back(static_cast<uint8_t>((crc >> (8 * i)) & 0xff));
    for (int i = 0; i < 4; i++) out.push_back(static_cast<uint8_t>((isize >> (8 * i)) & 0xff));
    return out;
}

} // namespace

PreparedInputs prepareInputs(const Macro& macro, const ConvertOptions& options) {
    PreparedInputs result;
    result.inputs.reserve(macro.inputs.size());
    bool held[2][4] = {};
    for (const auto& input : macro.inputs) {
        int player = input.player2 ? 1 : 0;
        bool validButton = input.button >= 0 && input.button < 4;
        // отпускание кнопки, которую никто не нажимал (рестарт, конец записи)
        if (options.cleanReleases && !input.down && validButton && !held[player][input.button]) {
            result.removed++;
            continue;
        }
        if (validButton) {
            if (input.down) held[player][input.button] = true;
            else held[player][input.button] = false;
        }
        MacroInput copy = input;
        copy.frame = std::max<int64_t>(0, input.frame + options.offset);
        result.inputs.push_back(copy);
    }
    return result;
}

std::vector<uint8_t> buildCmlBody(const std::vector<MacroInput>& inputs, double tps,
                                  const std::string& name, const std::string& author) {
    int64_t lastFrame = inputs.empty() ? 0 : inputs.back().frame;
    BitWriter w;
    w.text(author);
    w.text(""); // описание
    w.float32(static_cast<float>(lastFrame / tps)); // длительность
    w.float32(static_cast<float>(kGameVersion));
    w.float32(1.0f); // версия макроса
    w.float32(static_cast<float>(tps));
    w.integer(0);
    w.integer(0);
    w.bit(false);
    w.integer(lastFrame);
    w.text("xdBot");
    w.text("v2.7-Nako");
    w.uint(0); // seed
    w.text(name);

    w.uint(inputs.size());
    int64_t previous = 0;
    for (const auto& input : inputs) {
        int64_t subtick = input.frame * kSubtick;
        int64_t delta = subtick - previous;
        previous = subtick;
        if (delta == kSubtick) w.bit(true);
        else {
            w.bit(false);
            w.integer(delta);
        }
        w.bits((static_cast<uint32_t>(input.button) << 2) |
                   (input.player2 ? 2u : 0u) | (input.down ? 1u : 0u),
               8);
    }
    w.uint(0); // frame fixes нет
    return w.finish();
}

std::vector<uint8_t> buildCmlFile(const std::vector<MacroInput>& inputs, double tps,
                                  const std::string& name, const std::string& author) {
    std::vector<uint8_t> body = buildCmlBody(inputs, tps, name, author);
    std::vector<uint8_t> gzip = gzipStored(body);

    std::vector<uint8_t> file = {0xd7, 0x8a, 0x3e, 0x91, 7};
    uint64_t size = body.size();
    while (size >= 128) {
        file.push_back(static_cast<uint8_t>((size % 128) | 128));
        size /= 128;
    }
    file.push_back(static_cast<uint8_t>(size));
    file.insert(file.end(), gzip.begin(), gzip.end());
    return file;
}

std::string buildGdrJson(const std::vector<MacroInput>& inputs, double tps,
                         const std::string& name, const std::string& author) {
    int64_t lastFrame = inputs.empty() ? 0 : inputs.back().frame;
    std::string out = "{";
    out += "\"author\":\"" + jsonEscape(author) + "\",";
    out += "\"bot\":{\"name\":\"xdBot\",\"version\":\"v2.7-Nako\"},";
    out += "\"coins\":0,";
    out += "\"description\":\"\",";
    out += "\"duration\":" + formatDouble(static_cast<double>(lastFrame) / tps) + ",";
    out += "\"framerate\":" + formatDouble(tps) + ",";
    out += "\"gameVersion\":" + formatDouble(kGameVersion) + ",";
    out += "\"inputs\":[";
    for (size_t i = 0; i < inputs.size(); i++) {
        const auto& in = inputs[i];
        if (i) out += ",";
        out += "{\"2p\":";
        out += in.player2 ? "true" : "false";
        out += ",\"btn\":" + std::to_string(in.button);
        out += ",\"down\":";
        out += in.down ? "true" : "false";
        out += ",\"frame\":" + std::to_string(in.frame);
        out += ",\"subframe\":0}";
    }
    out += "],";
    out += "\"lastRecordedFrame\":" + std::to_string(lastFrame) + ",";
    out += "\"ldm\":false,";
    out += "\"level\":{\"id\":0,\"name\":\"" + jsonEscape(name) + "\"},";
    out += "\"seed\":0,";
    out += "\"version\":1}";
    return out;
}

}
