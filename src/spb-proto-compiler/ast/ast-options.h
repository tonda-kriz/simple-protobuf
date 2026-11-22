/*
 * Protobuf compiler - resolve options for fields/messages/files.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include "proto-file.h"

void resolve_options(proto_file &);
void propagate_nested_option(proto_file &);
