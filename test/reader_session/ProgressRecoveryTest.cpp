#include <gtest/gtest.h>
#include "ProgressRecovery.h"
#include <map>
#include <string>

namespace {
struct FakeFs {
  std::map<std::string, std::string> files;
  std::string failFrom;
  bool exists(const std::string& p) { return files.count(p); }
  bool remove(const std::string& p) { return files.erase(p) != 0; }
  bool valid(const std::string& p) { return exists(p) && ProgressRecovery::validSize(files.at(p).size(), true); }
  bool rename(const std::string& from, const std::string& to) {
    if (from == failFrom || !exists(from) || exists(to)) return false;
    auto node = files.extract(from);
    node.key() = to;
    files.insert(std::move(node));
    return true;
  }
};
}
TEST(ProgressRecovery, SuccessfulSaveRemovesTransientBackup) {
  FakeFs fs{{{"final","old!"},{"tmp","new!"}}, ""};
  ASSERT_TRUE(ProgressRecovery::promote(fs,"final","tmp","bak"));
  EXPECT_EQ(fs.files.at("final"),"new!");
  EXPECT_FALSE(fs.exists("bak"));
}
TEST(ProgressRecovery, FailedPromotionLeavesLastCompletePosition) {
  FakeFs fs{{{"final","old!"},{"tmp","new!"}}, "tmp"};
  EXPECT_FALSE(ProgressRecovery::promote(fs,"final","tmp","bak"));
  EXPECT_EQ(fs.files.at("bak"),"old!");
  EXPECT_FALSE(fs.exists("final"));
  fs.failFrom.clear();
  EXPECT_TRUE(ProgressRecovery::promote(fs,"final","tmp","bak"));
  EXPECT_EQ(fs.files.at("final"),"new!");
}
TEST(ProgressRecovery, FailureMovingOriginalDoesNotLoseIt) {
  FakeFs fs{{{"final","old!"},{"tmp","new!"}}, "final"};
  EXPECT_FALSE(ProgressRecovery::promote(fs,"final","tmp","bak"));
  EXPECT_EQ(fs.files.at("final"),"old!");
}
TEST(ProgressRecovery, InvalidCanonicalDoesNotReplaceValidBackup) {
  FakeFs fs{{{"final","x"},{"tmp","new!"},{"bak","old!"}}, "tmp"};
  EXPECT_FALSE(ProgressRecovery::promote(fs,"final","tmp","bak"));
  EXPECT_EQ(fs.files.at("bak"),"old!");
}
TEST(ProgressRecovery, AcceptsExistingFormatsOnly) {
  EXPECT_TRUE(ProgressRecovery::validSize(4,false));
  EXPECT_FALSE(ProgressRecovery::validSize(6,false));
  EXPECT_TRUE(ProgressRecovery::validSize(6,true));
  EXPECT_TRUE(ProgressRecovery::validSize(10,true));
  EXPECT_FALSE(ProgressRecovery::validSize(11,true));
}
