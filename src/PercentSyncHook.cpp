#include "UIHelpers.hpp"

#include <Geode/binding/SliderTouchLogic.hpp>
#include <Geode/modify/SliderTouchLogic.hpp>

using namespace geode::prelude;

/**
 * Geometry Dash moves the thumb of a slider itself and only calls the slider's handler when
 * the thumb is let go. The percentage fields therefore never saw a drag in progress.
 *
 * This is the missing piece: every time a thumb is dragged the registered fields are brought
 * up to date in the same frame, which is how the Menu Music slider in the main menu settings
 * behaves (it is the slider this mod creates itself, so it always reported live).
 */
class $modify(DitebSliderTouchLogic, SliderTouchLogic) {
	void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) {
		SliderTouchLogic::ccTouchMoved(touch, event);
		diteb::ui::notifyVolumeDrag();
	}

	void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) {
		SliderTouchLogic::ccTouchEnded(touch, event);
		diteb::ui::notifyVolumeDrag();
	}
};
