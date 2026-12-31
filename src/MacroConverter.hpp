#pragma once

#include <Geode/Geode.hpp>
#include <asp/fs.hpp>

#include <optional>
#include <string>
#include <vector>

namespace diteb::macro {
	/// `<save dir>/aml` - drop the `.aml` files here, they show up in the converter.
	asp::fs::Path inputDir();
	/// `<save dir>/output` - the converted `.cml` files are written here.
	asp::fs::Path outputDir();
	void ensureDirs();

	struct ConvertResult {
		double tps = 0.0;
		int clicks = 0;
		int events = 0;
		int removed = 0;
		std::string outputName;
	};

	/// Converts a single `.aml` file using the mod settings. Throws `std::runtime_error` with a
	/// readable message when the file cannot be read, parsed or written.
	ConvertResult convertFile(asp::fs::Path const& amlPath);

	/// Every `.aml` file in the input folder, sorted by name.
	std::vector<asp::fs::Path> listAmlFiles();

	struct AutoConvertSummary {
		int converted = 0;
		int failed = 0;
		std::vector<std::string> names;
	};

	/// Converts every `.aml` whose `.cml` is missing or older. Does nothing when the
	/// `macro_auto_convert` setting is off. The result is also queued for a notification.
	AutoConvertSummary autoConvertNewFiles();

	/// Takes the queued auto-convert notification text (if any) so the menu can show it.
	std::optional<std::pair<std::string, bool>> takeAutoConvertNotice();

	/// Human readable folder paths for the UI.
	std::string inputDirString();
	std::string outputDirString();
}
