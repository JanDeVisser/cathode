/*
 * Copyright (c) 2025, Jan de Visser <jan@finiandarcy.com>
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cxxabi.h>
#include <expected>
#include <print>
#include <string>
#include <string_view>

#include <Util/Error.h>

namespace Util {

size_t               utf32_length(std::string_view const &s);
size_t               utf8_length(std::wstring_view const &s);
Result<std::string>  to_utf8(std::wstring_view const &s);
Result<std::wstring> to_wstring(std::string_view const &s);
Result<ssize_t>      write_utf8(std::ofstream &os, std::wstring_view const &contents);
Result<std::wstring> read_utf8(std::ifstream &is);

template<class T>
std::string as_utf8(std::basic_string_view<T> const &)
{
    return "";
}

template<>
std::string as_utf8(std::string_view const &s);
template<>
std::string as_utf8(std::wstring_view const &s);

template<class T>
std::string as_utf8(std::basic_string<T> const &)
{
    return "";
}

template<>
std::string as_utf8(std::string const &s);
template<>
std::string as_utf8(std::wstring const &s);

inline std::string as_utf8(char const *s)
{
    return as_utf8(std::string_view { s });
}

inline std::string as_utf8(wchar_t const *s)
{
    return as_utf8(std::wstring_view { s });
}

template<class T>
std::wstring as_wstring(std::basic_string_view<T> const &)
{
    return L"";
}

template<>
std::wstring as_wstring(std::string_view const &s);
template<>
std::wstring as_wstring(std::wstring_view const &s);

template<class T>
std::wstring as_wstring(std::basic_string<T> const &)
{
    return L"";
}

template<>
std::wstring as_wstring(std::string const &s);
template<>
std::wstring as_wstring(std::wstring const &s);

inline std::wstring as_wstring(char const *s)
{
    return as_wstring(std::string_view { s });
}

inline std::wstring as_wstring(wchar_t const *s)
{
    return as_wstring(std::wstring_view { s });
}

std::wstring demangle(char const *type_name);

template<typename T>
std::wstring demangle()
{
    return demangle(typeid(T).name());
}

}
