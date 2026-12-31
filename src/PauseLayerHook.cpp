#include "AudioSettings.hpp"
#include "UIHelpers.hpp"

#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/PauseLayer.hpp>
#include <Geode/binding/Slider.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/TextInput.hpp>

#include <cmath>

using namespace geode::prelude;
using namespace diteb;

namespace {
	constexpr float FIELD_SCALE = 0.38f;
	//! the pause sliders are drawn at 0.7, so their groove is 140 wide - the field goes just
	//! past its right end, next to the slider instead of on top of it
	constexpr float FIELD_OFFSET_X = 74.f;
	constexpr float THUMB_EPSILON = 0.0005f;
}

/**
 * The pause menu already has the Music and SFX sliders - this puts the same inline percentage
 * field next to them, so both can be set exactly (decimals allowed) instead of being dragged.
 *
 * The field follows the thumb, not the game's volume: the thumb is what the player drags, so
 * the number moves with it, exactly like the Menu Music slider of the main menu settings.
 * Dragging is reported by the `SliderTouchLogic` hook (`PercentSyncHook.cpp`), the rest is a
 * per frame check for volumes that are changed from somewhere else (keybinds, other mods).
 *
 * Menu Music is intentionally not here: it belongs to the main menu settings only.
 */
class $modify(DitebPauseLayer, PauseLayer) {
public:
	struct Fields {
		TextInput* musicField = nullptr;
		TextInput* sfxField = nullptr;

		float lastMusic = -1.f;
		float lastSfx = -1.f;

		int dragListener = 0;
	};

	void customSetup() {
		PauseLayer::customSetup();

		if (!Mod::get()->getSettingValue<bool>("enable_audio_controls")) return;

		this->setupVanillaSliders();
		this->buildPercentFields();
		this->syncFields();

		// three ways to notice a change, all of them cheap: the drag hook (instant), this
		// selector every frame and `update` (in case the game schedules it on the layer)
		if (!m_fields->dragListener) {
			m_fields->dragListener = ui::addVolumeDragListener(this, [this] {
				this->syncFields();
			});
		}
		this->schedule(schedule_selector(DitebPauseLayer::pollSliders), 0.0f);
		this->scheduleUpdate();
	}

	void update(float dt) override {
		PauseLayer::update(dt);
		this->syncFields();
	}

	void pollSliders(float) {
		this->syncFields();
	}

	void musicSliderChanged(CCObject* sender) {
		PauseLayer::musicSliderChanged(sender);
		this->syncFields();
	}

	void sfxSliderChanged(CCObject* sender) {
		PauseLayer::sfxSliderChanged(sender);
		this->syncFields();
	}

	void volumeChanged() {
		PauseLayer::volumeChanged();
		// the keybinds moved the volumes and the sliders followed them - remember where the
		// thumbs are so the values are not pushed back
		if (this->m_musicSlider) m_fields->lastMusic = this->m_musicSlider->getValue();
		if (this->m_sfxSlider) m_fields->lastSfx = this->m_sfxSlider->getValue();
		this->syncFields();
	}

private:
	/// The game only reports the final value of a drag by default - with live dragging it
	/// reports every step, which is what keeps the percentage fields in sync.
	void setupVanillaSliders() {
		if (this->m_musicSlider) {
			this->m_musicSlider->setLiveDragging(true);
			m_fields->lastMusic = this->m_musicSlider->getValue();
		}
		if (this->m_sfxSlider) {
			this->m_sfxSlider->setLiveDragging(true);
			m_fields->lastSfx = this->m_sfxSlider->getValue();
		}
	}

	/// The slider is the master: whenever its thumb moved the volume follows it.
	template <class Setter>
	void followSlider(Slider* slider, float& lastThumb, Setter setter) {
		if (!slider) return;

		auto value = slider->getValue();
		if (std::fabs(value - lastThumb) <= THUMB_EPSILON) return;

		lastThumb = value;
		setter(value);
	}

	void syncFields() {
		if (!m_fields->musicField && !m_fields->sfxField) return;

		auto gameManager = GameManager::sharedState();
		if (!gameManager) return;

		this->followSlider(this->m_musicSlider, m_fields->lastMusic, [](float value) {
			audio::setMusicVolume(value);
		});
		this->followSlider(this->m_sfxSlider, m_fields->lastSfx, [](float value) {
			audio::setSfxVolume(value);
		});

		auto music = this->m_musicSlider ? this->m_musicSlider->getValue()
										 : gameManager->m_bgVolume;
		auto sfx = this->m_sfxSlider ? this->m_sfxSlider->getValue() : gameManager->m_sfxVolume;

		ui::syncPercentField(m_fields->musicField, music);
		ui::syncPercentField(m_fields->sfxField, sfx);
	}

	void buildPercentFields() {
		auto content = this->m_musicSlider ? this->m_musicSlider->getParent() : nullptr;
		if (!content && this->m_sfxSlider) content = this->m_sfxSlider->getParent();
		if (!content) return;

		auto add = [&](Slider* slider, TextInput*& outField) {
			if (!slider || outField) return;

			auto node = ui::makePercentField(
				outField, [this, slider](float value) { this->onTyped(slider, value); },
				FIELD_SCALE
			);
			node->setPosition(slider->getPosition() + CCPoint { FIELD_OFFSET_X, 0.f });
			content->addChild(node, 100);
		};

		add(this->m_musicSlider, m_fields->musicField);
		add(this->m_sfxSlider, m_fields->sfxField);
	}

	void onTyped(Slider* slider, float value) {
		auto isSfx = slider && slider == this->m_sfxSlider;

		if (isSfx) {
			audio::setSfxVolume(value);
		}
		else if (slider) {
			audio::setMusicVolume(value);
		}

		if (slider) {
			slider->setValue(value);
			// the thumb snaps to a pixel - remember where it landed, so the value that was
			// typed is not replaced by the snapped one on the next frame
			auto snapped = slider->getValue();
			(isSfx ? m_fields->lastSfx : m_fields->lastMusic) = snapped;
		}

		this->syncFields();
	}
};
