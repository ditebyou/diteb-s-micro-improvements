#include "MacroConverterPopup.hpp"
#include "MacroConverter.hpp"

#include <Geode/binding/MenuLayer.hpp>
#include <Geode/binding/PauseLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/Notification.hpp>

using namespace geode::prelude;

namespace {
	bool macroConverterEnabled() {
		return Mod::get()->getSettingValue<bool>("enable_macro_converter");
	}
}

/// Converts everything that is new right after the game starts, so the files just have to be
/// dropped into the mod folder (the result is shown once the main menu is up).
$on_mod(Loaded) {
	diteb::macro::ensureDirs();
	if (!macroConverterEnabled()) return;

	auto summary = diteb::macro::autoConvertNewFiles();
	if (summary.converted == 0 && summary.failed == 0) {
		log::info("AML to CML: drop .aml files into {}", diteb::macro::inputDirString());
	}
}

class $modify(DitebMacroMenuLayer, MenuLayer) {
	bool init() {
		if (!MenuLayer::init()) return false;

		if (macroConverterEnabled()) {
			if (auto notice = diteb::macro::takeAutoConvertNotice()) {
				Notification::create(
					notice->first,
					notice->second ? NotificationIcon::Warning : NotificationIcon::Success,
					NOTIFICATION_LONG_TIME
				)->show();
			}
		}
		return true;
	}
};

/**
 * The converter lives in the pause menu: a small button that opens the AML to CML window.
 *
 * The window is added as a child of the pause layer, so it is part of the pause menu instead
 * of a loose popup on top of it - it fades in over the pause menu and disappears with it.
 *
 * The position and size of the button come from the mod settings (`macro_button_x`,
 * `macro_button_y`, `macro_button_scale`), which is the easiest way to move it out of the way
 * of other mods.
 */
class $modify(DitebMacroPauseLayer, PauseLayer) {
	void customSetup() {
		PauseLayer::customSetup();

		if (!macroConverterEnabled()) return;
		if (this->getChildByID("aml-to-cml-menu"_spr)) return;

		auto x = Mod::get()->getSettingValue<float>("macro_button_x");
		auto y = Mod::get()->getSettingValue<float>("macro_button_y");
		auto scale = Mod::get()->getSettingValue<float>("macro_button_scale");

		auto menu = CCMenu::create();
		menu->setID("aml-to-cml-menu"_spr);
		menu->setPosition({ 0.f, 0.f });
		this->addChild(menu, 100);

		auto sprite = ButtonSprite::create("AML to CML", "goldFont.fnt", "GJ_button_05.png", 0.8f);
		sprite->setScale(scale);

		auto weak = WeakRef<PauseLayer>(this);
		auto button = CCMenuItemExt::createSpriteExtra(
			sprite, [weak](CCMenuItemSpriteExtra*) {
				auto layer = weak.lock();
				if (!layer) return;

				// one window at a time
				if (layer->getChildByID("aml-to-cml-popup"_spr)) return;

				if (auto popup = diteb::MacroConverterPopup::create()) {
					popup->showIn(layer.data());
				}
			}
		);
		button->setID("aml-to-cml-button"_spr);
		button->setPosition({ x, y });
		menu->addChild(button);
	}
};
