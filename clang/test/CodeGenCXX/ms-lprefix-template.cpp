// RUN: %clang_cc1 %s -fms-extensions -fms-compatibility -triple x86_64-pc-win32 \
// RUN:   -std=c++17 -Wno-microsoft-string-literal-from-predefined -emit-llvm -o - \
// RUN:   | FileCheck %s

// __LPREFIX applied to a predefined identifier inside a template: the macro is
// re-evaluated at instantiation and then transcoded to wide. This is the case
// from GH27402, and the reason the two features share an implementation.

template <class T> struct A {
  static const wchar_t *f() { return __LPREFIX(__FUNCTION__); }
  static const wchar_t *g() { return L"[" __LPREFIX(__FUNCTION__) L"]"; }
};

// CHECK-DAG: @{{.*}} = {{.*}}[10 x i16]
void use_int() {
  (void)A<int>::f();
  (void)A<int>::g();
}

// A different specialization must produce a different, longer string.
// CHECK-DAG: @{{.*}} = {{.*}}[11 x i16]
void use_char() { (void)A<char>::f(); }

// The issue's original reproducer.
// CHECK-LABEL: define {{.*}}repro
void repro() { const wchar_t *C = __LPREFIX(__FUNCTION__); (void)C; }
