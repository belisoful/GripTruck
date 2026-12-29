// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
#include <griptruck/core/Version.hpp>

#include <gtest/gtest.h>

#include <type_traits>

TEST(Version, IsTheOneOfTheVersionFile)
{
	EXPECT_EQ(griptruck::libraryVersion(), GRIPTRUCK_EXPECTED_VERSION);
}

TEST(Version, LivesInTheVersionedNamespace)
{
	EXPECT_TRUE((std::is_same_v<decltype(&griptruck::libraryVersion), decltype(&griptruck::v0::libraryVersion)>));
	EXPECT_EQ(&griptruck::libraryVersion, &griptruck::v0::libraryVersion);
}
