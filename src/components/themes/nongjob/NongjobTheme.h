#pragma once
#include "components/themes/lyra/LyraTheme.h"
namespace NongjobMetrics {
inline constexpr ThemeMetrics values=[]{
  auto m=LyraMetrics::values;
  m.topPadding=8;m.verticalSpacing=10;m.contentSidePadding=16;
  m.listRowHeight=46;m.listWithSubtitleRowHeight=66;m.listRowGap=3;
  m.listRowRadius=5;m.listInset=12;m.listSidePadding=14;
  m.listSelectionStyle=0;m.listScrollWidth=2;m.listTitleBold=false;
  m.headerSidePadding=18;m.headerUnderlineSize=1;m.headerTitleAlign=0;
  m.menuRowHeight=52;m.menuSpacing=5;m.tabSpacing=6;m.tabBarHeight=42;
  m.scrollBarWidth=2;m.scrollBarRightOffset=4;
  m.popupCornerRadius=6;m.popupFrameThickness=1;m.popupMarginX=18;m.popupTextBold=false;
  m.controlRadius=6;m.sheetRadius=8;m.capsuleRadius=6;
  m.optionPopupInnerPadding=16;m.optionPopupSelectionVPadding=8;
  m.statusBarHorizontalMargin=10;
  return m;
}();
}
class NongjobTheme final:public LyraTheme {
 public:
  void drawButtonMenu(GfxRenderer& renderer,Rect rect,int buttonCount,int selectedIndex,
      const std::function<std::string(int)>& buttonLabel,
      const std::function<UIIcon(int)>& rowIcon) const override;
};
