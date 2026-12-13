/*
 ==============================================================================
 The LLVM Project is under the Apache License v2.0 with LLVM Exceptions:
 ==============================================================================

                                  Apache License
                            Version 2.0, January 2004
                         http://www.apache.org/licenses/
 * Copyright LLVM
 * https://llvm.org/doxygen/classllvm_1_1function__ref_3_01Ret_07Params_8_8_8_08_4.html
 */

#pragma once
#pragma once

#include <cstdint>
#include <type_traits>
#include <utility>

namespace spb::detail
{

template <typename Fn> class function_ref;

template <typename Ret, typename... Params> class function_ref<Ret(Params...)>
{
    Ret (*callback)(intptr_t callable, Params... params) noexcept = nullptr;
    intptr_t callable;

    template <typename Callable> static Ret callback_fn(intptr_t callable, Params... params) noexcept
    {
        return (*reinterpret_cast<Callable *>(callable))(std::forward<Params>(params)...);
    }

  public:
    function_ref() noexcept = default;
    function_ref(std::nullptr_t) noexcept
    {
    }

    template <typename Callable>
    function_ref(
        Callable &&callable,
        // This is not the copy-constructor.
        std::enable_if_t<!std::is_same<std::remove_cvref_t<Callable>, function_ref>::value> * = nullptr,
        // Functor must be callable and return a suitable type.
        std::enable_if_t<std::is_void<Ret>::value ||
                         std::is_convertible<decltype(std::declval<Callable>()(std::declval<Params>()...)),
                                             Ret>::value> * = nullptr) noexcept
        : callback(callback_fn<std::remove_reference_t<Callable>>),
          callable(reinterpret_cast<intptr_t>(&callable))
    {
    }

    Ret operator()(Params... params) const noexcept
    {
        return callback(callable, std::forward<Params>(params)...);
    }

    explicit operator bool() const noexcept
    {
        return callback;
    }
};
} // namespace spb::detail
