#include "AudioSettings.hpp"
#include "UIHelpers.hpp"
#include "VolumeInputPopup.hpp"

#include <Geode/binding/CCMenuItemToggler.hpp>
#include <Geode/binding/FMODAudioEngine.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/OptionsLayer.hpp>
#include <Geode/binding/Slider.hpp>
#include <Geode/binding/SliderThumb.hpp>
#include <Geode/modify/OptionsLayer.hpp>

using namespace geode::prelude;
using namespace diteb;

namespace {
	//! the vanilla Music / SFX sliders are drawn at scale 1 on the 356 wide drop down and end
	//! around x = 333, so the "Menu Music" control is a compact one that fits in the free strip
	//! on the right, exactly where the checkbox used to be
	constexpr float MENU_SLIDER_SCALE = 0.4f;
	constexpr float MENU_SLIDER_OFFSET = -20.f;
	constexpr float MENU_SLIDER_OFFSET_Y = -8.f;
	constexpr float MENU_TITLE_OFFSET_Y = 19.f;
	constexpr float MENU_PERCENT_OFFSET_Y = -18.f;
}

/**
 * The main menu "Settings" layer.
 *
 * - "Menu Music" stops being an on/off checkbox and becomes a real volume slider that is
 *   completely independent from the Music slider.
 * - The Music and SFX titles get a small clickable percentage next to them, so the exact
 *   value can be typed in (decimals allowed).
 */
class $modify(DitebOptionsLayer, OptionsLayer) {
public:
	struct Fields {
		Slider* menuMusicSlider = nullptr;
		CCLabelBMFont* menuMusicPercent = nullptr;
		CCLabelBMFont* musicPercent = nullptr;
		CCLabelBMFont* sfxPercent = nullptr;
		CCMenu* volumeMenu = nullptr;
	};

	void customSetup() {
		OptionsLayer::customSetup();

		if (!Mod::get()->getSettingValue<bool>("enable_audio_controls")) return;

		// the checkbox is gone, so the "menu music off" switch must never stay on
		audio::ensureMenuMusicEnabled();

		auto container = this->m_mainLayer ? static_cast<CCNode*>(this->m_mainLayer)
										   : static_cast<CCNode*>(this);

		this->buildMenuMusic(container);
		this->buildPercentButtons(container);
		this->refreshVolumeLabels();
	}

	void musicSliderChanged(CCObject* sender) {
		OptionsLayer::musicSliderChanged(sender);

		// the vanilla handler pushes the Music volume into the audio engine - put the menu
		// track back on its own volume
		audio::applyMenuMusicVolume();
		this->refreshVolumeLabels();
	}

	void sfxSliderChanged(CCObject* sender) {
		OptionsLayer::sfxSliderChanged(sender);
		this->refreshVolumeLabels();
	}

private:
	//! world position of a node / node + offset, expressed in `container`'s coordinate space
	CCPoint toContainer(CCNode* container, CCNode* node, CCPoint const& offset = { 0.f, 0.f }) {
		if (!node) return { 0.f, 0.f };
		auto parent = node->getParent();
		auto position = node->getPosition() + offset;
		auto world = parent ? parent->convertToWorldSpace(position) : position;
		return container->convertToNodeSpace(world);
	}

	void ensureVolumeMenu(CCNode* container) {
		if (m_fields->volumeMenu) return;

		auto menu = CCMenu::create();
		menu->setPosition({ 0.f, 0.f });
		container->addChild(menu, 7);
		m_fields->volumeMenu = menu;
	}

	void buildMenuMusic(CCNode* container) {
		if (m_fields->menuMusicSlider) return;

		auto vanillaLabel = ui::findMenuMusicLabel(container);

		bool haveAnchor = false;
		CCPoint anchor{ 0.f, 0.f };
		CCMenuItemToggler* toggler = nullptr;

		if (vanillaLabel) {
			anchor = toContainer(container, vanillaLabel);
			haveAnchor = true;

			auto world = vanillaLabel->getParent()
				? vanillaLabel->getParent()->convertToWorldSpace(vanillaLabel->getPosition())
				: vanillaLabel->getPosition();
			toggler = ui::findClosestToggler(container, world, 90.f);
		}

		if (!toggler) {
			// the vanilla settings layer only has this one checkbox - if the label was found
			// but the checkbox was not next to it, take the only checkbox there is
			auto togglers = ui::findTogglers(container);
			if (togglers.size() == 1) toggler = togglers.front();
		}

		if (toggler) {
			anchor = toContainer(container, toggler);
			haveAnchor = true;
			toggler->removeFromParent();
		}
		else if (!haveAnchor && m_musicSlider) {
			// no checkbox to look at (another UI mod?), still build the slider somewhere sensible
			anchor = toContainer(container, m_musicSlider, { 145.f, -35.f });
			haveAnchor = true;
		}

		if (!haveAnchor) {
			log::warn("Could not find the Menu Music checkbox, skipping the slider");
			return;
		}

		if (vanillaLabel) vanillaLabel->setVisible(false);

		auto x = anchor.x + MENU_SLIDER_OFFSET;
		auto y = anchor.y + MENU_SLIDER_OFFSET_Y;

		auto title = CCLabelBMFont::create("MENU\nMUSIC", "bigFont.fnt");
		title->setScale(0.26f);
		title->setAlignment(kCCTextAlignmentCenter);
		title->setPosition({ x, y + MENU_TITLE_OFFSET_Y });
		container->addChild(title, 6);

		auto slider = Slider::create(this, menu_selector(DitebOptionsLayer::onMenuMusicSlider), MENU_SLIDER_SCALE);
		slider->setBarVisibility(true);
		slider->setPosition({ x, y });
		container->addChild(slider, 6);
		slider->setValue(audio::menuMusicVolume());
		m_fields->menuMusicSlider = slider;

		this->ensureVolumeMenu(container);
		auto percent = ui::makePercentButton(
			m_fields->menuMusicPercent, this, menu_selector(DitebOptionsLayer::onMenuMusicPercent), 0.32f
		);
		percent->setPosition({ x, y + MENU_PERCENT_OFFSET_Y });
		m_fields->volumeMenu->addChild(percent);
	}

	void buildPercentButtons(CCNode* container) {
		auto add = [&](CCLabelBMFont* label, CCLabelBMFont*& outLabel, SEL_MenuHandler handler) {
			if (!label || outLabel) return;

			auto halfWidth = label->getContentSize().width * label->getScale() * 0.5f;
			auto position = toContainer(container, label, { halfWidth + 26.f, 0.f });

			this->ensureVolumeMenu(container);

			auto percent = ui::makePercentButton(outLabel, this, handler, 0.36f);
			percent->setPosition(position);
			m_fields->volumeMenu->addChild(percent);
		};

		add(ui::findLabel(container, "Music"), m_fields->musicPercent,
			menu_selector(DitebOptionsLayer::onMusicPercent));
		add(ui::findLabel(container, "SFX"), m_fields->sfxPercent,
			menu_selector(DitebOptionsLayer::onSfxPercent));
	}

	void refreshVolumeLabels() {
		auto gameManager = GameManager::sharedState();
		if (!gameManager) return;

		if (m_fields->musicPercent) {
			m_fields->musicPercent->setString(audio::formatPercent(gameManager->m_bgVolume).c_str());
		}
		if (m_fields->sfxPercent) {
			m_fields->sfxPercent->setString(audio::formatPercent(gameManager->m_sfxVolume).c_str());
		}
		if (m_fields->menuMusicPercent) {
			m_fields->menuMusicPercent->setString(audio::formatPercent(audio::menuMusicVolume()).c_str());
		}
	}

	void onMenuMusicSlider(CCObject* sender) {
		auto thumb = typeinfo_cast<SliderThumb*>(sender);
		if (!thumb) return;

		auto value = thumb->getValue();
		if (value < 0.03f) value = 0.f;

		audio::setMenuMusicVolume(value);
		this->refreshVolumeLabels();
	}

	void onMusicPercent(CCObject* sender) {
		auto gameManager = GameManager::sharedState();
		auto current = gameManager ? gameManager->m_bgVolume : 0.5f;

		Ref<DitebOptionsLayer> self = this;
		diteb::VolumeInputPopup::create(
			"Music Volume", current,
			[this, self](float value) {
				audio::setMusicVolume(value);
				if (m_musicSlider) m_musicSlider->setValue(value);
				if (m_fields->menuMusicSlider) {
					m_fields->menuMusicSlider->setValue(audio::menuMusicVolume());
				}
				this->refreshVolumeLabels();
			}
		)->show();
	}

	void onSfxPercent(CCObject* sender) {
		auto gameManager = GameManager::sharedState();
		auto current = gameManager ? gameManager->m_sfxVolume : 0.5f;

		Ref<DitebOptionsLayer> self = this;
		diteb::VolumeInputPopup::create(
			"SFX Volume", current,
			[this, self](float value) {
				audio::setSfxVolume(value);
				if (m_sfxSlider) m_sfxSlider->setValue(value);
				this->refreshVolumeLabels();
			}
		)->show();
	}

	void onMenuMusicPercent(CCObject* sender) {
		Ref<DitebOptionsLayer> self = this;
		diteb::VolumeInputPopup::create(
			"Menu Music Volume", audio::menuMusicVolume(),
			[this, self](float value) {
				audio::setMenuMusicVolume(value);
				if (m_fields->menuMusicSlider) {
					m_fields->menuMusicSlider->setValue(value);
				}
				this->refreshVolumeLabels();
			}
		)->show();
	}
};
