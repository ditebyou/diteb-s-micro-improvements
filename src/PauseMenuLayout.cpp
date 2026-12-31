#include "UIHelpers.hpp"

#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/PauseLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace geode::prelude;

namespace {
	/// The tags the pause menu gives its ten side button slots (2.2091).
	constexpr int SLOT_OPTIONS = 0;   // right column, first:  sideBtn_options_001.png (gear)
	constexpr int SLOT_HIDE = 1;      // right column, second: sideBtn_hide_001.png (eye)
	constexpr int SLOT_DEATHS = 2;    // left column, first:  sideBtn_death_001.png (skull)
	constexpr int SLOT_MARKERS = 3;   // left column, second: sideBtn_marker_001.png (X)
	constexpr int SLOT_COMMENTS = 4;  // left column, third:  sideBtn_chat_001.png
	constexpr int SLOT_QUESTS = 5;    // left column, fourth: sideBtn_quests_001.png (scroll)

	constexpr float SLOT_SPACING = 34.f;

	struct ColumnButton {
		CCMenuItem* item = nullptr;
		cocos2d::CCPoint world { 0.f, 0.f };
		int slot = -1;
	};

	void collectMenuItems(CCNode* root, std::vector<CCMenuItem*>& out) {
		if (!root) return;
		for (auto child : CCArrayExt<CCNode>(root->getChildren())) {
			if (!child) continue;
			if (auto item = typeinfo_cast<CCMenuItem*>(child)) {
				out.push_back(item);
			}
			collectMenuItems(child, out);
		}
	}

	/// An item inside a hidden menu is hidden as well.
	bool isEffectivelyVisible(CCNode* node) {
		for (auto current = node; current; current = current->getParent()) {
			if (!current->isVisible()) return false;
		}
		return true;
	}

	cocos2d::CCPoint worldPositionOf(CCNode* node) {
		auto parent = node->getParent();
		return parent ? parent->convertToWorldSpace(node->getPosition()) : node->getPosition();
	}

	void setWorldPosition(CCNode* node, cocos2d::CCPoint world) {
		auto parent = node->getParent();
		node->setPosition(parent ? parent->convertToNodeSpace(world) : world);
	}

	bool hiddenBySettings(int slot) {
		auto mod = Mod::get();
		switch (slot) {
			case SLOT_OPTIONS: return mod->getSettingValue<bool>("hide_btn_options");
			case SLOT_HIDE: return mod->getSettingValue<bool>("hide_btn_hide_ui");
			case SLOT_DEATHS: return mod->getSettingValue<bool>("hide_btn_deaths");
			case SLOT_MARKERS: return mod->getSettingValue<bool>("hide_btn_markers");
			case SLOT_COMMENTS: return mod->getSettingValue<bool>("hide_btn_comments");
			case SLOT_QUESTS: return mod->getSettingValue<bool>("hide_btn_quests");
			default: return false;
		}
	}
}

/**
 * Lets the vanilla side buttons of the pause menu be hidden, and closes the gaps they leave.
 *
 * The pause menu puts its side buttons in two columns: tags 0, 1, 8 and 9 on the right, tags
 * 2..7 on the left, 34 apart from the top corner of the box. After the vanilla buttons are
 * hidden, every button that sits in one of those columns (the remaining vanilla ones and the
 * ones other mods added) is moved up, so the column stays compact instead of having holes.
 */
class $modify(DitebPauseLayout, PauseLayer) {
	void customSetup() {
		PauseLayer::customSetup();

		if (!Mod::get()->getSettingValue<bool>("enable_pause_button_hiding")) return;

		// other mods add their pause menu buttons in their own `customSetup`, give them a
		// moment before the columns are re-laid out
		this->scheduleOnce(schedule_selector(DitebPauseLayout::applyLayout), 0.15f);
	}

	void applyLayout(float) {
		std::vector<CCMenuItem*> items;
		collectMenuItems(this, items);
		if (items.empty()) return;

		auto probe = CCSprite::createWithSpriteFrameName("sideBtn_options_001.png");
		if (!probe) return;

		auto sideSize = probe->getContentSize();
		auto isSideButton = [&](CCMenuItem* item) {
			auto sprite = typeinfo_cast<CCMenuItemSprite*>(item);
			if (!sprite) return false;

			auto image = typeinfo_cast<CCSprite*>(sprite->getNormalImage());
			if (!image) return false;
			auto size = image->getContentSize();
			return std::fabs(size.width - sideSize.width) < 1.f &&
				   std::fabs(size.height - sideSize.height) < 1.f;
		};

		auto visibleWorld = CCDirector::get()->getWinSize();
		auto middle = visibleWorld.height * 0.5f;

		// where the two columns start (their first slot) and at which x
		std::vector<ColumnButton> sideButtons;
		for (auto item : items) {
			auto slot = item->getTag();
			if (slot < 0 || slot > 9) continue;
			if (!isSideButton(item)) continue;

			auto world = worldPositionOf(item);
			if (std::fabs(world.x - visibleWorld.width * 0.5f) < 40.f) continue;

			sideButtons.push_back(ColumnButton { item, world, slot });
		}

		if (sideButtons.empty()) return;

		float rightX = 0.f, leftX = 0.f, rightTop = 0.f, leftTop = 0.f;
		bool haveRight = false, haveLeft = false;
		for (auto& button : sideButtons) {
			if (button.world.x > visibleWorld.width * 0.5f) {
				if (!haveRight || button.world.y > rightTop) {
					rightTop = button.world.y;
					rightX = button.world.x;
				}
				haveRight = true;
			}
			else {
				if (!haveLeft || button.world.y > leftTop) {
					leftTop = button.world.y;
					leftX = button.world.x;
				}
				haveLeft = true;
			}
		}

		// hide the buttons the player turned off
		for (auto& button : sideButtons) {
			if (!hiddenBySettings(button.slot)) continue;
			button.item->setVisible(false);
			button.item->setEnabled(false);
		}

		// close the gaps: everything that lives in one of the columns goes back up, tightly
		auto reflow = [&](float columnX, float top, bool have) {
			if (!have) return;

			std::vector<ColumnButton> column;
			for (auto item : items) {
				if (!item->isVisible() || !item->isEnabled()) continue;
				if (!isEffectivelyVisible(item)) continue;

				auto world = worldPositionOf(item);
				if (std::fabs(world.x - columnX) > 14.f) continue;
				// the columns grow downwards from the top of the box - keep the main buttons
				// (which sit in the middle of the screen) out of it
				if (world.y < middle) continue;

				column.push_back(ColumnButton { item, world, item->getTag() });
			}

			if (column.empty()) return;

			std::sort(column.begin(), column.end(), [](ColumnButton const& a, ColumnButton const& b) {
				return a.world.y > b.world.y;
			});

			auto y = top;
			for (auto& button : column) {
				// only buttons that were part of a column move; anything already in place is
				// left where it is
				if (std::fabs(button.world.y - y) > 0.5f) {
					setWorldPosition(button.item, { columnX, y });
				}
				y -= SLOT_SPACING;
			}
		};

		reflow(rightX, rightTop, haveRight);
		reflow(leftX, leftTop, haveLeft);
	}
};
