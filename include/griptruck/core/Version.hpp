// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
/*!
	@file  Version.hpp
	@brief The version of GripTruck.

	Introduced in GripTruck 0.1.0.
*/
#pragma once

#include <griptruck/core/Namespace.hpp>

#include <string_view>

GRIPTRUCK_NAMESPACE_BEGIN

/*! The version this library was built as, for example "0.1.0". */
[[nodiscard]] std::string_view libraryVersion() noexcept;

GRIPTRUCK_NAMESPACE_END
