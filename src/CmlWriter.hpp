#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "AmlMacro.hpp"

namespace diteb::macro {

	struct ConvertOptions {
		int64_t offset = 1;       ///< xdBot counts one frame more than AmelliaBot
		bool cleanReleases = true; ///< drop release events for buttons nobody pressed
		std::string author;
	};

	struct PreparedInputs {
		std::vector<MacroInput> inputs;
		int removed = 0;
	};

	PreparedInputs prepareInputs(Macro const& macro, ConvertOptions const& options);

	// ---------- .cml version 7 (xdBot Nako) ----------

	/// The .cml body without header and gzip wrapper.
	std::vector<uint8_t> buildCmlBody(
		std::vector<MacroInput> const& inputs, double tps, std::string const& name,
		std::string const& author
	);

	/// A complete .cml file: header + gzip. The gzip is written from stored (uncompressed)
	/// DEFLATE blocks, which xdBot unpacks just fine and which avoids a zlib dependency.
	std::vector<uint8_t> buildCmlFile(
		std::vector<MacroInput> const& inputs, double tps, std::string const& name,
		std::string const& author
	);

	// ---------- fallback format: .gdr.json (not exposed in the UI) ----------

	std::string buildGdrJson(
		std::vector<MacroInput> const& inputs, double tps, std::string const& name,
		std::string const& author
	);
}
