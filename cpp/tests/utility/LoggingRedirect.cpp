// ----------------------------------------------------------------------------
// -                        Open3D: www.open3d.org                            -
// ----------------------------------------------------------------------------
// Copyright (c) 2018-2024 www.open3d.org
// SPDX-License-Identifier: MIT
// ----------------------------------------------------------------------------

#include "gtest/gtest.h"
#include "open3d/utility/Logging.h"
#include <string>
#include <vector>

using namespace open3d::utility;

TEST(LoggingRedirect, SetPrintFunctionReceivesLogInfo) {
    std::vector<std::string> messages;

    Logger::GetInstance().SetPrintFunction(
        [&messages](const std::string &s) { messages.push_back(s); });

    LogInfo("UnitTest: hello from LogInfo\n");

    // At least one message should have been received.
    EXPECT_GT(messages.size(), 0);

    // Optionally checking that the content contains our marker
    bool found = false;
    for (auto &m : messages) {
        if (m.find("UnitTest: hello from LogInfo") != std::string::npos) {
            found = true;
            break;
        }
    }
    EXPECT_TRUE(found);

    Logger::GetInstance().ResetPrintFunction();
}