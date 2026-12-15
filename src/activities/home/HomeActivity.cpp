#include "HomeActivity.h"
#include "nongjob/ui/ShellChrome.h"

#include <Bitmap.h>
#include <BoardConfig.h>
#include <Epub.h>
#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalDisplay.h>
#include <HalStorage.h>
#include <I18n.h>
#include <LibraryBuilder.h>
#include <LibraryIndexFile.h>
#include <Memory.h>
#include <Txt.h>
#include <Utf8.h>
#include <Xtc.h>

#include <algorithm>
#include <cstring>
#include <cstdio>
#include <utility>
#include <vector>

#include "CrossPointSettings.h"
#include "ModernHomeLayout.h"
#include "PocketCompanionActivity.h"
#include "PocketModels.h"
#include "CompanionMenuUi.h"
#include "BibleNavigationActivity.h"
#include "BibleSearchActivity.h"
#include "BiblePlanActivity.h"
#include "BibleHomeActivity.h"
#include "activities/settings/CalmDashboardActivity.h"
#include "activities/settings/PublicReadyActivity.h"
#include "activities/library/LibraryListActivity.h"
#include <HalClock.h>
#include <ctime>
#include "DictionaryLookupActivity.h"
#include "CrossPointState.h"
#include "HapticFeedback.h"
#include "MappedInputManager.h"
#include "OpdsServerStore.h"
#include "RecentBooksStore.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "components/icons/book.h"
#include "components/icons/library.h"
#include "components/icons/folder.h"
#include "components/icons/blocks.h"
#include "components/icons/settings2.h"
#include "components/icons/transfer.h"
#include "util/BookProgress.h"

namespace {
bool modernEnabled(GfxRenderer& renderer,bool coverGrid,calmDashboard::MenuTheme theme){
  if(coverGrid||BoardConfig::hasTouch()||renderer.getScreenWidth()>=renderer.getScreenHeight()||theme==calmDashboard::MenuTheme::System)return false;
  const auto safe=UITheme::getInstance().getScreenSafeArea(renderer,true);
  return safe.width>=200&&safe.height>=240;
}
const uint8_t* minimalIcon(UIIcon icon){
  switch(icon){case Book:case Recent:return BookIcon;case Folder:return FolderIcon;
    case Library:return LibraryIcon;case Settings:return Settings2Icon;case Transfer:return TransferIcon;
    default:return BlocksIcon;}
}
}  // namespace

int HomeActivity::getMenuItemCount() const {
  int count = coverGridUi ? 4 : 5;  // Daily Verse, File Browser, Library, File transfer, Settings
  if (!recentBooks.empty()) {
    count += recentBooks.size();
  }
  if (slotItem() != HomeMenuItem::NONE) {
    count++;
  }
  if(coverGridUi)++count;
  else if(!BoardConfig::hasTouch())count+=5+(modernEnabled(renderer,false,homeWidgets_.theme)?1:0);
  return count;
}

void HomeActivity::loadRecentBooks(int maxBooks) {
  recentBooks.clear();
  const auto& books = RECENT_BOOKS.getBooks();
  recentBooks.reserve(coverGridUi ? maxBooks : std::min(static_cast<int>(books.size()), maxBooks));

  for (const RecentBook& book : books) {
    // Limit to maximum number of recent books
    if (recentBooks.size() >= maxBooks) {
      break;
    }

    // Skip if file no longer exists
    if (RecentBooksStore::isMissing(book)) {
      continue;
    }

    recentBooks.push_back(book);
  }
}

void HomeActivity::fillCoverGridFromLibrary() {
  if (recentBooks.size() >= CoverGridHomeUi::MAX_BOOKS) return;
  // Keep the index and record together off the task stack; reuse for every row.
  struct LibraryReader {
    library::LibraryIndexFile index;
    library::ClixRecord record;
  };
  auto reader = makeUniqueNoThrow<LibraryReader>();
  if (!reader) {
    LOG_ERR("HOME", "OOM: library index");
    return;
  }
  auto& index = reader->index;
  auto& record = reader->record;
  if (!index.open(library::libraryIndexPath())) {
    index.close();
    GUI.drawPopup(renderer, tr(STR_LIBRARY_REBUILDING));
    library::BuildStats stats;
    if (!library::buildLibraryIndex("/", stats, SETTINGS.libraryUseMetadata != 0) ||
        !index.open(library::libraryIndexPath())) {
      LOG_ERR("HOME", "Cannot populate cover grid from library");
      return;
    }
  }
  for (uint16_t row = 0; row < index.bookCount() && recentBooks.size() < CoverGridHomeUi::MAX_BOOKS; ++row) {
    RecentBook book;
    if (!index.readRecord(index.ordinalForRow(library::SortOrder::RecentDesc, row), record) ||
        !index.readPath(record, book.path))
      continue;
    if (std::any_of(recentBooks.begin(), recentBooks.end(),
                    [&](const RecentBook& existing) { return existing.path == book.path; }) ||
        RecentBooksStore::isMissing(book))
      continue;
    if (!index.readTitle(record, book.title) && !index.readName(record, book.title)) continue;
    index.readAuthor(record, book.author);
    if (index.ioFailed()) break;
    recentBooks.push_back(std::move(book));
  }
}

// Books whose cover could not be made this boot; not tried again on every
// return to Home.
static std::vector<std::string> gridCoverFailures;

static bool gridCoverFailed(const std::string& path) {
  return std::find(gridCoverFailures.begin(), gridCoverFailures.end(), path) != gridCoverFailures.end();
}

void HomeActivity::resolveGridCoverPaths() {
  for (auto& book : recentBooks) {
    if (gridCoverFailed(book.path)) {
      book.coverBmpPath.clear();
      continue;
    }
    if (!book.coverBmpPath.empty()) continue;
    // Constructors only derive cache paths; no metadata parsing or image generation.
    // Keep these large objects off the task stack and release each before the next book.
    if (FsHelpers::hasReflowableBookExtension(book.path)) {
      auto epub = makeUniqueNoThrow<Epub>(book.path, "/.crosspoint");
      if (!epub) {
        LOG_ERR("HOME", "OOM: EPUB thumbnail path");
        continue;
      }
      book.coverBmpPath = epub->getThumbBmpPath();
    } else if (FsHelpers::hasXtcExtension(book.path)) {
      auto xtc = makeUniqueNoThrow<Xtc>(book.path, "/.crosspoint");
      if (!xtc) {
        LOG_ERR("HOME", "OOM: XTC thumbnail path");
        continue;
      }
      book.coverBmpPath = xtc->getThumbBmpPath();
    }
  }
}

void HomeActivity::loadGridCover(RecentBook& book, int height, bool& showingLoading, Rect& popupRect) {
  if (gridCoverFailed(book.path)) {
    book.coverBmpPath.clear();
    return;
  }
  if (!book.coverBmpPath.empty() && Storage.exists(UITheme::getCoverThumbPath(book.coverBmpPath, height).c_str()))
    return;

  const auto showLoadingOnce = [&] {
    if (showingLoading) return;
    showingLoading = true;
    if (carousel_) {
      nongjob::ui::loading(renderer, tr(STR_LOADING_POPUP));
      return;
    }
    popupRect = GUI.drawPopup(renderer, tr(STR_LOADING_POPUP));
    GUI.fillPopupProgress(renderer, popupRect, 0);
  };

  // Only one parser lives at a time; EPUB/XTC objects exceed the stack budget.
  if (FsHelpers::hasReflowableBookExtension(book.path)) {
    auto epub = makeUniqueNoThrow<Epub>(book.path, "/.crosspoint");
    if (!epub) {
      LOG_ERR("HOME", "OOM: cover EPUB");
      return;
    }
    book.coverBmpPath = epub->getThumbBmpPath();
    const auto thumbPath = epub->getThumbBmpPath(height);
    if (Storage.exists(thumbPath.c_str())) return;

    const bool isTextBook = Txt::isTxtOrMd(book.path);
    const auto companionCover = isTextBook ? Txt::findCompanionCoverImage(book.path) : std::string();
    if (isTextBook && companionCover.empty()) {
      gridCoverFailures.push_back(book.path);
      book.coverBmpPath.clear();
      return;
    }

    showLoadingOnce();
    if (isTextBook) {
      epub->setupCacheDir();
      if (Txt::convertCoverImageToBmp(companionCover, thumbPath, height)) return;
    } else if (epub->generateThumbBmpFromSource(height)) {
      return;
    }
  } else if (FsHelpers::hasXtcExtension(book.path)) {
    auto xtc = makeUniqueNoThrow<Xtc>(book.path, "/.crosspoint");
    if (!xtc) {
      LOG_ERR("HOME", "OOM: cover XTC");
      return;
    }
    book.coverBmpPath = xtc->getThumbBmpPath();
    if (Storage.exists(xtc->getThumbBmpPath(height).c_str())) return;
    if (xtc->load()) {
      showLoadingOnce();
      if (xtc->generateThumbBmp(height)) return;
    }
  }
  gridCoverFailures.push_back(book.path);
  book.coverBmpPath.clear();
}

bool HomeActivity::loadRecentCovers(int coverHeight) {
  recentsLoading = true;
  bool gridChanged = false;
  bool showingLoading = false;
  Rect popupRect;

  int progress = 0;
  for (RecentBook& book : recentBooks) {
    // The cover grid shares one slot size; generating at any other height
    // would rescale the dithered thumb at draw time and alias badly.
    const int thumbHeight = coverGridUi ? coverGridUi->thumbHeightFor() : coverHeight;
    if (coverGridUi) {
      const bool hadPath = !book.coverBmpPath.empty();
      loadGridCover(book, thumbHeight, showingLoading, popupRect);
      gridChanged = gridChanged || showingLoading || hadPath != !book.coverBmpPath.empty();
      ++progress;
      if (showingLoading) GUI.fillPopupProgress(renderer, popupRect, progress * 100 / recentBooks.size());
      continue;
    }
    if (!book.coverBmpPath.empty()) {
      std::string coverPath = UITheme::getCoverThumbPath(book.coverBmpPath, thumbHeight);
      if (!Storage.exists(coverPath.c_str())) {
        // If epub/txt/md, try to load the metadata for title/author and cover
        if (FsHelpers::hasReflowableBookExtension(book.path)) {
          Epub epub(book.path, "/.crosspoint");
          // Skip loading css since we only need metadata here
          const bool cacheLoaded = epub.load(false, true);

          // Try to generate thumbnail image for Continue Reading card
          if (!showingLoading) {
            showingLoading = true;
            popupRect = GUI.drawPopup(renderer, tr(STR_LOADING_POPUP));
          }
          GUI.fillPopupProgress(renderer, popupRect, 10 + progress * (90 / recentBooks.size()));
          // Without a book cache (e.g. after "Delete Book Cache") there is no cached metadata,
          // so read the cover location straight from the EPUB.
          bool success =
              cacheLoaded ? epub.generateThumbBmp(thumbHeight) : epub.generateThumbBmpFromSource(thumbHeight);
          // A cache moved from older firmware leaves the stored path stale.
          book.coverBmpPath = success ? epub.getThumbBmpPath() : "";
          RECENT_BOOKS.updateBook(book.path, book.title, book.author, book.coverBmpPath);
          coverRendered = false;
          requestUpdate();
        } else if (FsHelpers::hasXtcExtension(book.path)) {
          // Handle XTC file
          Xtc xtc(book.path, "/.crosspoint");
          if (xtc.load()) {
            // Try to generate thumbnail image for Continue Reading card
            if (!showingLoading) {
              showingLoading = true;
              popupRect = GUI.drawPopup(renderer, tr(STR_LOADING_POPUP));
            }
            GUI.fillPopupProgress(renderer, popupRect, 10 + progress * (90 / recentBooks.size()));
            bool success = xtc.generateThumbBmp(thumbHeight);
            if (!success) {
              RECENT_BOOKS.updateBook(book.path, book.title, book.author, "");
              book.coverBmpPath = "";
            }
            coverRendered = false;
            requestUpdate();
          }
        }
      }
    }
    progress++;
  }

  recentsLoaded = true;
  recentsLoading = false;
  return gridChanged;
}

void HomeActivity::onEnter() {
  Activity::onEnter();

  hasOpdsServers = OPDS_STORE.hasServers();
  // Plugin System is the global opt-in. Once enabled, expose the Plugins entry
  // even when no SD plugins are installed yet so Plugin Hub can be installed
  // from inside the Plugins screen (or users can sideload plugins manually).
  hasPlugins = SETTINGS.pluginsEnabled != 0;

  homeWidgets_={};
  const auto prefs=smartSleep::loadPreferences();homeWidgets_.theme=prefs.menuTheme;calendarBE_=prefs.buddhist;carouselStyle_=prefs.carouselStyle;
  carousel_=prefs.carousel&&!BoardConfig::hasTouch()&&renderer.getScreenWidth()<renderer.getScreenHeight();
  if(carousel_){
    contentPack_=prefs.contentPack;dualEra_=prefs.dualEra;carouselState_.personal=true;carouselState_.daily=prefs.dailyVisible&&contentPack_!=personal::Pack::None;carouselState_.games=prefs.games;carouselState_.today=prefs.today;carouselState_.order=prefs.pageOrder;
    loadRecentBooks(4);hasContinueReading=!recentBooks.empty();
    if(hasContinueReading){continueReadingProgress=loadBookProgress(recentBooks.front().path);resolveGridCoverPaths();}
    if(initialMenuItem==HomeMenuItem::DAILY_VERSE&&carouselState_.daily)carouselState_.page=pocketCarousel::Bible;
    else if(initialMenuItem==HomeMenuItem::LIBRARY||initialMenuItem==HomeMenuItem::FILE_BROWSER)carouselState_.page=pocketCarousel::LibraryPage;
    else if(initialMenuItem==HomeMenuItem::SETTINGS_MENU||initialMenuItem==HomeMenuItem::FILE_TRANSFER||initialMenuItem==HomeMenuItem::PLUGINS||initialMenuItem==HomeMenuItem::OPDS_BROWSER)carouselState_.page=pocketCarousel::Tools;
    requestUpdate();return;
  }
  const auto& metrics = UITheme::getInstance().getMetrics();
  if (UITheme::getInstance().hasCoverGridHome()&&!modernEnabled(renderer,false,homeWidgets_.theme)) {
    // Screen-lifetime interaction tables and component properties exceed the stack budget.
    coverGridUi = makeUniqueNoThrow<CoverGridHomeUi>(renderer);
    if (!coverGridUi) LOG_ERR("HOME", "OOM: cover grid UI; using standard home");
  }
  loadRecentBooks(coverGridUi ? CoverGridHomeUi::MAX_BOOKS : metrics.homeRecentBooksCount);
  hasContinueReading = !recentBooks.empty();
  if (coverGridUi) {
    fillCoverGridFromLibrary();
    resolveGridCoverPaths();
    const HomeMenuItem slot = slotItem();
    coverGridUi->begin(recentBooks,
                       slot == HomeMenuItem::PLUGINS        ? CoverGridHomeUi::SlotTab::PLUGINS
                       : slot == HomeMenuItem::OPDS_BROWSER ? CoverGridHomeUi::SlotTab::OPDS
                                                            : CoverGridHomeUi::SlotTab::NONE,
                       hasContinueReading);
  } else if (hasContinueReading) {
    continueReadingProgress = loadBookProgress(recentBooks.front().path);
  }

  if(modernEnabled(renderer,!!coverGridUi,homeWidgets_.theme)){
    homeWidgets_=smartSleep::loadHomeSnapshot();
    resolveGridCoverPaths();
  }
  const auto base = static_cast<int>(recentBooks.size());
  selectorIndex = initialMenuItem == HomeMenuItem::NONE ? 0 : base + menuItemToIndex(initialMenuItem, slotItem(), !coverGridUi);

  // Trigger first update
  requestUpdate();
}

void HomeActivity::onExit() {
  Activity::onExit();

  coverGridUi.reset();

  // Free the stored cover buffer if any
  freeCoverBuffer();
}

bool HomeActivity::storeCoverBuffer() {
  // render() must have already set the cover rect; without it we'd be back to
  // cloning the whole framebuffer.
  if (coverRectW <= 0 || coverRectH <= 0) return false;
  freeCoverBuffer();
  const size_t needed = renderer.getRegionByteSize(coverRectX, coverRectY, coverRectW, coverRectH);
  if (needed == 0) return false;
  coverBuffer = static_cast<uint8_t*>(malloc(needed));
  if (!coverBuffer) {
    LOG_ERR("HOME", "OOM: cover buffer (%u bytes)", (unsigned)needed);
    return false;
  }
  coverBufferSize = needed;
  coverBufferInverted = display.isInverted();
  if (!renderer.copyRegionToBuffer(coverRectX, coverRectY, coverRectW, coverRectH, coverBuffer, coverBufferSize)) {
    free(coverBuffer);
    coverBuffer = nullptr;
    coverBufferSize = 0;
    return false;
  }
  return true;
}

bool HomeActivity::restoreCoverBuffer() {
  if (!coverBuffer || coverRectW <= 0 || coverRectH <= 0) return false;
  return renderer.copyBufferToRegion(coverRectX, coverRectY, coverRectW, coverRectH, coverBuffer, coverBufferSize);
}

void HomeActivity::freeCoverBuffer() {
  if (coverBuffer) {
    free(coverBuffer);
    coverBuffer = nullptr;
  }
  coverBufferSize = 0;
  coverBufferStored = false;
}

void HomeActivity::loop() {
  if(carousel_&&publicReady::takeFreshInstall()){
    if(auto a=makeUniqueNoThrow<PublicReadyActivity>(renderer,mappedInput,true)){
      startActivityForResult(std::move(a),[this](const ActivityResult&){refreshCarouselPrefs();});return;
    }
  }
  if(carousel_){loopCarousel();return;}
  const int menuCount = getMenuItemCount();
  const auto& metrics = UITheme::getInstance().getMetrics();

  auto activateSelection = [this] {
    if (selectorIndex < recentBooks.size()) {
      onRecentBookSelected(recentBooks[selectorIndex].path);
      return;
    }
    const int menuIndex = selectorIndex - static_cast<int>(recentBooks.size());
    const int baseCount=(coverGridUi?4:5)+(slotItem()!=HomeMenuItem::NONE?1:0);
    if(menuIndex>=baseCount&&(coverGridUi||!BoardConfig::hasTouch())){
      const int shortcut=menuIndex-baseCount;
      if(!coverGridUi&&shortcut==5){activityManager.goToSettings(SettingsSection::Reader);return;}
      if(!coverGridUi&&shortcut==4){auto a=makeUniqueNoThrow<DictionaryLookupActivity>(renderer,mappedInput);if(a)activityManager.pushActivity(std::move(a));return;}
      // Home order: Games, Calendar, Weather, Reading Stats.
      constexpr int initial[]={4,1,2,3};
      if((coverGridUi&&shortcut==0)||(!coverGridUi&&shortcut>=0&&shortcut<4)){
        auto pocket=makeUniqueNoThrow<PocketCompanionActivity>(renderer,mappedInput,coverGridUi?0:initial[shortcut]);
        if(pocket)activityManager.pushActivity(std::move(pocket));
        else LOG_ERR("HOME","OOM: Pocket Companion");
      }
      return;
    }
    switch (indexToMenuItem(menuIndex, slotItem(), !coverGridUi)) {
      case HomeMenuItem::DAILY_VERSE:
        onDailyVerseOpen();
        break;
      case HomeMenuItem::FILE_BROWSER:
        onFileBrowserOpen();
        break;
      case HomeMenuItem::LIBRARY:
        onLibraryOpen();
        break;
      case HomeMenuItem::PLUGINS:
        onPluginsOpen();
        break;
      case HomeMenuItem::OPDS_BROWSER:
        onOpdsBrowserOpen();
        break;
      case HomeMenuItem::FILE_TRANSFER:
        onFileTransferOpen();
        break;
      case HomeMenuItem::SETTINGS_MENU:
        onSettingsOpen();
        break;
      default:
        break;
    }
  };

  // Cover grid home splits navigation by button group (see below); the flat
  // next/previous cycle is for the classic list home only.
  if (!coverGridUi) {
    buttonNavigator.onNext([this, menuCount] {
      selectorIndex = ButtonNavigator::nextIndex(selectorIndex, menuCount);
      requestUpdate();
    });

    buttonNavigator.onPrevious([this, menuCount] {
      selectorIndex = ButtonNavigator::previousIndex(selectorIndex, menuCount);
      requestUpdate();
    });
  }

  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Up) {
    selectorIndex = ButtonNavigator::nextIndex(selectorIndex, menuCount);
    requestUpdate();
    return;
  }
  if (swipe == MappedInputManager::SwipeDir::Down) {
    selectorIndex = ButtonNavigator::previousIndex(selectorIndex, menuCount);
    requestUpdate();
    return;
  }

  // Back is otherwise unused on the home menu: open the most recently read
  // book directly (recentBooks is most-recent-first and already pruned of
  // files missing from the SD card).
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) && hasContinueReading && !recentBooks.empty()) {
    onRecentBookSelected(recentBooks[0].path);
    return;
  }

  if (coverGridUi) {
    const int touched = coverGridUi->selectedAction(mappedInput);
    if (touched >= 0 && touched < menuCount) {
      selectorIndex = touched;
      activateSelection();
      return;
    }
    if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
      activateSelection();
      return;
    }
    // Side page buttons walk the covers, front Left/Right walk the tabs
    // (selectorIndex is flat: books first, then the tab items). A press while
    // selection sits in the other band jumps into this band first.
    const int bookCount = static_cast<int>(recentBooks.size());
    const auto cycleBand = [this](const int base, const int count, const int dir) {
      if (count <= 0) return;
      int idx = selectorIndex - base;
      if (idx < 0 || idx >= count) {
        idx = dir > 0 ? 0 : count - 1;
      } else {
        idx = (idx + count + dir) % count;
      }
      selectorIndex = base + idx;
      requestUpdate();
    };
    buttonNavigator.onPressAndContinuous({MappedInputManager::Button::Up},
                                         [&cycleBand, bookCount] { cycleBand(0, bookCount, -1); });
    buttonNavigator.onPressAndContinuous({MappedInputManager::Button::Down},
                                         [&cycleBand, bookCount] { cycleBand(0, bookCount, +1); });
    buttonNavigator.onPressAndContinuous({MappedInputManager::Button::Left}, [this, &cycleBand] {
      const int bookCount = static_cast<int>(recentBooks.size());
      cycleBand(bookCount, getMenuItemCount() - bookCount, -1);
    });
    buttonNavigator.onPressAndContinuous({MappedInputManager::Button::Right}, [this, &cycleBand] {
      const int bookCount = static_cast<int>(recentBooks.size());
      cycleBand(bookCount, getMenuItemCount() - bookCount, +1);
    });
    return;
  }

  // Modern is button-only; never apply the legacy list's touch hitboxes to tiles.
  if (modernEnabled(renderer,false,homeWidgets_.theme)) {
    if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) activateSelection();
    return;
  }

  // Match the rendered cover grid, which lays tiles inside getContentArea()
  // (origin content.x + contentSidePadding, span content.width). Using
  // screen-relative getScreenWidth()/contentSidePadding here offset the touch
  // targets from the drawn covers by content.x on bezel-inset panels (EEGO A4).
  const Rect content = UITheme::getInstance().getContentArea(renderer);
  const int coverColumnCount = std::max(1, metrics.homeRecentBooksCount);
  const int recentCount = std::min(static_cast<int>(recentBooks.size()), coverColumnCount);
  const int coverColumnWidth = (content.width - 2 * metrics.contentSidePadding) / coverColumnCount;
  int touchedBook = -1;
  const auto coverTouch = mappedInput.colTouch(touchedBook, content.x + metrics.contentSidePadding, coverColumnWidth,
                                               recentCount, metrics.homeTopPadding,
                                               metrics.homeTopPadding + metrics.homeCoverTileHeight, coverColumnWidth);
  if (coverTouch != MappedInputManager::RowTouch::None) {
    // No touch-down highlight: repainting it cost a full panel refresh before
    // the tap's own. The tap selects and activates in one refresh.
    if (coverTouch != MappedInputManager::RowTouch::Down) {
      selectorIndex = touchedBook;
      haptic_feedback::touchAction();
      activateSelection();
    }
    return;
  }

  const int menuTop = metrics.homeTopPadding + metrics.homeCoverTileHeight + metrics.homeMenuTopOffset;
  const int renderedMenuCount =
      menuCount - (metrics.homeContinueReadingInMenu ? 0 : static_cast<int>(recentBooks.size()));
  int menuRow = -1;
  // Row height from the theme, not the metrics table: RoundedRaff draws
  // font-derived rows and the touch grid must match the visuals exactly.
  const int menuRowHeight = GUI.getMenuRowHeight(renderer);
  const auto menuTouch = mappedInput.rowTouch(menuRow, menuTop, menuRowHeight + metrics.menuSpacing, renderedMenuCount,
                                              0, INT32_MAX, menuRowHeight);
  if (menuTouch != MappedInputManager::RowTouch::None) {
    const int touchedIndex =
        metrics.homeContinueReadingInMenu ? menuRow : menuRow + static_cast<int>(recentBooks.size());
    if (menuTouch != MappedInputManager::RowTouch::Down) {  // no touch-down highlight, as above
      selectorIndex = touchedIndex;
      haptic_feedback::touchAction();
      activateSelection();
    }
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    activateSelection();
  }
}

void HomeActivity::render(RenderLock&&) {
  if(carousel_){renderCarousel();return;}
  const auto& metrics = UITheme::getInstance().getMetrics();
  const auto pageWidth = renderer.getScreenWidth();
  const auto pageHeight = renderer.getScreenHeight();
  // Content columns clear the bezel insets on rounded panels. The header
  // self-insets in drawHeader, so only the cover/menu need it here.
  const Rect content = UITheme::getInstance().getContentArea(renderer);

  renderer.clearScreen();
  if (coverGridUi) {
    const auto drawGrid = [&] {
      renderer.clearScreen();
      coverGridUi->setSelection(selectorIndex);
      UITheme::getInstance().drawCoverGridHome(*coverGridUi);
      // Front Left/Right walk the tabs, so their hints read Left/Right; the
      // side page buttons (unhinted) walk the covers.
      const auto labels = mappedInput.mapLabels(hasContinueReading ? tr(STR_RESUME) : "", tr(STR_SELECT),
                                                tr(STR_DIR_LEFT), tr(STR_DIR_RIGHT));
      GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
    };
    drawGrid();
    // Slot heights are recorded during the draw above; a change (first layout
    // pass, orientation switch) means the paths must point at those sizes and
    // any missing thumbs must be generated. Resolve the covers before the
    // panel is touched and redraw into the framebuffer, so Home paints once
    // instead of three e-ink refreshes (placeholder, placeholder, covers).
    const bool heightChanged = coverGridUi->takeThumbHeightChanged();
    if (heightChanged) {
      coverGridUi->refreshCoverPaths();
      recentsLoaded = false;
    }
    // Redraw only when the covers changed: the draw above already used them.
    if (!recentsLoaded && !recentsLoading && (loadRecentCovers(CoverGridHomeUi::THUMB_HEIGHT) || heightChanged)) {
      coverGridUi->refreshCoverPaths();
      drawGrid();
      if (coverGridUi->takeThumbHeightChanged()) {
        coverGridUi->refreshCoverPaths();
        recentsLoaded = false;
        requestUpdate();
      }
    }
    renderer.displayBuffer(cleanInitialRefresh && !firstRenderDone ? HalDisplay::HALF_REFRESH
                                                                   : HalDisplay::FAST_REFRESH);
    firstRenderDone = true;
    return;
  }
  // Minimal Home uses the same flat activation indices as the legacy Home.
  // No cover decode or large artwork on this screen.
  if(modernEnabled(renderer,false,homeWidgets_.theme)){
    const auto safe=UITheme::getInstance().getScreenSafeArea(renderer,true);
    const int x=safe.x+16,width=safe.width-32;
    const int lh=renderer.getLineHeight(UI_12_FONT_ID),small=renderer.getLineHeight(UI_10_FONT_ID);
    GUI.drawHeader(renderer,Rect{0,metrics.topPadding,pageWidth,metrics.homeTopPadding-metrics.topPadding},"Nongjob Reader",nullptr,false);
    int y=metrics.homeTopPadding+6;
    const int bottom=safe.y+safe.height-small-8;
    if(homeWidgets_.enabled&&bottom-y>6*lh+100){
      const int clockH=std::min(88,std::max(44,2*lh));
      smartSleep::renderLargeClock(renderer,homeWidgets_.clock.c_str(),x,y,width,clockH);
      y+=clockH+4;
      UITheme::drawCenteredWrappedText(renderer,Rect{x,y,width,small},UI_10_FONT_ID,homeWidgets_.date.c_str(),1);y+=small+6;
      const auto status=homeWidgets_.weather+"  |  "+homeWidgets_.reading;
      UITheme::drawCenteredWrappedText(renderer,Rect{x,y,width,small},UI_10_FONT_ID,status.c_str(),1);y+=small+8;
    }
    const bool focus=homeWidgets_.theme==calmDashboard::MenuTheme::CoverFocus;
    const bool cards=homeWidgets_.theme==calmDashboard::MenuTheme::Cards||focus;
    const int coverH=std::min(focus?180:112,std::max(0,bottom-y-2*std::max(54,lh+small+10)));
    if(!recentBooks.empty()&&coverH>=64){
      if(!recentsLoaded){
        bool loading=false;Rect popup{};
        loadGridCover(recentBooks.front(),120,loading,popup);
        recentsLoaded=true;
        if(loading){requestUpdate();return;}
      }
      const auto& book=recentBooks.front();
      const int cw=std::min(width/3,coverH*2/3);
      bool drawn=false;
      if(!book.coverBmpPath.empty()){
        HalFile f;const auto path=UITheme::getCoverThumbPath(book.coverBmpPath,120);
        if(Storage.openFileForRead("HOME",path,f)){
          Bitmap bm(f);if(bm.parseHeaders()==BmpReaderError::Ok)drawn=renderer.drawBitmap(bm,x+8,y+4,cw,coverH-8);
        }
      }
      if(cards)renderer.drawRoundedRect(x,y,width,coverH,1,6,true);
      const int tx=drawn?x+cw+18:x+12,tw=x+width-12-tx;
      int yy=y+8;
      for(const auto& l:renderer.wrappedText(UI_12_FONT_ID,book.title.c_str(),tw,std::max(1,std::min(3,(coverH-small-20)/lh)))){
        renderer.drawText(UI_12_FONT_ID,tx,yy,l.c_str());yy+=lh;
      }
      if(continueReadingProgress>=0&&yy+small<y+coverH-4){
        const auto progress=std::to_string(continueReadingProgress)+"%";
        renderer.drawText(UI_10_FONT_ID,tx,yy,progress.c_str());
      }
      y+=coverH+8;
    }
    struct Row{std::string label,subtitle;UIIcon icon;int special=0;};
    std::vector<Row> rows;rows.reserve(getMenuItemCount());
    for(size_t n=0;n<recentBooks.size();++n){
      std::string detail=recentBooks[n].title;
      if(n==0&&continueReadingProgress>=0)detail+="  "+std::to_string(continueReadingProgress)+"%";
      rows.push_back({tr(STR_CONTINUE_READING),std::move(detail),Recent});
    }
    rows.push_back({tr(STR_BIBLE_HOME),{},Book});
    rows.push_back({tr(STR_BROWSE_FILES),{},Folder});
    rows.push_back({tr(STR_LIBRARY),{},Library});
    if(slotItem()!=HomeMenuItem::NONE)rows.push_back({hasPlugins?tr(STR_PLUGINS):tr(STR_OPDS_BROWSER),{},Plugins});
    rows.push_back({tr(STR_FILE_TRANSFER),{},Transfer});
    rows.push_back({tr(STR_SETTINGS_TITLE),{},Settings});
    rows.push_back({tr(STR_POCKET_GAMES),{},Blocks,1});
    rows.push_back({tr(STR_POCKET_CALENDAR),{},Blocks,2});
    rows.push_back({tr(STR_POCKET_WEATHER),{},Blocks,3});
    rows.push_back({tr(STR_POCKET_STATS),{},Blocks,4});
    rows.push_back({tr(STR_DICT_TRANSLATE),{},Book,5});
    rows.push_back({tr(STR_CAT_READER),{},Settings});
    const int minRow=std::max(focus?66:cards?84:54,lh+small+10);
    const auto page=modern_home::ListPage::make(static_cast<int>(rows.size()),selectorIndex,bottom-y,minRow);
    for(int n=0;n<page.count;++n){
      const int idx=page.first+n,yy=y+n*page.rowHeight;
      const auto& row=rows[idx];const bool active=idx==selectorIndex;
      if(cards){renderer.drawRoundedRect(x,yy+3,width,page.rowHeight-6,active?2:1,6,true);}
      else renderer.drawLine(x,yy,x+width,yy,true);
      if(active)renderer.fillRect(x+4,yy+10,3,page.rowHeight-20,true);
      const int ix=x+14,iy=yy+(page.rowHeight-32)/2;
      if(row.special==1){ // gamepad
        renderer.drawRoundedRect(ix,iy+7,32,19,1,5,true);
        renderer.drawLine(ix+5,iy+16,ix+13,iy+16,true);renderer.drawLine(ix+9,iy+12,ix+9,iy+20,true);
        renderer.fillRect(ix+21,iy+12,3,3,true);renderer.fillRect(ix+25,iy+18,3,3,true);
      }else if(row.special==2){
        renderer.drawRect(ix+2,iy+5,28,25);renderer.drawLine(ix+2,iy+12,ix+29,iy+12,true);
        for(int k=0;k<2;++k)renderer.drawLine(ix+9+k*14,iy+1,ix+9+k*14,iy+8,2,true);
        for(int a=0;a<2;++a)for(int z=0;z<3;++z)renderer.fillRect(ix+8+z*7,iy+16+a*6,3,3,true);
      }else if(row.special==3){
        renderer.drawRoundedRect(ix+1,iy+13,30,13,1,6,true);
        renderer.drawRoundedRect(ix+8,iy+5,17,17,1,7,true);
        renderer.fillRect(ix+9,iy+14,15,8,false);
      }else if(row.special==4){
        renderer.drawLine(ix+2,iy+29,ix+31,iy+29,true);
        for(int k=0;k<3;++k)renderer.fillRect(ix+5+9*k,iy+22-7*k,5,7+7*k,true);
      }else if(row.special==5){
        renderer.drawRoundedRect(ix+1,iy+1,22,22,2,10,true);
        renderer.drawLine(ix+19,iy+19,ix+31,iy+31,2,true);
      }else renderer.drawIcon(minimalIcon(row.icon),ix,iy,32);
      const int tx=x+54,tw=width-76;
      const int ty=yy+(page.rowHeight-lh-(row.subtitle.empty()?0:small+3))/2;
      const auto label=renderer.truncatedText(UI_12_FONT_ID,row.label.c_str(),tw);
      renderer.drawText(UI_12_FONT_ID,tx,ty,label.c_str(),true,active?EpdFontFamily::BOLD:EpdFontFamily::REGULAR);
      if(!row.subtitle.empty()){
        const auto sub=renderer.truncatedText(UI_10_FONT_ID,row.subtitle.c_str(),tw);
        renderer.drawText(UI_10_FONT_ID,tx,ty+lh+3,sub.c_str());
      }
      const int ax=x+width-12,ay=yy+page.rowHeight/2;
      renderer.drawLine(ax-4,ay-5,ax+1,ay,true);renderer.drawLine(ax+1,ay,ax-4,ay+5,true);
    }
    if(page.pages>1){char p[24];snprintf(p,sizeof(p),"%d / %d",page.page,page.pages);renderer.drawCenteredText(UI_10_FONT_ID,bottom+2,p);}
    const auto hints=mappedInput.mapLabels(recentBooks.empty()?"":tr(STR_RESUME),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
    GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
    renderer.displayBuffer(cleanInitialRefresh&&!firstRenderDone?HalDisplay::HALF_REFRESH:HalDisplay::FAST_REFRESH);
    firstRenderDone=true;return;
  }
  // A cover snapshot from the other output polarity holds the other byte form (night mode keeps images pre-inverted so
  // they stay positive): pasting it back after a theme switch showed the cover as a negative. Redraw it instead.
  if (coverBufferStored && coverBufferInverted != display.isInverted()) {
    freeCoverBuffer();
    coverRendered = false;
  }
  bool bufferRestored = coverRendered && coverBufferStored && restoreCoverBuffer();

  // Band spans topPadding..homeTopPadding: the cover tile starts at the fixed
  // homeTopPadding, so the height must shrink by topPadding or the band (and a
  // centered title, e.g. RoundedRaff's book title) sinks into the tile.
  // Home is the stack root: no back button in its header.
  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, pageWidth, metrics.homeTopPadding - metrics.topPadding},
                 metrics.homeContinueReadingInMenu && !recentBooks.empty() ? recentBooks[0].title.c_str() : nullptr,
                 nullptr, false);

  // Record the tile rect so storeCoverBuffer (called from the theme) knows
  // which sub-region of the framebuffer to snapshot. ~16 KB in Portrait
  // instead of the 48 KB full framebuffer the previous bind captured.
  coverRectX = content.x;
  coverRectY = metrics.homeTopPadding;
  coverRectW = content.width;
  coverRectH = metrics.homeCoverTileHeight;

  GUI.drawRecentBookCover(renderer, Rect{content.x, metrics.homeTopPadding, content.width, metrics.homeCoverTileHeight},
                          recentBooks, selectorIndex, coverRendered, coverBufferStored, bufferRestored,
                          std::bind(&HomeActivity::storeCoverBuffer, this), continueReadingProgress);

  // Build menu items dynamically
  std::vector<const char*> menuItems = {tr(STR_BIBLE_HOME), tr(STR_BROWSE_FILES), tr(STR_LIBRARY),
                                        tr(STR_FILE_TRANSFER), tr(STR_SETTINGS_TITLE)};
  std::vector<UIIcon> menuIcons = {Book, Folder, Library, Transfer, Settings};

  if (slotItem() != HomeMenuItem::NONE) {
    menuItems.insert(menuItems.begin() + 3, hasPlugins ? tr(STR_PLUGINS) : tr(STR_OPDS_BROWSER));
    menuIcons.insert(menuIcons.begin() + 3, hasPlugins ? Plugins : Book);
  }

  if (metrics.homeContinueReadingInMenu && !recentBooks.empty()) {
    // Insert Continue Reading at the top if enabled in theme
    menuItems.insert(menuItems.begin(), tr(STR_CONTINUE_READING));
    menuIcons.insert(menuIcons.begin(), Book);
  }

  if(!BoardConfig::hasTouch()){
    for(const char* label:{tr(STR_POCKET_GAMES),tr(STR_POCKET_CALENDAR),tr(STR_POCKET_WEATHER),tr(STR_POCKET_STATS),tr(STR_DICT_TRANSLATE)}){
      menuItems.push_back(label);menuIcons.push_back(UIIcon::Blocks);
    }
  }
  const int selected=metrics.homeContinueReadingInMenu?selectorIndex:selectorIndex-static_cast<int>(recentBooks.size());
  const int top=metrics.homeTopPadding+metrics.homeCoverTileHeight+metrics.homeMenuTopOffset;
  const int available=pageHeight-top-metrics.buttonHintsHeight-metrics.verticalSpacing;
  const int total=static_cast<int>(menuItems.size());
  const int capacity=BoardConfig::hasTouch()?total:std::max(1,available/std::max(1,GUI.getMenuRowHeight(renderer)+metrics.menuSpacing));
  const int first=std::max(0,selected)/capacity*capacity;
  GUI.drawButtonMenu(renderer,Rect{content.x,top,content.width,available},
    std::min(capacity,total-first),selected-first,
    [&menuItems,first](int index){return std::string(menuItems[first+index]);},
    [&menuIcons,first](int index){return menuIcons[first+index];});

  const auto labels = mappedInput.mapLabels(recentBooks.empty() ? "" : tr(STR_RESUME), tr(STR_SELECT), tr(STR_DIR_UP),
                                            tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);

  renderer.displayBuffer(cleanInitialRefresh && !firstRenderDone ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH);

  firstRenderDone = true;
  if (!recentsLoaded && !recentsLoading) {
    recentsLoading = true;
    const int themeThumbHeight = GUI.homeCoverThumbHeight(renderer);
    loadRecentCovers(themeThumbHeight > 0 ? themeThumbHeight : metrics.homeCoverHeight);
  }
}

void HomeActivity::onRecentBookSelected(const std::string& path) { activityManager.goToReader(path); }

void HomeActivity::onFileBrowserOpen() { activityManager.goToFileBrowser(); }

void HomeActivity::onLibraryOpen() { activityManager.goToLibrary(); }

void HomeActivity::onSettingsOpen() { activityManager.goToSettings(); }

void HomeActivity::onFileTransferOpen() { activityManager.goToFileTransfer(); }

void HomeActivity::onOpdsBrowserOpen() { activityManager.goToBrowser(); }

void HomeActivity::onPluginsOpen() { activityManager.goToPlugins(); }

void HomeActivity::onDailyVerseOpen() { activityManager.goToBible(); }
