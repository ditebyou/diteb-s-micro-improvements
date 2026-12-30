// Pause Stats, ported to Geometry Dash 2.2091 / Geode 6.1.0.
// Original mod (and all of the pause menu stats below) by XJotaBeLikeX:
// https://github.com/Jotabelike/PauseStats - published open source by its author.
// The `cvolton.level-id-api` dependency the original had is not needed here: the stats are
// keyed by the level id / level string that Geometry Dash itself provides.

#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/GameStatsManager.hpp>
#include <Geode/binding/PauseLayer.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/utils/cocos.hpp>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
	bool enabled() {
		return Mod::get()->getSettingValue<bool>("enable_pause_stats");
	}

	float statsSpacing() {
		return Mod::get()->getSettingValue<float>("stats_spacing");
	}

	bool horizontalLayout() {
		return Mod::get()->getSettingValue<bool>("stats_horizontal");
	}

	int clampAndFix(std::string const& key, int defaultIfMissing = 0) {
		auto value = Mod::get()->getSavedValue<int>(key, defaultIfMissing);
		if (value < 0) {
			value = 0;
			Mod::get()->setSavedValue<int>(key, 0);
		}
		return value;
	}

	//! Counting the checkpoints means walking every object of the level, which is far too much
	//! work to repeat on every pause in an object heavy level - it is done once per level.
	struct LevelCounts {
		PlayLayer* playLayer = nullptr;
		int objects = 0;
		int checkpoints = 0;
	};

	LevelCounts& levelCounts(PlayLayer* playLayer) {
		static LevelCounts counts;

		if (!playLayer) return counts;
		if (counts.playLayer == playLayer) return counts;

		counts.playLayer = playLayer;
		counts.objects = 0;
		counts.checkpoints = 0;

		if (playLayer->m_objects) {
			counts.objects = static_cast<int>(playLayer->m_objects->count());
			for (auto object : CCArrayExt<GameObject>(playLayer->m_objects)) {
				if (object && object->m_objectID == 2063) counts.checkpoints++;
			}
		}
		return counts;
	}

	int getObjectCount(GJGameLevel* level, PlayLayer* playLayer) {
		auto count = levelCounts(playLayer).objects;
		if (count > 0) return count;
		if (level) return static_cast<int>(level->m_objectCount);
		return 0;
	}

	int getPlatformerCheckpointCount(PlayLayer* playLayer) {
		return levelCounts(playLayer).checkpoints;
	}

	//! one secret key is awarded for every 500 collected orbs (stat "22")
	int calculateOrbsToNextKey() {
		return GameStatsManager::sharedState()->getStat("22") % 500;
	}

	std::string getDeviceString() {
		return GEODE_PLATFORM_NAME;
	}

	std::string normalizeName(std::string const& input) {
		auto text = input.empty() ? std::string("noname") : input;
		for (auto& c : text) {
			if (c == ' ' || c == '\t' || c == '\n' || c == '\r') c = '_';
			else if (c == ':' || c == '/' || c == '\\' || c == '|') c = '-';
		}
		return text;
	}

	std::string generateLocalBase(GJGameLevel* level) {
		auto name = normalizeName(level->m_levelName);
		auto const& levelString = level->m_levelString;
		auto prefix = levelString.substr(0, std::min<size_t>(64, levelString.size()));

		auto hash = std::hash<std::string>{}(name + "|" + std::to_string(levelString.size()) + "|" + prefix);
		return fmt::format("level_completions_local_{:016x}", static_cast<unsigned long long>(hash));
	}

	std::string computeLevelStatsKey(GJGameLevel* level) {
		if (!level) return "level_completions_invalid";

		auto id = level->m_levelID.value();
		if (id > 0) return fmt::format("level_completions_{}", id);

		return generateLocalBase(level);
	}
}

/**
 * Counts how many times a level has been completed (separately for normal and practice mode).
 */
class $modify(DitebPauseStatsPlayLayer, PlayLayer) {
	struct Fields {
		bool completedNormal = false;
		bool completedPractice = false;
		std::string cachedBaseKey;
	};

	void resetLevel() {
		m_fields->completedNormal = false;
		m_fields->completedPractice = false;
		PlayLayer::resetLevel();
	}

	void onEnter() {
		PlayLayer::onEnter();

		if (m_level) {
			m_fields->cachedBaseKey = computeLevelStatsKey(m_level);
		}

		// warm the object / checkpoint counts once per level, so opening the pause menu never
		// has to walk every object of an object heavy level
		levelCounts(this);
	}

	void levelComplete() {
		auto level = m_level;
		if (level && enabled()) {
			if (m_fields->cachedBaseKey.empty()) {
				m_fields->cachedBaseKey = computeLevelStatsKey(level);
			}

			auto baseKey = m_fields->cachedBaseKey;

			if (m_isPracticeMode) {
				if (!m_fields->completedPractice) {
					m_fields->completedPractice = true;
					auto key = baseKey + "_practice";
					auto completions = clampAndFix(key, 0);
					Mod::get()->setSavedValue<int>(key, ++completions);
				}
			}
			else {
				if (!m_fields->completedNormal) {
					m_fields->completedNormal = true;
					auto key = baseKey + "_normal";
					auto completions = clampAndFix(key, 0);
					Mod::get()->setSavedValue<int>(key, ++completions);
				}
			}
		}

		PlayLayer::levelComplete();
	}
};

/**
 * The stats themselves, drawn onto the pause menu (and copied to the clipboard on click).
 */
class $modify(DitebPauseStatsPauseLayer, PauseLayer) {
	struct Fields {
		std::vector<CCLabelBMFont*> statLabels;
		std::vector<CCNode*> statValues;
		CCMenu* statMenu = nullptr;
	};

	void onCopy(CCObject* sender) {
		auto button = static_cast<CCNode*>(sender);
		auto textToCopy = static_cast<CCString*>(button->getUserObject());
		if (textToCopy) {
			utils::clipboard::write(textToCopy->getCString());
			Notification::create("Copied!", NotificationIcon::Success)->show();
		}
	}

	void customSetup() {
		PauseLayer::customSetup();

		if (!enabled()) return;

		auto playLayer = GameManager::sharedState()->getPlayLayer();
		if (!playLayer) return;

		auto level = playLayer->m_level;
		if (!level) return;

		if (m_fields->statMenu) m_fields->statMenu->removeFromParent();
		for (auto label : m_fields->statLabels) {
			if (label) label->removeFromParent();
		}
		m_fields->statLabels.clear();
		m_fields->statValues.clear();

		m_fields->statMenu = CCMenu::create();
		m_fields->statMenu->setPosition({ 0.f, 0.f });
		this->addChild(m_fields->statMenu, 101);

		auto textOpacity = Mod::get()->getSettingValue<float>("text_opacity");
		auto statsScale = Mod::get()->getSettingValue<float>("stats_scale");
		auto x = Mod::get()->getSettingValue<float>("stats_x");
		auto y = Mod::get()->getSettingValue<float>("stats_y");
		auto spacing = statsSpacing();
		auto horizontal = horizontalLayout();

		int statIndex = 0;

		auto nextPos = [&](int index) {
			if (horizontal) return CCPoint{ x + index * spacing * statsScale, y };
			return CCPoint{ x, y - index * spacing * statsScale };
		};

		auto addStat = [&](std::string const& title, std::string const& displayValue,
						   std::string const& copyValue, ccColor3B valueColor = { 255, 255, 255 }) {
			auto titleLabel = CCLabelBMFont::create(title.c_str(), "goldFont.fnt");
			titleLabel->setScale(0.33f * statsScale);
			titleLabel->setColor({ 200, 200, 200 });
			titleLabel->setOpacity(static_cast<GLubyte>(textOpacity * 255));
			titleLabel->setPosition(nextPos(statIndex));
			this->addChild(titleLabel, 100);
			m_fields->statLabels.push_back(titleLabel);

			auto valueLabel = CCLabelBMFont::create(displayValue.c_str(), "bigFont.fnt");
			valueLabel->setScale(0.44f * statsScale);
			valueLabel->setColor(valueColor);
			valueLabel->setOpacity(static_cast<GLubyte>(textOpacity * 255));

			auto statButton = CCMenuItemSpriteExtra::create(
				valueLabel, this, menu_selector(DitebPauseStatsPauseLayer::onCopy)
			);
			statButton->setUserObject(CCString::create(copyValue));

			auto valuePos = nextPos(statIndex);
			valuePos.y -= 13.f * statsScale;
			statButton->setPosition(valuePos);

			m_fields->statMenu->addChild(statButton);
			m_fields->statValues.push_back(statButton);

			statIndex++;
		};

		if (Mod::get()->getSettingValue<bool>("show_attempts")) {
			auto value = fmt::format("{}", static_cast<int>(level->m_attempts));
			addStat("Attempts", value, value);
		}
		if (Mod::get()->getSettingValue<bool>("show_jumps")) {
			auto value = fmt::format("{}", static_cast<int>(level->m_jumps));
			addStat("Jumps", value, value);
		}
		if (Mod::get()->getSettingValue<bool>("show_completions")) {
			auto baseKey = computeLevelStatsKey(level);
			auto normal = clampAndFix(baseKey + "_normal", 0);
			auto practice = clampAndFix(baseKey + "_practice", 0);
			auto displayValue = fmt::format("{} | P:{}", normal, practice);
			auto copyValue = fmt::format("Normal: {}, Practice: {}", normal, practice);
			addStat("Completed", displayValue, copyValue);
		}
		if (Mod::get()->getSettingValue<bool>("show_object_count")) {
			auto value = fmt::format("{}", getObjectCount(level, playLayer));
			addStat("All Objs", value, value);
		}
		if (Mod::get()->getSettingValue<bool>("show_checkpoints")) {
			auto value = std::string("NA");
			if (playLayer->m_isPlatformer) {
				value = fmt::format("{}", getPlatformerCheckpointCount(playLayer));
			}
			addStat("Checkpoints", value, value);
		}
		if (Mod::get()->getSettingValue<bool>("show_next_key")) {
			auto value = fmt::format("{}/500", calculateOrbsToNextKey());
			addStat("Next Key", value, value, { 45, 255, 255 });
		}
		if (Mod::get()->getSettingValue<bool>("show_device")) {
			auto value = getDeviceString();
			addStat("DEVICE", value, value);
		}
		if (Mod::get()->getSettingValue<bool>("show_gamemode")) {
			auto value = playLayer->m_isPlatformer ? std::string("Plat") : std::string("Classic");
			addStat("Gamemode", value, value);
		}
		if (Mod::get()->getSettingValue<bool>("show_level_id")) {
			auto value = fmt::format("{}", level->m_levelID.value());
			addStat("LEVEL ID", value, value, { 100, 220, 255 });
		}
		if (Mod::get()->getSettingValue<bool>("show_song_id")) {
			auto value = level->m_songID ? fmt::format("{}", level->m_songID) : std::string("0");
			addStat("SONG ID", value, value, { 100, 220, 255 });
		}
	}
};
