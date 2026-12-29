"""Use VC6's C++ definition of NULL and allow asserts to pass the same argument twice."""
from __future__ import annotations

import unittest

from clang import cindex

from homm4.cleanliness import null_constants as null


class NullPointers(unittest.TestCase):
    def cases(self, code):
        source = b"#define NULL 0\n#define FALSE 0\n" + code.encode("latin-1")
        files = {"null.cpp": source}
        flags = ["-std=c++98", "--target=i686-pc-windows-msvc", "-fno-delayed-template-parsing"]
        unit = cindex.Index.create().parse("null.cpp", flags, list(files.items()))
        self.assertEqual([d.spelling for d in unit.diagnostics if d.severity >= cindex.Diagnostic.Error], [])
        uses = {offset: types for (_, offset), types in null.sites(unit, files).items()}
        return [(source[:offset].splitlines()[-1].strip().decode(), reason) for offset, reason in null.findings(source, uses)]

    def test_conversions(self):
        code = """
typedef int *pointer;
struct S { pointer p; int count; };
S s = {0, 0};
pointer row[] = {NULL, 0};
void assign(int *p = 0, int n = 0);
pointer find(pointer p) {
    assign(0, 0);
    if (p == 0) p = NULL;
    if (0 != p) return (pointer)0;
    int count = 0;
    bool ok = FALSE;
    return 0;
}
"""
        self.assertEqual(self.cases(code), [(use, "zero-pointer") for use in (
            "S s = {", "pointer row[] = {NULL,", "void assign(int *p =", "assign(", "if (p ==",
            "if (", "if (0 != p) return (pointer)", "return",
        )])

    def test_macro_arguments_and_overloads(self):
        code = """
#define CHECK(x) ((void)(x))
#define PASS_TWICE(x) pair(x,x)
#define DEFAULT 0
void pair(void *, int);
void post(int);
void post(void *);
void f(int *p) {
    CHECK(p != 0);
    PASS_TWICE(0);
    pair(DEFAULT, 0);
    pair(NULL, NULL);
    post(0);
    post(NULL);
}
"""
        self.assertEqual(self.cases(code), [
            ("CHECK(p !=", "zero-pointer"), ("PASS_TWICE(", "mixed"),
            ("pair(NULL,", "check-NULL"), ("post(", "check-NULL"),
        ])

    def test_template_arguments_are_numbers_and_table_elements_are_pointers(self):
        code = """
template<int N> struct B {};
B<0> *first;
B<0> *second = 0;
B<0> *third = static_cast<B<0>*>(0);
bool operator==(B<1>, int);
template<class T> struct A {
    typedef T const *ptr;
    static ptr entries[T::count];
    bool empty(ptr *table, typename T::id i) {
        return entries[i] == 0 || 0 == table[i];
    }
};
"""
        self.assertEqual(self.cases(code), [(use, "zero-pointer") for use in (
            "B<0> *second =", "B<0> *third = static_cast<B<0>*>(", "return entries[i] ==", "return entries[i] == 0 ||",
        )])

    def test_members_and_templates(self):
        code = """
template<class T> struct A {
    T *ptr;
    unsigned count;
    A() : ptr(0), count(0) {}
    void clear() { ptr = 0; count = 0; }
    T *get() { return 0; }
};
int A<int>::*member = 0;
"""
        self.assertEqual(self.cases(code), [(use, "zero-pointer") for use in (
            "A() : ptr(", "void clear() { ptr =", "T *get() { return", "int A<int>::*member =",
        )])
