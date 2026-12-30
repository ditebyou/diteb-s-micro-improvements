#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <asp/fs.hpp>

#include <vector>

namespace diteb {
	/// The AML to CML converter window: every `.aml` in the mod's `aml` folder is listed and can
	/// be converted into an xdBot `.cml` macro, one by one or all at once.
	class MacroConverterPopup : public geode::Popup {
	public:
		static MacroConverterPopup* create();

	protected:
		bool init();

		void rebuildList();
		void convertOne(asp::fs::Path const& amlPath);
		void convertAll();

		geode::ScrollLayer* m_scroll = nullptr;
		cocos2d::CCLabelBMFont* m_status = nullptr;
		std::vector<asp::fs::Path> m_files;
	};
}
