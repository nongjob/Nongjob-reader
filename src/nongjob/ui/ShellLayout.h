#pragma once
#include <algorithm>

namespace nongjob::ui {
// Theme-independent geometry for the button-driven portrait shell.
// The board supplies physical viewable insets; the shell owns its chrome.
struct Box {
  int x, y, width, height;
};
struct Layout {
  Box safe;
  int headerHeight, top, bottom, footer, hintHeight;
};
constexpr int hintHeight(int small, bool hints) {
  return hints ? std::max(32, small + 12) : 0;
}
constexpr Layout makeLayout(int width, int height, int insetTop, int insetRight,
                            int insetBottom, int insetLeft, int small, int body,
                            bool hints, bool inverted) {
  const int h = hintHeight(small, hints);
  const Box safe{insetLeft, insetTop + (inverted ? h : 0),
                 std::max(0, width - insetLeft - insetRight),
                 std::max(0, height - insetTop - insetBottom - h)};
  const int header = std::max(1, small) + std::max(1, body) + 18;
  const int top = safe.y + header + 6;
  const int footer = safe.y + safe.height - small - 8;
  return {safe, header, top, std::max(top, footer - small - 18), footer, h};
}
}  // namespace nongjob::ui
