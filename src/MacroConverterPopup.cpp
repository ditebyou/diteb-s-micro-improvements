#include "MacroConverterPopup.hpp"

#include "MacroConverter.hpp"

#include <Geode/binding/FLAlertLayer.hpp>
#include <Geode/ui/NineSlice.hpp>

#include <algorithm>
#include <charconv>
#include <exception>
#include <string>

using namespace geode::prelude;

namespace {
	constexpr float POPUP_WIDTH = 460.f;
	constexpr float POPUP_HEIGHT = 280.f;
	constexpr float LIST_WIDTH = 404.f;
	constexpr float LIST_HEIGHT = 104.f;
	constexpr float ROW_WIDTH = 392.f;
	constexpr float ROW_HEIGHT = 30.f;
	constexpr float ROW_GAP = 4.f;
	constexpr float CENTER_X = POPUP_WIDTH / 2.f;

	std::string formatTps(double value) {
		char buffer[64];
		auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
		return std::string(buffer, result.ptr);
	}

	std::string shortName(asp::fs::Path const& path, size_t maxLength = 40) {
		auto full = path.string();
		auto slash = full.find_last_of("/\\");
		auto text = slash == std::string::npos ? full : full.substr(slash + 1);
		if (text.size() <= maxLength) return text;
		return text.substr(0, maxLength - 3) + "...";
	}

	void showAlert(std::string const& title, std::string const& text) {
		FLAlertLayer::create(title.c_str(), text, "OK")->show();
	}

	CCLabelBMFont* addLabel(
		CCNode* parent, std::string const& id, std::string const& text, float scale,
		ccColor3B color, cocos2d::CCPoint position
	) {
		auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
		label->setID(id);
		label->setScale(scale);
		label->setColor(color);
		label->setPosition(position);
		parent->addChild(label);
		return label;
	}
}

namespace diteb {
	MacroConverterPopup* MacroConverterPopup::create() {
		auto ret = new MacroConverterPopup();
		if (ret->init()) {
			ret->autorelease();
			return ret;
		}
		delete ret;
		return nullptr;
	}

	bool MacroConverterPopup::init() {
		if (!Popup::init(POPUP_WIDTH, POPUP_HEIGHT, "GJ_square01.png")) return false;

		this->setID("aml-to-cml-popup"_spr);
		this->setTitle("AML to CML");

		macro::ensureDirs();

		addLabel(
			m_mainLayer, "hint-label"_spr,
			"Drop .aml files into the mod folder, then convert them here", 0.38f,
			{ 190, 196, 214 }, { CENTER_X, 205.f }
		);

		auto inputPath = macro::inputDirString();
		addLabel(
			m_mainLayer, "input-path-label"_spr, inputPath, inputPath.size() > 62 ? 0.28f : 0.33f,
			{ 255, 224, 130 }, { CENTER_X, 188.f }
		);

		auto outputPath = macro::outputDirString();
		addLabel(
			m_mainLayer, "output-path-label"_spr, "-> " + outputPath,
			outputPath.size() > 58 ? 0.26f : 0.31f, { 150, 220, 160 }, { CENTER_X, 173.f }
		);

		m_scroll = ScrollLayer::create({ LIST_WIDTH, LIST_HEIGHT });
		m_scroll->setID("file-scroll"_spr);
		m_scroll->setPosition({ CENTER_X, 60.f + LIST_HEIGHT / 2.f });
		m_mainLayer->addChild(m_scroll, 2);

		m_status = addLabel(
			m_mainLayer, "status-label"_spr, "", 0.3f, { 200, 200, 200 }, { CENTER_X, 48.f }
		);

		auto bottomMenu = CCMenu::create();
		bottomMenu->setID("bottom-menu"_spr);
		bottomMenu->setPosition({ 0.f, 0.f });
		m_mainLayer->addChild(bottomMenu, 3);

		auto refreshSprite = ButtonSprite::create("Refresh", "goldFont.fnt", "GJ_button_04.png", 0.8f);
		refreshSprite->setScale(0.5f);
		auto refreshButton = CCMenuItemExt::createSpriteExtra(
			refreshSprite, [this](CCMenuItemSpriteExtra*) { this->rebuildList(); }
		);
		refreshButton->setID("refresh-button"_spr);
		refreshButton->setPosition({ CENTER_X - 78.f, 26.f });
		bottomMenu->addChild(refreshButton);

		auto allSprite = ButtonSprite::create("Convert All", "goldFont.fnt", "GJ_button_01.png", 0.8f);
		allSprite->setScale(0.5f);
		auto allButton = CCMenuItemExt::createSpriteExtra(
			allSprite, [this](CCMenuItemSpriteExtra*) { this->convertAll(); }
		);
		allButton->setID("convert-all-button"_spr);
		allButton->setPosition({ CENTER_X + 78.f, 26.f });
		bottomMenu->addChild(allButton);

		this->rebuildList();
		return true;
	}

	void MacroConverterPopup::rebuildList() {
		macro::ensureDirs();
		m_files = macro::listAmlFiles();

		auto content = m_scroll->m_contentLayer;
		if (!content) return;
		content->removeAllChildren();

		if (m_status) {
			m_status->setString(
				fmt::format("{} macro(s) found", m_files.size()).c_str()
			);
		}

		if (m_files.empty()) {
			addLabel(
				content, "empty-label"_spr, "No .aml files found", 0.5f, { 190, 196, 214 },
				{ LIST_WIDTH / 2.f, LIST_HEIGHT / 2.f }
			);
			m_scroll->setContentLayerSize({ LIST_WIDTH, LIST_HEIGHT });
			m_scroll->scrollToTop();
			return;
		}

		auto total = static_cast<float>(m_files.size()) * ROW_HEIGHT +
			(m_files.size() > 1 ? static_cast<float>(m_files.size() - 1) * ROW_GAP : 0.f);
		auto contentHeight = std::max(LIST_HEIGHT, total);
		m_scroll->setContentLayerSize({ LIST_WIDTH, contentHeight });

		auto rowMenu = CCMenu::create();
		rowMenu->setID("row-menu"_spr);
		rowMenu->setPosition({ 0.f, 0.f });
		content->addChild(rowMenu, 10);

		auto rowX = (LIST_WIDTH - ROW_WIDTH) * 0.5f;

		for (size_t i = 0; i < m_files.size(); i++) {
			auto rowBottom = contentHeight - static_cast<float>(i) * (ROW_HEIGHT + ROW_GAP) - ROW_HEIGHT;

			auto card = NineSlice::createWithSpriteFrameName("square02b_001.png");
			if (!card) continue;
			card->setID(fmt::format("file-row-{}", i));
			card->setContentSize({ ROW_WIDTH, ROW_HEIGHT });
			card->setAnchorPoint({ 0.f, 0.f });
			card->setPosition({ rowX, rowBottom });
			card->setColor({ 0, 0, 0 });
			card->setOpacity(75);
			content->addChild(card);

			addLabel(
				card, "file-name"_spr, shortName(m_files[i]), 0.42f, { 240, 242, 250 },
				{ 10.f, ROW_HEIGHT / 2.f }
			)->setAnchorPoint({ 0.f, 0.5f });

			auto sprite = ButtonSprite::create("Convert", "goldFont.fnt", "GJ_button_01.png", 0.8f);
			sprite->setScale(0.42f);
			auto path = m_files[i];
			auto button = CCMenuItemExt::createSpriteExtra(
				sprite, [this, path](CCMenuItemSpriteExtra*) { this->convertOne(path); }
			);
			button->setID(fmt::format("convert-button-{}", i));
			button->setPosition({ rowX + ROW_WIDTH - 50.f, rowBottom + ROW_HEIGHT / 2.f });
			rowMenu->addChild(button);
		}

		m_scroll->scrollToTop();
	}

	void MacroConverterPopup::convertOne(asp::fs::Path const& amlPath) {
		try {
			auto result = macro::convertFile(amlPath);

			auto text = shortName(amlPath) + "\n\n" + formatTps(result.tps) + " TPS, " +
				std::to_string(result.clicks) + " clicks, " + std::to_string(result.events) +
				" events";
			if (result.removed > 0) {
				text += "\nRemoved orphan releases: " + std::to_string(result.removed);
			}
			text += "\n\nSaved as:\n" + result.outputName;
			showAlert("Converted", text);
		}
		catch (std::exception& e) {
			showAlert("Error", e.what());
		}
		this->rebuildList();
	}

	void MacroConverterPopup::convertAll() {
		if (m_files.empty()) {
			showAlert("No files", "No .aml files found in:\n" + macro::inputDirString());
			return;
		}

		int converted = 0;
		int failed = 0;
		std::string firstError;

		for (auto const& path : m_files) {
			try {
				macro::convertFile(path);
				converted++;
			}
			catch (std::exception& e) {
				failed++;
				if (firstError.empty()) firstError = shortName(path) + ": " + e.what();
			}
		}

		auto text = "Converted: " + std::to_string(converted);
		if (failed > 0) {
			text += "\nFailed: " + std::to_string(failed) + "\n\nFirst error:\n" + firstError;
		}
		showAlert("Batch conversion", text);
		this->rebuildList();
	}
}
