/**
 * @file tests/tests_environment.h
 * @brief Declarations for SunshineEnvironment.
 */
#pragma once

// test includes
#include "tests_common.h"

struct SunshineEnvironment: testing::Environment {
  void SetUp() override {
    mail::man = std::make_shared<safe::mail_raw_t>();
    // A death test starts this program again. It needs its own log: opening one rotates the old
    // file away, and the tests that read the log would find it gone.
    const bool death_test_child = !GTEST_FLAG_GET(internal_run_death_test).empty();
    deinit_log = logging::init(0, death_test_child ? "test_sunshine_child.log" : "test_sunshine.log");
  }

  ~SunshineEnvironment() override {
    // Still set only when a death test calls exit(). The log's globals are destroyed by then, so
    // closing it again would abort.
    static_cast<void>(deinit_log.release());
  }

  void TearDown() override {
    deinit_log = {};
    mail::man = {};
  }

  std::unique_ptr<logging::deinit_t> deinit_log;
};
