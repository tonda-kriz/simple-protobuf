/*
 * Protobuf serialization library - compiler settings.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#ifndef SPB_HAS_EXCEPTIONS
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
#define SPB_HAS_EXCEPTIONS 1
#else
#define SPB_HAS_EXCEPTIONS 0
#endif
#endif
