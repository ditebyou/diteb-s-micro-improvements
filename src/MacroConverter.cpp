#include "MacroConverter.hpp"

#include "AmlMacro.hpp"
#include "CmlWriter.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <utility>

using namespace geode::prelude;

namespace diteb::macro {
	namespace {
		constexpr char const* INPUT_FOLDER = "aml";
		constexpr char const* OUTPUT_FOLDER = "output";

		std::optional<std::pair<std::string, bool>> g_pendingNotice;

		//! paths are handled as plain strings here: `asp::fs::Path` only offers string views
		std::string fileNameOf(asp::fs::Path const& path) {
			auto full = path.string();
			auto slash = full.find_last_of("/\\");
			return slash == std::string::npos ? full : full.substr(slash + 1);
		}

		std::string stemOf(asp::fs::Path const& path) {
			auto name = fileNameOf(path);
			auto dot = name.find_last_of('.');
			return dot == std::string::npos ? name : name.substr(0, dot);
		}

		std::string lowerExtension(asp::fs::Path const& path) {
			auto name = fileNameOf(path);
			auto dot = name.find_last_of('.');
			if (dot == std::string::npos) return "";
			auto text = name.substr(dot);
			std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
				return static_cast<char>(std::tolower(c));
			});
			return text;
		}

		//! `.cml` is missing or older than the `.aml`
		bool needsConversion(asp::fs::Path const& amlPath) {
			auto outPath = outputDir() / (stemOf(amlPath) + ".cml");
			if (!asp::fs::exists(outPath)) return true;

			auto amlMeta = asp::fs::metadata(amlPath);
			auto outMeta = asp::fs::metadata(outPath);
			if (!amlMeta.isOk() || !outMeta.isOk()) return true;

			auto amlTime = amlMeta.unwrap().modifiedAt;
			auto outTime = outMeta.unwrap().modifiedAt;
			if (!amlTime || !outTime) return true;

			return *outTime < *amlTime;
		}
	}

	asp::fs::Path inputDir() {
		auto custom = Mod::get()->getSettingValue<std::string>("macro_input_dir");
		if (!custom.empty()) {
			asp::fs::Path path(custom);
			if (asp::fs::exists(path)) return path;
		}
		return Mod::get()->getSaveDir() / INPUT_FOLDER;
	}

	void setInputDir(std::string const& path) {
		Mod::get()->setSettingValue<std::string>("macro_input_dir", path);
	}

	void clearInputDir() {
		Mod::get()->setSettingValue<std::string>("macro_input_dir", std::string {});
	}

	asp::fs::Path outputDir() {
		return Mod::get()->getSaveDir() / OUTPUT_FOLDER;
	}

	void ensureDirs() {
		(void)asp::fs::createDirAll(inputDir());
		(void)asp::fs::createDirAll(outputDir());
	}

	std::string inputDirString() {
		return inputDir().string();
	}

	std::string outputDirString() {
		return outputDir().string();
	}

	std::vector<asp::fs::Path> listAmlFiles() {
		return listAmlFilesIn(inputDir());
	}

	bool hasFreshOutput(asp::fs::Path const& amlPath) {
		return !needsConversion(amlPath);
	}

	std::vector<asp::fs::Path> listAmlFilesIn(asp::fs::Path const& dir) {
		std::vector<asp::fs::Path> files;

		auto listing = asp::fs::iterDir(dir);
		if (!listing.isOk()) return files;

		auto iterator = std::move(listing).unwrap();
		while (auto item = iterator.next()) {
			if (!item->isOk()) continue;

			auto& entry = item->unwrap();
			if (!entry.isFile()) continue;
			if (lowerExtension(entry.path) != ".aml") continue;

			files.push_back(entry.path);
		}

		std::sort(files.begin(), files.end(), [](asp::fs::Path const& a, asp::fs::Path const& b) {
			return fileNameOf(a) < fileNameOf(b);
		});
		return files;
	}

	ConvertResult convertFile(asp::fs::Path const& amlPath) {
		auto data = asp::fs::read(amlPath);
		if (!data.isOk()) {
			throw std::runtime_error("Cannot read " + fileNameOf(amlPath));
		}

		auto macro = parseAml(data.unwrap());

		ConvertOptions options;
		options.offset = Mod::get()->getSettingValue<int64_t>("macro_frame_offset");
		options.cleanReleases = Mod::get()->getSettingValue<bool>("macro_clean_releases");
		options.author = Mod::get()->getSettingValue<std::string>("macro_author");

		auto prepared = prepareInputs(macro, options);
		ensureDirs();

		auto name = stemOf(amlPath);
		auto bytes = buildCmlFile(prepared.inputs, macro.tps, name, options.author);

		auto outPath = outputDir() / (name + ".cml");
		auto written = asp::fs::write(outPath, std::span<const uint8_t>(bytes.data(), bytes.size()));
		if (!written.isOk()) {
			throw std::runtime_error("Cannot write " + name + ".cml");
		}

		ConvertResult result;
		result.tps = macro.tps;
		result.removed = prepared.removed;
		result.events = static_cast<int>(prepared.inputs.size());
		for (auto const& input : prepared.inputs) {
			if (input.down) result.clicks++;
		}
		result.outputName = name + ".cml";
		return result;
	}

	AutoConvertSummary autoConvertNewFiles() {
		AutoConvertSummary summary;
		ensureDirs();

		if (!Mod::get()->getSettingValue<bool>("macro_auto_convert")) return summary;

		for (auto const& path : listAmlFiles()) {
			if (!needsConversion(path)) continue;

			try {
				auto result = convertFile(path);
				summary.converted++;
				summary.names.push_back(fileNameOf(path));
				log::info(
					"AML to CML: converted {} ({} TPS, {} clicks)", fileNameOf(path), result.tps,
					result.clicks
				);
			}
			catch (std::exception& e) {
				summary.failed++;
				log::warn("AML to CML: cannot convert {}: {}", fileNameOf(path), e.what());
			}
		}

		if (summary.converted > 0 || summary.failed > 0) {
			auto text = fmt::format("AML to CML: converted {}", summary.converted);
			if (!summary.names.empty()) {
				text += ": ";
				auto shown = std::min<size_t>(summary.names.size(), 3);
				for (size_t i = 0; i < shown; i++) {
					if (i) text += ", ";
					text += summary.names[i];
				}
				if (summary.names.size() > shown) {
					text += fmt::format(" and {} more", summary.names.size() - shown);
				}
			}
			if (summary.failed > 0) {
				text += fmt::format("; {} failed (see log)", summary.failed);
			}
			g_pendingNotice = std::make_pair(text, summary.failed > 0);
		}

		return summary;
	}

	std::optional<std::pair<std::string, bool>> takeAutoConvertNotice() {
		auto notice = std::move(g_pendingNotice);
		g_pendingNotice.reset();
		return notice;
	}
}
