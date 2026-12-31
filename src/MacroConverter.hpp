#pragma once

#include <Geode/Geode.hpp>
#include <asp/fs.hpp>

#include <optional>
#include <string>
#include <vector>

namespace diteb::macro {
	/// The folder the converter reads from: the `macro_input_dir` setting when it points at a
	/// real folder (the Browse button in the window fills it in), else `<save dir>/aml`.
	asp::fs::Path inputDir();

	/// Remembers `path` as the folder the converter reads from, so the next time the window
	/// opens it lists the `.aml` files that live there - no browsing needed.
	void setInputDir(std::string const& path);

	/// Forgets the custom folder and goes back to `<save dir>/aml`.
	void clearInputDir();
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

	/// Every `.aml` file in `dir`, sorted by name.
	std::vector<asp::fs::Path> listAmlFilesIn(asp::fs::Path const& dir);

	/// True when the `.cml` for this `.aml` exists and is not older than the source.
	bool hasFreshOutput(asp::fs::Path const& amlPath);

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
