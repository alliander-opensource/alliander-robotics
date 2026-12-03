// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include "lld/LLDQBSoftHandSerial.hpp"

TEST(LLDQBSoftHandSerialMapTest, IdentityRange)
{
    EXPECT_EQ(LLDQBSoftHandSerial::map(0, 0, 100, 0, 100), 0);
    EXPECT_EQ(LLDQBSoftHandSerial::map(50, 0, 100, 0, 100), 50);
    EXPECT_EQ(LLDQBSoftHandSerial::map(100, 0, 100, 0, 100), 100);
}

TEST(LLDQBSoftHandSerialMapTest, ScalesPercentToSoftHandRanges)
{
    EXPECT_EQ(LLDQBSoftHandSerial::map(0, 0, 100, 0, 3800), 0);
    EXPECT_EQ(LLDQBSoftHandSerial::map(50, 0, 100, 0, 3800), 1900);
    EXPECT_EQ(LLDQBSoftHandSerial::map(100, 0, 100, 0, 3800), 3800);

    EXPECT_EQ(LLDQBSoftHandSerial::map(400, 400, 3200, 400, 3200), 400);
    EXPECT_EQ(LLDQBSoftHandSerial::map(1800, 400, 3200, 400, 3200), 1800);
    EXPECT_EQ(LLDQBSoftHandSerial::map(3200, 400, 3200, 400, 3200), 3200);

    EXPECT_EQ(LLDQBSoftHandSerial::map(250, 250, 450, 250, 450), 250);
    EXPECT_EQ(LLDQBSoftHandSerial::map(350, 250, 450, 250, 450), 350);
    EXPECT_EQ(LLDQBSoftHandSerial::map(450, 250, 450, 250, 450), 450);
}

TEST(LLDQBSoftHandSerialMapTest, MapsToDifferentRanges)
{
    EXPECT_EQ(LLDQBSoftHandSerial::map(25, 0, 100, 1000, 2000), 1250);
    EXPECT_EQ(LLDQBSoftHandSerial::map(75, 0, 100, 1000, 2000), 1750);
    EXPECT_EQ(LLDQBSoftHandSerial::map(-5, -10, 10, 0, 100), 25);
}

TEST(LLDQBSoftHandSerialMapTest, ReversesOutputRange)
{
    EXPECT_EQ(LLDQBSoftHandSerial::map(0, 0, 100, 100, 0), 100);
    EXPECT_EQ(LLDQBSoftHandSerial::map(50, 0, 100, 100, 0), 50);
    EXPECT_EQ(LLDQBSoftHandSerial::map(100, 0, 100, 100, 0), 0);
}

TEST(LLDQBSoftHandSerialMapTest, ExtrapolatesOutsideInputRange)
{
    EXPECT_EQ(LLDQBSoftHandSerial::map(-25, 0, 100, 0, 100), -25);
    EXPECT_EQ(LLDQBSoftHandSerial::map(125, 0, 100, 0, 100), 125);
}
