// RUN: %clang_cc1 %s -fsyntax-only -fms-extensions -fms-compatibility \
// RUN:   -std=c++17 -Wno-microsoft-string-literal-from-predefined -verify

// A predefined identifier concatenated with a string literal inside a template
// is deferred until instantiation. See GH27402.

template <class T> struct Ok {
  static const char *f() { return "a" __FUNCTION__ "b"; }
  static const wchar_t *w() { return L"a" __LPREFIX(__FUNCTION__); }
};

void use_ok() {
  (void)Ok<int>::f();
  (void)Ok<int>::w();
}

// Mixing two distinct non-ordinary encodings is still ill-formed, and must be
// diagnosed even when a predefined identifier separates the two literals.
template <class T> struct BadConcat {
  static const void *f() {
    return u"a" __FUNCTION__ U"b"; // expected-error {{unsupported non-standard concatenation of string literals}}
  }
};

// A ud-suffix on a deferred concatenation is not supported: selecting the
// literal operator needs the final contents and length, which are not known
// until instantiation.
using size_t = __SIZE_TYPE__;
constexpr size_t operator""_len(const char *, size_t len) { return len; }

template <class T> struct BadUDL {
  static size_t f() {
    return "a" __FUNCTION__ "b"_len; // expected-error {{user-defined literal suffix cannot be applied to a string literal concatenated with a predefined identifier in a template}}
  }
};

// Outside a template the ud-suffix path is unaffected.
size_t ok_udl() { return "a" __FUNCTION__ "b"_len; }

// A ud-suffix is collected across the runs on either side of a predefined
// identifier, so [lex.ext]p8 is enforced across the whole concatenation just as
// it is for a plain concatenation.
constexpr size_t operator""_other(const char *, size_t len) { return len; }

size_t mixed_suffix_across_macro() {
  return "a"_len __FUNCTION__ "b"_other; // expected-error {{differing user-defined suffixes ('_len' and '_other') in string literal concatenation}}
}

size_t same_suffix_across_macro() {
  return "a"_len __FUNCTION__ "b"_len; // ok
}

// Unevaluated string contexts take the same path. MSVC accepts a predefined
// identifier here too.
void unevaluated() { static_assert(true, "msg" __FUNCTION__); }

template <class T> void unevaluated_dependent() {
  static_assert(true, "msg" __FUNCTION__);
}
void use_unevaluated_dependent() { unevaluated_dependent<int>(); }

// Deducing the bound of an array from a deferred concatenation works: the
// bound is established at instantiation, once the predefined identifier has
// been re-evaluated.
template <class T> struct Arr {
  static void f() {
    const char a[] = "" __FUNCTION__;
    (void)a;
  }
};
void use_arr() { Arr<int>::f(); }

// Applying sizeof to such an array within the template pattern is rejected.
// This is correct and unavoidable: the bound is the length of the instantiated
// function name, which differs between specializations (A<int>::f and
// A<char>::f have different lengths), so unlike an initializer list whose
// element count is fixed by the pattern, it cannot be deduced here.
//
// This is a source-compatibility break. Before __FUNCTION__ was deferred, the
// eager expansion gave the array the length of the *pattern's* name, so this
// compiled and silently produced a size that was wrong for every
// specialization.
//
// FIXME: The diagnostic is accurate but unhelpful; it would be better to note
// that the bound depends on a predefined identifier whose value is not known
// until instantiation.
template <class T> struct ArrSizeof {
  static void f() {
    const char a[] = "" __FUNCTION__;
    (void)sizeof(a); // expected-error {{invalid application of 'sizeof' to an incomplete type 'const char[]'}}
  }
};
