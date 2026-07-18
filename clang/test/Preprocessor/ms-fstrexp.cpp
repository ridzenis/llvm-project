// RUN: %clang_cc1 %s -fms-extensions -std=c++17 -E | FileCheck %s

// MSVC's preprocessor turns a paste of a string literal encoding prefix onto a
// function-local macro into the corresponding __xPREFIX form. This is what
// makes Windows TraceLogging's L##__FUNCTION__ work, and it is why Clang could
// not previously parse MSVC-preprocessed sources. See GH27402.
//
// All expected output below was verified against MSVC 19.51.

#define _CONCAT(A, B) A##B
#define CONCAT(A, B) _CONCAT(A, B)

// CHECK: wide = __LPREFIX(__FUNCTION__)
const wchar_t *wide = CONCAT(L, __FUNCTION__);

// CHECK: utf8 = __lPREFIX(__FUNCTION__)
const char *utf8 = CONCAT(u8, __FUNCTION__);

// CHECK: utf16 = __uPREFIX(__FUNCSIG__)
const char16_t *utf16 = CONCAT(u, __FUNCSIG__);

// CHECK: utf32 = __UPREFIX(__FUNCDNAME__)
const char32_t *utf32 = CONCAT(U, __FUNCDNAME__);

// Pasting something that is not an encoding prefix leaves the internal
// __FSTREXP marker visible. MSVC does exactly the same here, so this is
// deliberate compatibility rather than a leak:
//   MSVC: int other = x__FSTREXP __FUNCTION__ ;
// CHECK: other = x__FSTREXP __FUNCTION__
int other = CONCAT(x, __FUNCTION__);

// The marker is also observable through double stringization, as it is in
// MSVC. MSVC emits a trailing space inside the second string
// ("__FSTREXP __FUNCTION__ "); we do not. That difference is cosmetic.
#define STR1(A) #A
#define STR2(A) #A STR1(A)
// CHECK: str = "__FUNCTION__" "__FSTREXP __FUNCTION__"
const char *str = STR2(__FUNCTION__);
