add_executable(ReaderSessionTest
  ReaderSessionTest.cpp
  ProgressRecoveryTest.cpp
  PocketModelsTest.cpp
  ModernHomeLayoutTest.cpp
  BibleSearchTest.cpp
  BibleJournalTest.cpp
  BiblePlanTest.cpp
  CalmDashboardTest.cpp
  ReadingStatsTest.cpp
  BookSearchMatcherTest.cpp
  ${REPO_ROOT}/src/activities/reader/ReaderSession.cpp
)

target_include_directories(ReaderSessionTest PRIVATE
  ${REPO_ROOT}/src/activities/reader
  ${REPO_ROOT}/src/activities/home
  ${REPO_ROOT}/src/activities/boot_sleep
  ${REPO_ROOT}/src/sync
)

target_link_libraries(ReaderSessionTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(ReaderSessionTest)
