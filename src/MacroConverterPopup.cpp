#include "MacroConverterPopup.hpp"

#include "MacroConverter.hpp"
#include "UIHelpers.hpp"

#include <Geode/binding/CCMenuItemToggler.hpp>
#include <Geode/binding/FLAlertLayer.hpp>
#include <Geode/ui/NineSlice.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <exception>
#include <string>

using namespace geode::prelude;

namespace {
	constexpr float WIDTH = 460.f;
	constexpr float HEIGHT = 290.f;
	constexpr float PAD = 18.f;
	constexpr float CENTER = WIDTH / 2.f;

	constexpr float CARD_HEIGHT = 56.f;
	constexpr float CARD_BOTTOM = 178.f;

	constexpr float BUTTONS_Y = 150.f;

	constexpr float LIST_WIDTH = WIDTH - PAD * 2.f;
	constexpr float LIST_BOTTOM = 68.f;
	constexpr float LIST_HEIGHT = 74.f;

	constexpr float FOOTER_Y = 44.f;

	constexpr float ROW_HEIGHT = 26.f;
	constexpr float ROW_GAP = 4.f;

	ccColor3B const TEXT { 242, 244, 250 };
	ccColor3B const MUTED { 146, 162, 194 };
	ccColor3B const ACCENT { 120, 240, 255 };
	ccColor3B const GOOD { 130, 226, 150 };
	ccColor3B const BAD { 240, 140, 140 };

	std::string formatTps(double value) {
		char buffer[64];
		auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
		return std::string(buffer, result.ptr);
	}

	std::string fileNameOf(asp::fs::Path const& path) {
		auto full = path.string();
		auto slash = full.find_last_of("/\\");
		return slash == std::string::npos ? full : full.substr(slash + 1);
	}

	std::string shortName(std::string const& full, size_t maxLength = 34) {
		auto slash = full.find_last_of("/\\");
		auto text = slash == std::string::npos ? full : full.substr(slash + 1);
		if (text.size() <= maxLength) return text;
		return text.substr(0, maxLength - 3) + "...";
	}

	std::string shortPath(std::string const& full, size_t maxLength = 58) {
		if (full.size() <= maxLength) return full;
		return "..." + full.substr(full.size() - (maxLength - 3));
	}

	void showAlert(std::string const& title, std::string const& text) {
		FLAlertLayer::create(title.c_str(), text, "OK")->show();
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

	void MacroConverterPopup::showIn(CCNode* parent) {
		if (!parent) return;

		m_parentLayer = WeakRef<CCNode>(parent);

		// the pause menu reacts to Escape by resuming the level - while the window is open,
		// Escape belongs to the window
		if (auto layer = typeinfo_cast<CCLayer*>(parent)) {
			layer->setKeypadEnabled(false);
		}

		parent->addChild(this, 1000);

		if (m_mainLayer) {
			m_mainLayer->setScale(0.8f);
			m_mainLayer->runAction(
				CCEaseBackOut::create(CCScaleTo::create(0.22f, 1.f))
			);
		}
	}

	void MacroConverterPopup::onClose(CCObject* sender) {
		if (auto parent = m_parentLayer.lock()) {
			if (auto layer = typeinfo_cast<CCLayer*>(parent.data())) {
				layer->setKeypadEnabled(true);
			}
		}
		Popup::onClose(sender);
	}

	bool MacroConverterPopup::init() {
		if (!Popup::init(WIDTH, HEIGHT, "GJ_square01.png")) return false;

		this->setID("aml-to-cml-popup"_spr);
		this->setTitle("AML to CML");

		if (m_bgSprite) {
			m_bgSprite->setColor({ 18, 24, 40 });
		}

		macro::ensureDirs();

		ui::makeLabel(m_mainLayer, "AmeliaBot .aml files to xdBot .cml macros", 0.28f, MUTED, {
			CENTER, HEIGHT - 44.f
		});

		// ---- drop zone (like the web version) ----------------------------------------------
		auto card = ui::makeDashedCard({ LIST_WIDTH, CARD_HEIGHT });
		card->setPosition({ PAD, CARD_BOTTOM });
		m_mainLayer->addChild(card, 2);

		ui::makeLabel(card, "Drop .aml files here", 0.46f, TEXT, {
			LIST_WIDTH / 2.f, CARD_HEIGHT / 2.f + 9.f
		});
		ui::makeLabel(card, "or press Open files (several at once is fine)", 0.26f, MUTED, {
			LIST_WIDTH / 2.f, CARD_HEIGHT / 2.f - 11.f
		});

		// an invisible button over the card, so clicking it opens the file picker
		auto hit = CCNode::create();
		hit->setContentSize({ LIST_WIDTH, CARD_HEIGHT });
		auto cardMenu = CCMenu::create();
		cardMenu->setID("drop-zone-menu"_spr);
		cardMenu->setPosition({ 0.f, 0.f });
		m_mainLayer->addChild(cardMenu, 3);

		auto cardButton = CCMenuItemExt::createSpriteExtra(hit, [this](CCMenuItemSpriteExtra*) {
			this->onBrowse();
		});
		cardButton->setID("drop-zone-button"_spr);
		cardButton->setPosition({ CENTER, CARD_BOTTOM + CARD_HEIGHT / 2.f });
		cardMenu->addChild(cardButton);

		m_folder = ui::makeLabel(
			m_mainLayer, shortPath(macro::inputDirString()), 0.22f, MUTED,
			{ CENTER, CARD_BOTTOM - 12.f }
		);

		// ---- buttons ------------------------------------------------------------------------
		auto buttons = CCMenu::create();
		buttons->setID("converter-buttons"_spr);
		buttons->setPosition({ 0.f, 0.f });
		m_mainLayer->addChild(buttons, 3);

		auto openSprite = ButtonSprite::create("Open files", "goldFont.fnt", "GJ_button_01.png", 0.8f);
		openSprite->setScale(0.5f);
		auto openButton = CCMenuItemExt::createSpriteExtra(
			openSprite, [this](CCMenuItemSpriteExtra*) { this->onBrowse(); }
		);
		openButton->setID("browse-button"_spr);
		openButton->setPosition({ PAD + 42.f, BUTTONS_Y });
		buttons->addChild(openButton);

		auto folderSprite = ButtonSprite::create("Folder", "goldFont.fnt", "GJ_button_05.png", 0.8f);
		folderSprite->setScale(0.5f);
		auto folderButton = CCMenuItemExt::createSpriteExtra(
			folderSprite, [](CCMenuItemSpriteExtra*) {
				(void)file::openFolder(macro::inputDir());
			}
		);
		folderButton->setID("open-folder-button"_spr);
		folderButton->setPosition({ PAD + 116.f, BUTTONS_Y });
		buttons->addChild(folderButton);

		auto settingsSprite = ButtonSprite::create("Settings", "goldFont.fnt", "GJ_button_04.png", 0.8f);
		settingsSprite->setScale(0.5f);
		auto settingsButton = CCMenuItemExt::createSpriteExtra(
			settingsSprite, [this](CCMenuItemSpriteExtra*) { this->toggleSettings(); }
		);
		settingsButton->setID("settings-button"_spr);
		settingsButton->setPosition({ WIDTH - PAD - 44.f, BUTTONS_Y });
		buttons->addChild(settingsButton);

		// ---- file list ----------------------------------------------------------------------
		m_listArea = CCNode::create();
		m_listArea->setPosition({ 0.f, 0.f });
		m_mainLayer->addChild(m_listArea, 2);

		m_scroll = ScrollLayer::create({ LIST_WIDTH, LIST_HEIGHT });
		m_scroll->setID("file-scroll"_spr);
		m_scroll->setPosition({ CENTER, LIST_BOTTOM + LIST_HEIGHT / 2.f });
		m_listArea->addChild(m_scroll, 2);

		// ---- settings panel (collapsed by default, on top of the list) ----------------------
		m_settingsPanel = CCNode::create();
		m_settingsPanel->setID("settings-panel"_spr);
		m_settingsPanel->setPosition({ PAD, LIST_BOTTOM });
		m_settingsPanel->setVisible(false);
		m_mainLayer->addChild(m_settingsPanel, 5);

		auto panelBg = NineSlice::createWithSpriteFrameName("square02b_001.png");
		if (panelBg) {
			panelBg->setContentSize({ LIST_WIDTH, LIST_HEIGHT });
			panelBg->setAnchorPoint({ 0.f, 0.f });
			panelBg->setPosition({ 0.f, 0.f });
			panelBg->setColor({ 14, 19, 32 });
			panelBg->setOpacity(255);
			m_settingsPanel->addChild(panelBg, -1);
		}

		float rowOne = LIST_HEIGHT - 18.f;
		float rowTwo = LIST_HEIGHT - 40.f;
		float rowThree = 14.f;

		ui::makeLabel(m_settingsPanel, "Frame offset", 0.3f, TEXT, { 10.f, rowOne })
			->setAnchorPoint({ 0.f, 0.5f });

		m_offsetInput = TextInput::create(120.f, "1", "bigFont.fnt");
		m_offsetInput->setID("offset-input"_spr);
		m_offsetInput->setScale(0.42f);
		m_offsetInput->setCommonFilter(CommonFilter::Int);
		m_offsetInput->setMaxCharCount(4);
		m_offsetInput->setAlignment(Label::Alignment::Center);
		m_offsetInput->setPosition({ LIST_WIDTH - 48.f, rowOne });
		m_offsetInput->setCallback([](std::string const& text) {
			int value = std::atoi(text.c_str());
			value = std::clamp(value, -100, 100);
			Mod::get()->setSettingValue<int64_t>("macro_frame_offset", value);
		});
		m_settingsPanel->addChild(m_offsetInput, 2);

		ui::makeLabel(m_settingsPanel, "Clean releases", 0.3f, TEXT, { 10.f, rowTwo })
			->setAnchorPoint({ 0.f, 0.5f });

		auto toggler = CCMenuItemToggler::createWithStandardSprites(
			this, menu_selector(MacroConverterPopup::onCleanReleases), 0.7f
		);
		if (toggler) {
			toggler->setID("clean-releases-toggle"_spr);
			auto toggleMenu = CCMenu::create();
			toggleMenu->setPosition({ 0.f, 0.f });
			m_settingsPanel->addChild(toggleMenu, 2);
			toggleMenu->addChild(toggler);
			toggler->setPosition({ LIST_WIDTH - 48.f, rowTwo });
			m_cleanToggle = toggler;
		}

		ui::makeLabel(m_settingsPanel, "Author", 0.3f, TEXT, { 10.f, rowThree })
			->setAnchorPoint({ 0.f, 0.5f });

		m_authorInput = TextInput::create(220.f, "macro author", "bigFont.fnt");
		m_authorInput->setID("author-input"_spr);
		m_authorInput->setScale(0.42f);
		m_authorInput->setMaxCharCount(32);
		m_authorInput->setAlignment(Label::Alignment::Center);
		m_authorInput->setPosition({ LIST_WIDTH - 100.f, rowThree });
		m_authorInput->setCallback([](std::string const& text) {
			Mod::get()->setSettingValue<std::string>("macro_author", text);
		});
		m_settingsPanel->addChild(m_authorInput, 2);

		// ---- footer -------------------------------------------------------------------------
		auto footer = CCMenu::create();
		footer->setID("converter-footer"_spr);
		footer->setPosition({ 0.f, 0.f });
		m_mainLayer->addChild(footer, 3);

		auto allSprite = ButtonSprite::create("Convert all", "goldFont.fnt", "GJ_button_01.png", 0.8f);
		allSprite->setScale(0.5f);
		auto allButton = CCMenuItemExt::createSpriteExtra(
			allSprite, [this](CCMenuItemSpriteExtra*) { this->convertAll(); }
		);
		allButton->setID("convert-all-button"_spr);
		allButton->setPosition({ WIDTH - PAD - 46.f, FOOTER_Y });
		footer->addChild(allButton);

		m_status = ui::makeLabel(m_mainLayer, "", 0.26f, MUTED, { PAD, FOOTER_Y });
		if (m_status) m_status->setAnchorPoint({ 0.f, 0.5f });

		this->refreshSettingWidgets();
		this->rebuildList();
		return true;
	}

	void MacroConverterPopup::refreshSettingWidgets() {
		if (m_offsetInput) {
			m_offsetInput->setString(
				fmt::format("{}", Mod::get()->getSettingValue<int64_t>("macro_frame_offset")), true
			);
		}
		if (m_authorInput) {
			m_authorInput->setString(Mod::get()->getSettingValue<std::string>("macro_author"), true);
		}
		if (m_cleanToggle) {
			m_cleanToggle->toggle(Mod::get()->getSettingValue<bool>("macro_clean_releases"));
		}
	}

	void MacroConverterPopup::onCleanReleases(CCObject* sender) {
		auto toggle = typeinfo_cast<CCMenuItemToggler*>(sender);
		if (!toggle) return;
		Mod::get()->setSettingValue<bool>("macro_clean_releases", !toggle->isToggled());
	}

	void MacroConverterPopup::toggleSettings() {
		m_settingsOpen = !m_settingsOpen;
		if (m_settingsPanel) m_settingsPanel->setVisible(m_settingsOpen);
		if (m_listArea) m_listArea->setVisible(!m_settingsOpen);
	}

	void MacroConverterPopup::setStatus(std::string const& text, bool error) {
		if (!m_status) return;
		m_status->setString(text.c_str());
		m_status->setColor(error ? BAD : MUTED);
	}

	void MacroConverterPopup::onBrowse() {
		auto weak = WeakRef<MacroConverterPopup>(this);
		auto options = file::FilePickOptions {
			.defaultPath = macro::inputDir(),
			.filters = { file::FilePickOptions::Filter {
				.description = "AML macros",
				.files = { "*.aml" },
			} },
		};

		// Kept attached to the window through a WeakRef: the pause menu (and with it this
		// window) can be gone by the time the player picked the files.
		(void)async::spawn(
			file::pickMany(options),
			[weak](Result<std::vector<asp::fs::Path>> result) {
				auto self = weak.lock();
				if (!self) return;

				if (!result.isOk()) {
					self->setStatus(fmt::format("File picker failed: {}", result.unwrapErr()), true);
					return;
				}

				auto paths = std::move(result).unwrap();
				if (paths.empty()) return;

				auto parent = paths.front().parent();
				if (parent) {
					macro::setInputDir(parent->string());
				}

				if (self->m_folder) {
					self->m_folder->setString(shortPath(macro::inputDirString()).c_str());
				}
				self->rebuildList();
				self->setStatus(fmt::format("{} file(s) selected", paths.size()), false);
			}
		);
	}

	void MacroConverterPopup::rebuildList() {
		macro::ensureDirs();
		m_files = macro::listAmlFiles();

		auto content = m_scroll ? m_scroll->m_contentLayer : nullptr;
		if (!content) return;
		content->removeAllChildren();

		if (m_files.empty()) {
			ui::makeLabel(content, "No .aml files found", 0.42f, MUTED, {
				LIST_WIDTH / 2.f, LIST_HEIGHT / 2.f + 8.f
			});
			ui::makeLabel(content, "press Open files, or drop them into the folder", 0.24f, MUTED, {
				LIST_WIDTH / 2.f, LIST_HEIGHT / 2.f - 10.f
			});
			m_scroll->setContentLayerSize({ LIST_WIDTH, LIST_HEIGHT });
			m_scroll->scrollToTop();
			this->setStatus("0 macros");
			return;
		}

		auto rows = static_cast<float>(m_files.size());
		auto total = rows * ROW_HEIGHT + std::max(rows - 1.f, 0.f) * ROW_GAP;
		auto contentHeight = std::max(LIST_HEIGHT, total);
		m_scroll->setContentLayerSize({ LIST_WIDTH, contentHeight });

		auto rowWidth = LIST_WIDTH - 6.f;
		auto rowX = (LIST_WIDTH - rowWidth) * 0.5f;

		auto rowMenu = CCMenu::create();
		rowMenu->setID("file-rows"_spr);
		rowMenu->setPosition({ 0.f, 0.f });
		content->addChild(rowMenu, 5);

		for (size_t i = 0; i < m_files.size(); i++) {
			auto const& path = m_files[i];
			auto bottom = contentHeight - static_cast<float>(i) * (ROW_HEIGHT + ROW_GAP) - ROW_HEIGHT;

			auto card = NineSlice::createWithSpriteFrameName("square02b_001.png");
			if (!card) continue;
			card->setContentSize({ rowWidth, ROW_HEIGHT });
			card->setAnchorPoint({ 0.5f, 0.5f });
			card->setPosition({ 0.f, 0.f });
			card->setColor({ 24, 32, 50 });
			card->setOpacity(255);

			auto item = CCMenuItemExt::createSpriteExtra(
				card, [this, path](CCMenuItemSpriteExtra*) { this->convertOne(path); }
			);
			item->setID(fmt::format("file-row-{}", i));
			item->setPosition({ rowX + rowWidth / 2.f, bottom + ROW_HEIGHT / 2.f });
			rowMenu->addChild(item);

			auto name = ui::makeLabel(
				card, shortName(fileNameOf(path)), 0.32f, TEXT,
				{ -rowWidth / 2.f + 8.f, 0.f }
			);
			if (name) name->setAnchorPoint({ 0.f, 0.5f });

			auto fresh = macro::hasFreshOutput(path);
			auto state = ui::makeLabel(
				card, fresh ? "converted" : "new", 0.26f, fresh ? GOOD : ACCENT,
				{ rowWidth / 2.f - 8.f, 0.f }
			);
			if (state) state->setAnchorPoint({ 1.f, 0.5f });
		}

		m_scroll->scrollToTop();
		this->setStatus(fmt::format("{} macro(s) - click one to convert", m_files.size()));
	}

	void MacroConverterPopup::convertOne(asp::fs::Path const& amlPath) {
		try {
			auto result = macro::convertFile(amlPath);
			auto text = fmt::format(
				"{} saved ({} TPS, {} clicks)", result.outputName, formatTps(result.tps),
				result.clicks
			);
			this->rebuildList();
			this->setStatus(text, false);
			return;
		}
		catch (std::exception& e) {
			this->rebuildList();
			this->setStatus(e.what(), true);
			showAlert("Conversion failed", e.what());
		}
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
				if (firstError.empty()) firstError = fileNameOf(path) + ": " + e.what();
			}
		}

		if (failed > 0) {
			showAlert(
				"Batch conversion",
				fmt::format(
					"Converted: {}\nFailed: {}\n\nFirst error:\n{}", converted, failed, firstError
				)
			);
		}
		this->rebuildList();
		this->setStatus(
			fmt::format("converted {} of {}", converted, m_files.size()), failed > 0
		);
	}
}
