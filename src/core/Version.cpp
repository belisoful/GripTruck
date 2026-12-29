// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
#include <griptruck/core/Version.hpp>

GRIPTRUCK_NAMESPACE_BEGIN

std::string_view libraryVersion() noexcept
{
	return GRIPTRUCK_VERSION_TEXT;
}

GRIPTRUCK_NAMESPACE_END
