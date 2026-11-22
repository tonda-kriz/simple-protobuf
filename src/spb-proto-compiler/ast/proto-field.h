/*
 * Protobuf compiler - proto field storage.
 *
 * Copyright (c) 2024 Antonin Kriz <antonin.kriz@gmail.com>
 * https://protobuf.dev/reference/protobuf/proto3-spec/#normal_field
 * Released under the MIT License. See LICENSE in the project root.
 */

#pragma once

#include "proto-common.h"
#include <spb/pb/wire-types.h>
#include <string_view>
#include <vector>

struct proto_field : public proto_base
{
    enum Type
    {
        NONE,
        BOOL,
        BYTES,
        DOUBLE,
        ENUM,
        FLOAT,
        FIXED32,
        FIXED64,
        INT32,
        INT64,
        MESSAGE,
        SFIXED32,
        SFIXED64,
        SINT32,
        SINT64,
        STRING,
        UINT32,
        UINT64,
    };

    enum class BitType
    {
        NONE,
        INT8,
        INT16,
        INT32,
        INT64,
        UINT8,
        UINT16,
        UINT32,
        UINT64,
    };

    enum class Label
    {
        //- no type modifier, only `type`
        NONE = 0,
        //- std::optional< type >
        OPTIONAL = 1,
        //- std::vector< type >
        REPEATED = 2,
        //- std::unique_ptr< type >, used to break up circular references
        PTR = 3,
    };

    Type type   = Type::NONE;
    Label label = Label::OPTIONAL;

    //- for Type::MESSAGE, Type::ENUM
    size_t message_or_enum_ref_id = 0;

    cpp_ident type_name;

    BitType bit_type = BitType::NONE;
    std::string_view bit_field;
};

using proto_fields = std::vector<proto_field>;
