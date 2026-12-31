#include "AudioSettings.hpp"
#include "UIHelpers.hpp"

#include <Geode/binding/CCMenuItemToggler.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/OptionsLayer.hpp>
#include <Geode/binding/Slider.hpp>
#include <Geode/binding/SliderThumb.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include <Geode/ui/TextInput.hpp>

#include <cmath>
#include <functional>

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
	constexpr float MENU_FIELD_OFFSET_Y = -20.f;
	constexpr float FIELD_SCALE = 0.32f;
	//! a thumb that moved less than this is not considered moved (pixel quantisation)
	constexpr float THUMB_EPSILON = 0.0005f;
}

/**
 * The main menu "Settings" layer.
 *
 * - "Menu Music" stops being an on/off checkbox and becomes a real volume slider that is
 *   completely independent from the Music slider.
 * - Next to the Music and SFX titles there is a small percentage field: click it and type the
 *   exact value (decimals allowed) - no extra window.
 * - Everything is kept in sync every frame, so dragging a slider updates the field at once.
 */
class $modify(DitebOptionsLayer, OptionsLayer) {
public:
	struct Fields {
		Slider* menuMusicSlider = nullptr;
		TextInput* musicField = nullptr;
		TextInput* sfxField = nullptr;
		TextInput* menuMusicField = nullptr;

		float lastMusicThumb = -1.f;
		float lastSfxThumb = -1.f;
		float lastMenuMusicThumb = -1.f;

		int dragListener = 0;
	};

	void customSetup() {
		OptionsLayer::customSetup();

		if (!Mod::get()->getSettingValue<bool>("enable_audio_controls")) return;

		// the checkbox is gone, so the "menu music off" switch must never stay on
		audio::ensureMenuMusicEnabled();

		auto container = this->m_mainLayer ? static_cast<CCNode*>(this->m_mainLayer)
										   : static_cast<CCNode*>(this);

		this->setupVanillaSliders();
		this->buildMenuMusic(container);
		this->buildPercentFields(container);
		this->syncVolumeFields();

		// the slider callbacks of the game do not fire for every step of a drag, so a drag is
		// reported by the `SliderTouchLogic` hook and the fields are also checked every frame
		if (!m_fields->dragListener) {
			m_fields->dragListener = ui::addVolumeDragListener(this, [this] {
				this->syncVolumeFields();
			});
		}
		this->scheduleUpdate();
	}

	void update(float dt) override {
		OptionsLayer::update(dt);
		this->syncVolumeFields();
	}

	void musicSliderChanged(CCObject* sender) {
		OptionsLayer::musicSliderChanged(sender);

		// the vanilla handler pushes the Music volume into the audio engine - put the menu
		// track back on its own volume
		audio::applyMenuMusicVolume();
		this->syncVolumeFields();
	}

	void sfxSliderChanged(CCObject* sender) {
		OptionsLayer::sfxSliderChanged(sender);
		this->syncVolumeFields();
	}

private:
	/// Two things happen here: the game is told to report every step of a drag (by default it
	/// only reports the final value, which is why the percentages used to lag behind), and the
	/// remembered thumb positions are seeded so opening the layer does not "correct" anything.
	void setupVanillaSliders() {
		if (this->m_musicSlider) {
			this->m_musicSlider->setLiveDragging(true);
			m_fields->lastMusicThumb = this->m_musicSlider->getValue();
		}
		if (this->m_sfxSlider) {
			this->m_sfxSlider->setLiveDragging(true);
			m_fields->lastSfxThumb = this->m_sfxSlider->getValue();
		}
	}

	//! world position of a node / node + offset, expressed in `container`'s coordinate space
	CCPoint toContainer(CCNode* container, CCNode* node, CCPoint const& offset = { 0.f, 0.f }) {
		if (!node) return { 0.f, 0.f };
		auto parent = node->getParent();
		auto position = node->getPosition() + offset;
		auto world = parent ? parent->convertToWorldSpace(position) : position;
		return container->convertToNodeSpace(world);
	}

	/// The slider is the master: whenever its thumb moved (the player dragged it) the value is
	/// taken from it. Values typed into the field are written into the thumb and recorded in
	/// `lastThumb`, so they are not overwritten by the (pixel quantised) thumb value.
	template <class Setter>
	void followSlider(Slider* slider, float& lastThumb, Setter setter) {
		if (!slider) return;
		auto value = slider->getValue();
		if (std::fabs(value - lastThumb) <= THUMB_EPSILON) return;

		lastThumb = value;
		setter(value);
	}

	void syncVolumeFields() {
		auto gameManager = GameManager::sharedState();
		if (!gameManager) return;

		this->followSlider(this->m_musicSlider, m_fields->lastMusicThumb, [](float value) {
			audio::setMusicVolume(value);
		});
		this->followSlider(this->m_sfxSlider, m_fields->lastSfxThumb, [](float value) {
			audio::setSfxVolume(value);
		});
		this->followSlider(m_fields->menuMusicSlider, m_fields->lastMenuMusicThumb, [](float value) {
			audio::setMenuMusicVolume(value);
		});

		// the thumb is what the player drags, so it is the source of truth for the number
		auto music = this->m_musicSlider ? this->m_musicSlider->getValue() : gameManager->m_bgVolume;
		auto sfx = this->m_sfxSlider ? this->m_sfxSlider->getValue() : gameManager->m_sfxVolume;

		ui::syncPercentField(m_fields->musicField, music);
		ui::syncPercentField(m_fields->sfxField, sfx);
		ui::syncPercentField(m_fields->menuMusicField, audio::menuMusicVolume());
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
		slider->setLiveDragging(true);
		slider->setPosition({ x, y });
		container->addChild(slider, 6);
		slider->setValue(audio::menuMusicVolume());
		m_fields->menuMusicSlider = slider;
		m_fields->lastMenuMusicThumb = slider->getValue();

		auto field = ui::makePercentField(
			m_fields->menuMusicField,
			[this](float value) { this->onMenuMusicTyped(value); },
			FIELD_SCALE
		);
		field->setPosition({ x, y + MENU_FIELD_OFFSET_Y });
		container->addChild(field, 7);
	}

	void buildPercentFields(CCNode* container) {
		auto add = [&](CCLabelBMFont* label, TextInput*& outField, std::function<void(float)> apply) {
			if (!label || outField) return;

			auto halfWidth = label->getContentSize().width * label->getScale() * 0.5f;
			auto position = toContainer(container, label, { halfWidth + 26.f, 0.f });

			auto field = ui::makePercentField(outField, std::move(apply), FIELD_SCALE);
			field->setPosition(position);
			container->addChild(field, 7);
		};

		add(ui::findLabel(container, "Music"), m_fields->musicField, [this](float value) {
			this->onMusicTyped(value);
		});
		add(ui::findLabel(container, "SFX"), m_fields->sfxField, [this](float value) {
			this->onSfxTyped(value);
		});
	}

	void setSliderValue(Slider* slider, float& lastThumb, float value) {
		if (!slider) return;
		slider->setValue(value);
		// the thumb snaps to a pixel, remember where it landed so the value that was typed
		// is not replaced by the snapped one on the next frame
		lastThumb = slider->getValue();
	}

	void onMusicTyped(float value) {
		audio::setMusicVolume(value);
		this->setSliderValue(this->m_musicSlider, m_fields->lastMusicThumb, value);
		this->syncVolumeFields();
	}

	void onSfxTyped(float value) {
		audio::setSfxVolume(value);
		this->setSliderValue(this->m_sfxSlider, m_fields->lastSfxThumb, value);
		this->syncVolumeFields();
	}

	void onMenuMusicTyped(float value) {
		audio::setMenuMusicVolume(value);
		this->setSliderValue(m_fields->menuMusicSlider, m_fields->lastMenuMusicThumb, value);
		this->syncVolumeFields();
	}

	void onMenuMusicSlider(CCObject* sender) {
		auto thumb = typeinfo_cast<SliderThumb*>(sender);
		if (!thumb) return;

		auto value = thumb->getValue();
		if (value < 0.03f) value = 0.f;

		m_fields->lastMenuMusicThumb = value;
		audio::setMenuMusicVolume(value);
		this->syncVolumeFields();
	}
};
