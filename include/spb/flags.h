/*
 * Protobuf serialization library - compiler settings.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once
#include <version>

#ifndef SPB_HAS_EXCEPTIONS
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
#define SPB_HAS_EXCEPTIONS 1
#else
#define SPB_HAS_EXCEPTIONS 0
#endif
#endif

#ifndef SPB_HAS_STD_EXPECTED
#if defined(__cpp_lib_expected) && __cpp_lib_expected >= 202202L
#define SPB_HAS_STD_EXPECTED 1
#else
#define SPB_HAS_STD_EXPECTED 0
#endif
#endif
