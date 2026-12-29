// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
/*!
	@file  Namespace.hpp
	@brief The namespace of every public symbol.

	Introduced in GripTruck 0.1.0.
*/
#pragma once

/*! Opens the `griptruck` namespace and its versioned inline namespace. Two plug-ins built on different
    versions can then share one host process without a symbol collision. */
#define GRIPTRUCK_NAMESPACE_BEGIN namespace griptruck { inline namespace v0 {
/*! Closes what `GRIPTRUCK_NAMESPACE_BEGIN` opened. */
#define GRIPTRUCK_NAMESPACE_END } }
