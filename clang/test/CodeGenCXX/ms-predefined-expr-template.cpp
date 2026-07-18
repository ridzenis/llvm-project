// RUN: %clang_cc1 %s -fms-extensions -fms-compatibility -triple x86_64-pc-win32 \
// RUN:   -std=c++17 -Wno-microsoft-string-literal-from-predefined -emit-llvm -o - \
// RUN:   | FileCheck %s

// A function-local predefined identifier that participates in string literal
// concatenation must be re-evaluated at template instantiation, so that it
// names the specialization rather than the template pattern. See GH27402.
//
// The expected values below were verified against MSVC 19.latest, which emits
// 'A<int>::concatenated', 'A<int>::alone' and 'A<char>::concatenated' for the
// three cases here.

template <class T> struct A {
  static const char *concatenated() { return "" __FUNCTION__; }
  static const char *alone() { return __FUNCTION__; }
};

// The concatenated form must agree with the non-concatenated form.
// CHECK-DAG: @{{.*}} = {{.*}}c"A<int>::concatenated\00"
// CHECK-DAG: @{{.*}} = {{.*}}c"A<int>::alone\00"
void use_int() {
  (void)A<int>::concatenated();
  (void)A<int>::alone();
}

// Distinct specializations must get distinct names.
// CHECK-DAG: @{{.*}} = {{.*}}c"A<char>::concatenated\00"
void use_char() { (void)A<char>::concatenated(); }

// Several literals and several macros in one concatenation.
// CHECK-DAG: @{{.*}} = {{.*}}c"[M<int>::f]\00"
template <class T> struct M {
  static const char *f() { return "[" __FUNCTION__ "]"; }
};
void use_multi() { (void)M<int>::f(); }

// Nested template.
// CHECK-DAG: @{{.*}} = {{.*}}c"N<int>::g\00"
template <class T> struct N {
  template <class U> static const char *g() { return "" __FUNCTION__; }
};
void use_nested() { (void)N<int>::g<char>(); }

// Outside a template the value is already known at parse time; this path is
// unchanged.
// CHECK-DAG: @{{.*}} = {{.*}}c"xplain\00"
const char *plain() { return "x" __FUNCTION__; }
