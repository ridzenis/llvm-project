// RUN: %clang_cc1 %s -fsyntax-only -fms-extensions -std=c++20 \
// RUN:   -Wno-microsoft-string-literal-from-predefined -verify

// The Microsoft __xPREFIX string-literal encoding casts. See GH27402.
//
// All expectations below were verified against MSVC 19.51 via the Compiler
// Explorer API. MSVC decodes each __xPREFIX group at its own written encoding
// and then transcodes the resulting code units to the cast's encoding; it does
// not decode escapes at the final width.

// Basic re-encoding.
static_assert(sizeof(__LPREFIX("xy")) == 3 * sizeof(wchar_t), "");
static_assert(sizeof(__UPREFIX("abc")) == 4 * sizeof(char32_t), "");
static_assert(sizeof(__uPREFIX("abc")) == 4 * sizeof(char16_t), "");
static_assert(sizeof(__lPREFIX("abc")) == 4 * sizeof(char8_t), "");

// The outermost cast determines the result.
static_assert(sizeof(__lPREFIX(__UPREFIX("ab"))) == 3 * sizeof(char8_t), "");
static_assert(sizeof(__LPREFIX(__LPREFIX("ab"))) == 3 * sizeof(wchar_t), "");

// Each group concatenates independently, so a group that would be ill-formed
// on its own is fine once the cast is applied.
const char32_t ok[] = U"Hi" __UPREFIX(L" " "There");
static_assert(sizeof(ok) / sizeof(char32_t) == 9, "");

// ... but two encodings that still conflict after casting are rejected.
const void *bad1 = U"Hi" L" ";                  // expected-error {{unsupported non-standard concatenation of string literals}}
const void *bad2 = __UPREFIX("a") __LPREFIX("b"); // expected-error {{unsupported non-standard concatenation of string literals}}

// Transcoding is a real Unicode conversion, not per-code-unit widening:
// surrogate pairs combine when widening and expand when narrowing.
static_assert(sizeof(__UPREFIX(u"\xD83D\xDE00")) / sizeof(char32_t) == 2, "");
static_assert(sizeof(__uPREFIX(U"\x1F600")) / sizeof(char16_t) == 3, "");
static_assert(sizeof(__lPREFIX(u"\xD83D\xDE00")) == 5, "");

// Escapes are decoded at the operand's own width, so an escape that is out of
// range for the operand is diagnosed even though it would fit the cast's type.
// (u"..." is 16-bit on every target, unlike wchar_t.)
const char32_t *oor = __UPREFIX(u"\x1F600"); // expected-error {{hex escape sequence out of range}}

// Raw strings work inside a group.
static_assert(sizeof(__LPREFIX(R"(a\b)")) == 4 * sizeof(wchar_t), "");

// The operand is a string-literal-like sequence, not an expression.
const wchar_t *e1 = __LPREFIX();   // expected-error {{expected string literal}}
const wchar_t *e2 = __LPREFIX(42); // expected-error {{expected string literal}}
