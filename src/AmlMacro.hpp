#pragma once

#include <cstdint>
#include <string>
#include <vector>

/// AmelliaBot (.aml) macro reading.
///
/// Ported from the standalone "AML to CML Converter" mod by ditebyou (originally a port of the
/// web converter), so the result in game is byte for byte the same.
namespace diteb::macro {

	struct MacroInput {
		int64_t frame = 0;
		int button = 1; ///< 1 = jump, 2 = left, 3 = right
		bool down = false;
		bool player2 = false;
	};

	struct Macro {
		double tps = 0.0;
		uint64_t seed = 0;
		std::vector<MacroInput> inputs;
	};

	uint32_t crc32(uint8_t const* data, size_t len);

	/// Reads an AmelliaBot macro (.aml, format version 3).
	///
	/// Header: "AML" 03 | tps mode | tps | seed | input count | range coder | CRC32.
	/// Throws `std::runtime_error` with a human readable reason when the file is not valid.
	Macro parseAml(std::vector<uint8_t> const& data);
}
