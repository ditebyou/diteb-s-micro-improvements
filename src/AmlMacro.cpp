// Port of the AmelliaBot macro decoder from the "AML to CML Converter" mod.
// The constants, the model layout and the error messages are kept identical so a macro that
// converts in the web version converts here in exactly the same way.
#include "AmlMacro.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <string>

namespace diteb::macro {
namespace {

constexpr size_t kMaxInputs = 2'000'000;

[[noreturn]] void fail(const std::string& message) {
    throw std::runtime_error(message);
}

// Курсор по буферу файла. Семантика как в TS: payload заканчивается на end
// (перед CRC32), а byte() за границей отдаёт нули и всё равно двигает курсор.
struct Cursor {
    const uint8_t* data;
    size_t size;
    size_t end;
    size_t pos = 4; // заголовок "AML" + версия уже проверены вызывающим кодом

    uint8_t byte() {
        if (pos < end) return data[pos++];
        pos++;
        return 0;
    }

    uint64_t varint() {
        uint64_t value = 0;
        for (int shift = 0; shift < 70; shift += 7) {
            uint8_t b = byte();
            value |= static_cast<uint64_t>(b & 0x7f) << shift;
            if (b < 0x80) return value;
        }
        fail("Файл повреждён: слишком длинное число.");
    }

    double float64Le() {
        if (pos + 8 > size) fail("Файл повреждён: неожиданный конец файла.");
        uint64_t bits = 0;
        for (int i = 0; i < 8; i++) bits |= static_cast<uint64_t>(data[pos + i]) << (8 * i);
        pos += 8;
        double value;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    }
};

// Адаптивная вероятность из range-декодера: [p (12 бит), счётчик].
// В TS модели хранятся в Map<string, [p, n]>, ключи вида "p0", "b1:2", "d4",
// "L5:33", "m9_20:3". Все ключи конечны и малочисленны, поэтому держим их
// в плоском массиве с вычисляемыми индексами — без строк и аллокаций.
struct Model {
    int p = 2048;
    int n = 0;
};

constexpr int kModelCount = 2800;
// Раскладка индексов (диапазоны не пересекаются):
//   игрок:            lastPlayer (0..1)                                    -> 0..1
//   кнопка (дерево):  2 + lastButton * 4 + node, node 1..3, lastButton 0..3 -> 2..17
//   нажатие:          18 + ctx, ctx 0..5                                    -> 18..23
//   длина (дерево):   24 + group * 64 + node, node 1..63, group 0..11       -> 24..791
//   delta (дерево):   792 + (group * 41 + length) * 4 + node, node 1..3     -> 792..2759
constexpr int kPlayerBase = 0;
constexpr int kButtonBase = 2;
constexpr int kDownBase = 18;
constexpr int kLengthBase = 24;
constexpr int kModelledBase = 792;

// ---- range decoder (как в LZMA) ----
struct RangeDecoder {
    Cursor* cursor;
    Model models[kModelCount];
    uint32_t code = 0;
    uint32_t range = 0xFFFFFFFF;

    void init() {
        for (int i = 0; i < 5; i++) code = code * 256 + cursor->byte();
    }

    void normalize() {
        while (range < 0x1000000) {
            range <<= 8;
            code = code * 256 + cursor->byte();
        }
    }

    int bit(int index) {
        Model& m = models[index];
        uint32_t bound = (range >> 12) * static_cast<uint32_t>(m.p);
        int result;
        if (code < bound) {
            range = bound;
            result = 0;
            m.p += (4096 - m.p) / (m.n + 2);
        } else {
            code -= bound;
            range -= bound;
            result = 1;
            m.p -= m.p / (m.n + 2);
        }
        m.n = std::min(m.n + 1, 30);
        normalize();
        return result;
    }

    uint32_t direct(int bits) {
        uint32_t value = 0;
        for (int i = 0; i < bits; i++) {
            range >>= 1;
            uint32_t b = 0;
            if (code >= range) {
                code -= range;
                b = 1;
            }
            value = value * 2 + b;
            normalize();
        }
        return value;
    }

    // Дерево кнопок: 2 бита, старший бит — первым (как tree() в TS).
    int treeButton(int lastButton) {
        int node = 1;
        for (int i = 0; i < 2; i++) {
            node = node * 2 + bit(kButtonBase + lastButton * 4 + node);
        }
        return node - 4;
    }

    // Дерево длин: 6 бит.
    int treeLength(int group) {
        int node = 1;
        for (int i = 0; i < 6; i++) {
            node = node * 2 + bit(kLengthBase + group * 64 + node);
        }
        return node - 64;
    }

    // Дерево старших битов delta: modelled бит (1 или 2).
    int treeModelled(int group, int length, int modelled) {
        int node = 1;
        for (int i = 0; i < modelled; i++) {
            node = node * 2 + bit(kModelledBase + (group * 41 + length) * 4 + node);
        }
        return node - (1 << modelled);
    }
};

} // namespace

uint32_t crc32(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int k = 0; k < 8; k++) {
            crc = (crc >> 1) ^ (0xEDB88320u & static_cast<uint32_t>(-static_cast<int32_t>(crc & 1)));
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

Macro parseAml(const std::vector<uint8_t>& data) {
    if (data.size() < 8 || data[0] != 0x41 || data[1] != 0x4D || data[2] != 0x4C) {
        fail("Это не AML-макрос: в начале файла нет подписи «AML».");
    }
    if (data[3] != 3) {
        fail("Версия AML " + std::to_string(data[3]) +
             " не поддерживается (нужна 3). Перезапиши макрос в свежем AmelliaBot.");
    }
    size_t end = data.size() - 4;
    uint32_t storedCrc = 0;
    for (int i = 0; i < 4; i++) storedCrc |= static_cast<uint32_t>(data[end + i]) << (8 * i);
    if (crc32(data.data(), end) != storedCrc) {
        fail("Файл повреждён или обрезан: не сходится контрольная сумма.");
    }

    Cursor cursor{data.data(), data.size(), end, 4};

    double tps;
    if (cursor.byte() == 1) {
        tps = static_cast<double>(cursor.varint());
    } else {
        tps = cursor.float64Le();
    }
    uint64_t seed = cursor.varint();
    uint64_t countRaw = cursor.varint();
    if (countRaw > kMaxInputs) fail("Файл повреждён: неправдоподобно много нажатий.");
    size_t count = static_cast<size_t>(countRaw);

    RangeDecoder dec;
    dec.cursor = &cursor;
    dec.init();

    Macro macro;
    macro.tps = tps;
    macro.seed = seed;
    macro.inputs.reserve(count);

    int64_t frame = 0;
    int lastPlayer = 0;
    int lastButton[2] = {0, 0};
    int lastDown[6] = {0};

    for (size_t i = 0; i < count; i++) {
        int player = dec.bit(kPlayerBase + lastPlayer);
        int button = dec.treeButton(lastButton[player]) + 1;
        if (button > 3) fail("Файл повреждён: неизвестная кнопка.");
        int ctx = 3 * player + button - 1;
        int down = dec.bit(kDownBase + ctx) ^ lastDown[ctx];
        int group = ctx + 6 * down;
        int length = dec.treeLength(group);
        if (length > 40) fail("Файл повреждён: слишком большой интервал.");

        int64_t delta = 0;
        if (length > 0) {
            int modelled = std::min(2, length - 1);
            int top = modelled ? dec.treeModelled(group, length, modelled) : 0;
            int rest = length - 1 - modelled;
            delta = static_cast<int64_t>(
                (static_cast<uint64_t>((1 << modelled) | top) << rest) +
                (rest ? dec.direct(rest) : 0));
        }
        frame += delta;
        macro.inputs.push_back(MacroInput{frame, button, down == 1, player == 1});
        lastPlayer = player;
        lastButton[player] = button;
        lastDown[ctx] = down;
    }

    return macro;
}

}
