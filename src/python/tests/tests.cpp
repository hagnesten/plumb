#include "python/tests/tests.h"
#include "python/format/format.h"
#include "base/strings/strings.h"

const python::test_case python::test_cases [ ] = {

	{ L"hello", LR"py(
print("hello, world")
)py", LR"py(hello, world
)py" },

	{ L"arithmetic", LR"py(
print(1 + 2 * 3, 7 // 2, -7 // 2, 7 % 3, -7 % 3, 2 ** 10, 7 % -3, -2 ** 2)
)py", LR"py(7 3 -4 1 2 1024 -2 -4
)py" },

	{ L"true_division", LR"py(
print(7 / 2, 1 / 3, 10 / 5, -1 / 4, 2 ** -1)
)py", LR"py(3.5 0.3333333333333333 2.0 -0.25 0.5
)py" },

	{ L"big_ints", LR"py(
print(2 ** 100)
print(2 ** 64 - 1, -(2 ** 63), 2 ** 63)
x = 12345678901234567890
print(x * x, x // 7, x % 7, -x // 7, x - x)
print(9223372036854775807 + 1, -9223372036854775808 - 1)
)py", LR"py(1267650600228229401496703205376
18446744073709551615 -9223372036854775808 9223372036854775808
152415787532388367501905199875019052100 1763668414462081127 1 -1763668414462081128 0
9223372036854775808 -9223372036854775809
)py" },

	{ L"factorial", LR"py(
def fact(n):
    return 1 if n <= 1 else n * fact(n - 1)
print(fact(30))
print(len(str(fact(100))))
)py", LR"py(265252859812191058636308480000000
158
)py" },

	{ L"fib", LR"py(
def fib(n):
    if n < 2:
        return n
    return fib(n - 1) + fib(n - 2)
print(fib(20))
def fibs(n):
    a, b = 0, 1
    out = []
    for _ in range(n):
        out.append(a)
        a, b = b, a + b
    return out
print(fibs(10))
)py", LR"py(6765
[0, 1, 1, 2, 3, 5, 8, 13, 21, 34]
)py" },

	{ L"float_repr", LR"py(
print(0.1 + 0.2, 1e16, 1.5e-5, 123.456, 1 / 3 * 3, 2.0 ** 0.5)
print(1e22, 1.0, 100.0, 0.0001, 0.00001, 3.14159e-10, 1e300 * 1e10)
print(float("inf"), -float("inf"), float("nan"), -0.0, 5e-324, 2.5e-308)
)py", LR"py(0.30000000000000004 1e+16 1.5e-05 123.456 1.0 1.4142135623730951
1e+22 1.0 100.0 0.0001 1e-05 3.14159e-10 inf
inf -inf nan -0.0 5e-324 2.5e-308
)py" },

	{ L"float_format", LR"py(
print(f"{3.14159:.2f} {2.5:e} {1234567.891:,.2f} {0.5:%} {1/3:.3g} {123456789.0:g}")
print("{:.0f} {:.1f} {:10.3f}| {:<8.2f}| {:+.1f}".format(2.5, 0.05, 3.14159, 2.0, 3.0))
print(format(1e-7, ".2e"), format(0.000123, "g"), format(1.0, ".3"), format(12345.678, ".3"))
)py", LR"py(3.14 2.500000e+00 1,234,567.89 50.000000% 0.333 1.23457e+08
2 0.1      3.142| 2.00    | +3.0
1.00e-07 0.000123 1.0 1.23e+04
)py" },

	{ L"int_format", LR"py(
print(f"{255:x} {255:#X} {5:08b} {42:>6} {42:<6}| {-3:+d} {1234567:,} {-42:05d} {255:#o}")
print("{:^7}|{:*>5}|{:_}".format(12, 3, 1000000))
)py", LR"py(ff 0XFF 00000101     42 42    | -3 1,234,567 -0042 0o377
  12   |****3|1_000_000
)py" },

	{ L"str_format", LR"py(
print("{} {} {}".format(1, "a", [2]))
print("{0}{1}{0}".format("x", "y"))
print("{name}={value:.1f}".format(name="pi", value=3.14159))
print("{0[1]} {1[k]} {{literal}}".format([5, 6], {"k": "v"}))
print("{!r} {:>4}".format("q", "ab"))
)py", LR"py(1 a [2]
xyx
pi=3.1
6 v {literal}
'q'   ab
)py" },

	{ L"percent_format", LR"py(
print("%d items, %s, %5.2f, %x, %r" % (3, "ok", 3.14159, 255, "q"))
print("%-5s|%05d|%%|%c" % ("ab", 42, 65))
print("%(a)s and %(b)d" % {"a": "x", "b": 7})
print("%s" % "single")
)py", LR"py(3 items, ok,  3.14, ff, 'q'
ab   |00042|%|A
x and 7
single
)py" },

	{ L"string_methods", LR"py(
s = "  Hello World  "
print(s.strip() + "|", s.lower().strip(), s.upper().strip(), s.lstrip() + "|", s.rstrip() + "|")
print("a,b,,c".split(","), " a  b ".split(), "-".join(["x", "y", "z"]))
print("a b c d".split(" ", 2), "a b c d".rsplit(" ", 1), "xxhixx".strip("x"))
print("hello".startswith("he"), "hello".endswith("lo"), "hello".find("l"), "hello".rfind("l"), "hello".find("z"))
print("hello".replace("l", "L"), "hello".count("l"), "hello".index("e"), "aaa".replace("a", "b", 2))
print("hello world".title(), "Hello".swapcase(), "hello".capitalize(), "abc".isalpha(), "123".isdigit(), " ".isspace())
print("42".zfill(5), "-42".zfill(5), "ab".center(6, "*"), "ab".ljust(4) + "|", "ab".rjust(4), "abc".center(6) + "|")
print("key=value=x".partition("="), "key=value=x".rpartition("="), "a\nb\r\nc".splitlines())
print("ABC".isupper(), "abc".islower(), "Abc".isupper(), "x1".isalnum())
)py", LR"py(Hello World| hello world HELLO WORLD Hello World  |   Hello World|
['a', 'b', '', 'c'] ['a', 'b'] x-y-z
['a', 'b', 'c d'] ['a b c', 'd'] hi
True True 2 3 -1
heLLo 2 1 bba
Hello World hELLO Hello True True True
00042 -0042 **ab** ab  |   ab  abc  |
('key', '=', 'value=x') ('key=value', '=', 'x') ['a', 'b', 'c']
True True False True
)py" },

	{ L"slicing", LR"py(
a = list(range(10))
print(a[2:5], a[::-1], a[-3:], a[::3], a[8:2:-2], a[:0], a[100:])
s = "abcdef"
print(s[1:4], s[::-1], s[-2:], s[::2], s[5:1:-1])
t = (1, 2, 3, 4)
print(t[1:3], t[-1], (1,)[0:1])
)py", LR"py([2, 3, 4] [9, 8, 7, 6, 5, 4, 3, 2, 1, 0] [7, 8, 9] [0, 3, 6, 9] [8, 6, 4] [] []
bcd fedcba ef ace fedc
(2, 3) 4 (1,)
)py" },

	{ L"slice_assign", LR"py(
a = [1, 2, 3, 4, 5]
a[1:3] = [9, 9, 9]
print(a)
del a[0]
print(a)
del a[::2]
print(a)
a[:] = []
print(a)
b = list(range(6))
b[::2] = ["x", "y", "z"]
print(b)
)py", LR"py([1, 9, 9, 9, 4, 5]
[9, 9, 9, 4, 5]
[9, 4]
[]
['x', 1, 'y', 3, 'z', 5]
)py" },

	{ L"list_methods", LR"py(
a = [3, 1, 2]
a.append(4)
a.extend([5, 6])
a.insert(0, 0)
print(a, a.pop(), a.pop(0), a.index(2), a.count(1))
a.remove(1)
a.reverse()
print(a)
a.sort()
print(a, a.copy() == a, a.copy() is a)
a.clear()
print(a, len(a))
)py", LR"py([3, 1, 2, 4, 5] 6 0 2 1
[5, 4, 2, 3]
[2, 3, 4, 5] True False
[] 0
)py" },

	{ L"sort_key", LR"py(
words = ["banana", "Apple", "cherry", "date"]
print(sorted(words))
print(sorted(words, key=len))
print(sorted(words, key=str.lower, reverse=True))
pairs = [(2, "b"), (1, "a"), (2, "a"), (1, "b")]
print(sorted(pairs))
print(sorted(pairs, key=lambda p: p[0]))
print(sorted(pairs, key=lambda p: p[0], reverse=True))
nums = [5, -3, 2, -8]
nums.sort(key=abs)
print(nums, sorted("hello"), sorted({3: 1, 1: 2}))
)py", LR"py(['Apple', 'banana', 'cherry', 'date']
['date', 'Apple', 'banana', 'cherry']
['date', 'cherry', 'banana', 'Apple']
[(1, 'a'), (1, 'b'), (2, 'a'), (2, 'b')]
[(1, 'a'), (1, 'b'), (2, 'b'), (2, 'a')]
[(2, 'b'), (2, 'a'), (1, 'a'), (1, 'b')]
[2, -3, 5, -8] ['e', 'h', 'l', 'l', 'o'] [1, 3]
)py" },

	{ L"dict_order", LR"py(
d = {}
d["z"] = 1
d["a"] = 2
d["m"] = 3
print(d, list(d), list(d.values()), list(d.items()))
del d["a"]
d["a"] = 9
print(d)
d["z"] = 100
print(d, len(d))
)py", LR"py({'z': 1, 'a': 2, 'm': 3} ['z', 'a', 'm'] [1, 2, 3] [('z', 1), ('a', 2), ('m', 3)]
{'z': 1, 'm': 3, 'a': 9}
{'z': 100, 'm': 3, 'a': 9} 3
)py" },

	{ L"dict_methods", LR"py(
d = {"a": 1}
print(d.get("a"), d.get("b"), d.get("b", 0), d.setdefault("c", 5), d)
d.update({"x": 1}, y=2)
print(d, d.pop("x"), d.pop("nope", "default"))
print(d.popitem(), d, "a" in d, "zz" not in d)
e = dict(a=1, b=2)
f = dict([("k", "v")])
print(e, f, dict.fromkeys("ab", 0), {**e, "c": 3})
for k, v in e.items():
    print(k, v)
)py", LR"py(1 None 0 5 {'a': 1, 'c': 5}
{'a': 1, 'c': 5, 'y': 2} 1 default
('y', 2) {'a': 1, 'c': 5} True True
{'a': 1, 'b': 2} {'k': 'v'} {'a': 0, 'b': 0} {'a': 1, 'b': 2, 'c': 3}
a 1
b 2
)py" },

	{ L"dict_keys", LR"py(
d = {1: "int", 1.5: "float", "s": "str", (1, 2): "tuple", None: "none", True: "bool?"}
print(d[1], d[1.5], d["s"], d[(1, 2)], d[None], len(d))
print({1.0: "x"}[1], {2: "y"}[2.0])
)py", LR"py(bool? float str tuple none 5
x y
)py" },

	{ L"closures", LR"py(
def counter():
    n = 0
    def inc():
        nonlocal n
        n += 1
        return n
    return inc
c = counter()
c()
c()
print(c())
d = counter()
print(d(), c())
def adder(k):
    return lambda x: x + k
print(adder(3)(4), list(map(adder(10), [1, 2])))
)py", LR"py(3
1 4
7 [11, 12]
)py" },

	{ L"late_binding", LR"py(
fs = [lambda: i for i in range(3)]
print([f() for f in fs])
gs = [lambda i=i: i for i in range(3)]
print([g() for g in gs])
def make():
    items = []
    for j in range(3):
        def show(j=j):
            return j * 10
        items.append(show)
    return items
print([h() for h in make()])
)py", LR"py([2, 2, 2]
[0, 1, 2]
[0, 10, 20]
)py" },

	{ L"global_keyword", LR"py(
x = 1
def f():
    global x
    x = 5
def g():
    x = 7
    return x
f()
print(x, g(), x)
counter = 0
def bump():
    global counter
    counter += 1
for _ in range(4):
    bump()
print(counter)
)py", LR"py(5 7 5
4
)py" },

	{ L"classes", LR"py(
class Point:
    def __init__(self, x, y):
        self.x = x
        self.y = y
    def __repr__(self):
        return "Point(%d, %d)" % (self.x, self.y)
    def __add__(self, other):
        return Point(self.x + other.x, self.y + other.y)
    def __eq__(self, other):
        return isinstance(other, Point) and self.x == other.x and self.y == other.y
    def norm2(self):
        return self.x ** 2 + self.y ** 2
p = Point(1, 2) + Point(3, 4)
print(p, p.norm2(), Point(1, 2) == Point(1, 2), Point(1, 2) != Point(2, 1), [p])
p.x = 10
print(p.x, getattr(p, "y"), hasattr(p, "z"), getattr(p, "z", "none"))
setattr(p, "z", 3)
print(p.z, type(p).__name__)
)py", LR"py(Point(4, 6) 52 True True [Point(4, 6)]
10 6 False none
3 Point
)py" },

	{ L"inheritance", LR"py(
class Animal:
    sound = "..."
    def __init__(self, name):
        self.name = name
    def speak(self):
        return self.name + " says " + self.sound
    def kind(self):
        return "animal"
class Dog(Animal):
    sound = "woof"
    def __init__(self, name):
        super().__init__(name)
        self.tricks = []
    def kind(self):
        return "dog, a kind of " + super().kind()
d = Dog("Rex")
print(d.speak(), "|", d.kind(), d.tricks)
print(isinstance(d, Animal), isinstance(d, Dog), issubclass(Dog, Animal), issubclass(Animal, Dog))
print(isinstance(3, (str, int)), type(d) == Dog, type(d) is Animal)
)py", LR"py(Rex says woof | dog, a kind of animal []
True True True False
True True False
)py" },

	{ L"class_attributes", LR"py(
class Counter:
    count = 0
    def __init__(self):
        Counter.count += 1
        self.id = Counter.count
a = Counter()
b = Counter()
print(Counter.count, a.id, b.id, a.count)
a.count = 99
print(Counter.count, a.count, b.count)
)py", LR"py(2 1 2 2
2 99 2
)py" },

	{ L"decorators", LR"py(
class Temp:
    def __init__(self):
        self._c = 0
    @property
    def celsius(self):
        return self._c
    @celsius.setter
    def celsius(self, value):
        self._c = value
    @staticmethod
    def unit():
        return "C"
    @classmethod
    def make(cls):
        t = cls()
        t.celsius = 25
        return t
t = Temp.make()
print(t.celsius, Temp.unit(), t.unit())
t.celsius = 30
print(t.celsius)
def twice(fn):
    def wrapper(*args):
        return fn(*args) * 2
    return wrapper
@twice
def three():
    return 3
print(three())
)py", LR"py(25 C C
30
6
)py" },

	{ L"dunder_protocols", LR"py(
class Bag:
    def __init__(self, *items):
        self.items = list(items)
    def __len__(self):
        return len(self.items)
    def __getitem__(self, i):
        return self.items[i]
    def __setitem__(self, i, v):
        self.items[i] = v
    def __contains__(self, x):
        return x in self.items
    def __iter__(self):
        return iter(self.items)
    def __str__(self):
        return "Bag" + str(self.items)
    def __bool__(self):
        return len(self.items) > 0
    def __lt__(self, other):
        return len(self) < len(other)
b = Bag(1, 2, 3)
b[0] = 10
print(len(b), b[0], b[-1], 2 in b, 7 in b, list(b), str(b), bool(Bag()), bool(b))
print(sorted([Bag(1, 2), Bag(), Bag(5)], key=len)[0], min(Bag(1, 2), Bag(1)))
)py", LR"py(3 10 3 True False [10, 2, 3] Bag[10, 2, 3] False True
Bag[] Bag[1]
)py" },

	{ L"str_repr", LR"py(
class A:
    def __str__(self):
        return "str-A"
    def __repr__(self):
        return "repr-A"
a = A()
print(a, [a], (a,), {"k": a}, str(a), repr(a), f"{a} {a!r}")
)py", LR"py(str-A [repr-A] (repr-A,) {'k': repr-A} str-A repr-A str-A repr-A
)py" },

	{ L"exceptions_basic", LR"py(
try:
    1 / 0
except ZeroDivisionError as e:
    print("caught", e)
try:
    [][1]
except LookupError as e:
    print(type(e).__name__, e)
try:
    {}["x"]
except KeyError as e:
    print("missing", e)
try:
    int("abc")
except ValueError as e:
    print(e)
try:
    None.foo
except AttributeError as e:
    print(e)
try:
    "a" + 1
except TypeError:
    print("type error")
)py", LR"py(caught division by zero
IndexError list index out of range
missing 'x'
invalid literal for int() with base 10: 'abc'
'NoneType' object has no attribute 'foo'
type error
)py" },

	{ L"finally", LR"py(
def f():
    try:
        return 1
    finally:
        print("finally")
print(f())
def g():
    for i in range(3):
        try:
            if i == 1:
                continue
            print("body", i)
        finally:
            print("cleanup", i)
g()
def h():
    try:
        raise ValueError("x")
    finally:
        print("h finally")
try:
    h()
except ValueError as e:
    print("propagated", e)
def k():
    try:
        return "try"
    finally:
        return "finally wins"
print(k())
)py", LR"py(finally
1
body 0
cleanup 0
cleanup 1
body 2
cleanup 2
h finally
propagated x
finally wins
)py" },

	{ L"custom_exceptions", LR"py(
class MyError(Exception):
    def __init__(self, code):
        super().__init__("code %d" % code)
        self.code = code
try:
    raise MyError(42)
except MyError as e:
    print(e, e.code, e.args, repr(e))
class Plain(ValueError):
    pass
try:
    raise Plain("p", 2)
except ValueError as e:
    print(type(e).__name__, e.args, str(e))
try:
    raise RuntimeError
except Exception as e:
    print(repr(e), str(e) == "")
)py", LR"py(code 42 42 ('code 42',) MyError('code 42')
Plain ('p', 2) ('p', 2)
RuntimeError() True
)py" },

	{ L"reraise", LR"py(
def risky():
    try:
        raise ValueError("inner")
    except ValueError:
        print("handling")
        raise
try:
    risky()
except ValueError as e:
    print("outer", e)
try:
    try:
        raise KeyError("k")
    except KeyError as e:
        raise RuntimeError("wrapped") from e
except RuntimeError as e:
    print(e, type(e.__cause__).__name__)
try:
    raise TypeError("t")
except (ValueError, TypeError) as e:
    print("tuple catch", e)
)py", LR"py(handling
outer inner
wrapped KeyError
tuple catch t
)py" },

	{ L"try_else", LR"py(
for value in ["1", "x"]:
    try:
        n = int(value)
    except ValueError:
        print("bad", value)
    else:
        print("good", n)
    finally:
        print("done", value)
)py", LR"py(good 1
done 1
bad x
done x
)py" },

	{ L"uncaught", LR"py(
print("before")
def fail():
    raise ValueError("bad value")
fail()
print("never")
)py", LR"py(before
error line 4: ValueError: bad value
)py" },

	{ L"assert", LR"py(
try:
    assert 1 == 2, "nope"
except AssertionError as e:
    print("assert", e)
assert True
print("ok")
)py", LR"py(assert nope
ok
)py" },

	{ L"generators", LR"py(
def gen(n):
    for i in range(n):
        yield i * i
print(list(gen(5)))
def count():
    i = 0
    while True:
        yield i
        i += 1
g = count()
print(next(g), next(g), next(g))
def guarded():
    try:
        yield 1
        yield 2
    finally:
        print("done")
for x in guarded():
    print(x)
)py", LR"py([0, 1, 4, 9, 16]
0 1 2
1
2
done
)py" },

	{ L"generator_send", LR"py(
def acc():
    total = 0
    while True:
        x = yield total
        total += x
a = acc()
next(a)
print(a.send(5), a.send(10))
def inner():
    yield 1
    yield 2
def outer():
    yield 0
    yield from inner()
    yield from [3, 4]
    yield 5
print(list(outer()))
def stop_early():
    yield 1
    return
    yield 2
print(list(stop_early()), next(iter([]), "empty"))
)py", LR"py(5 15
[0, 1, 2, 3, 4, 5]
[1] empty
)py" },

	{ L"generator_state", LR"py(
def walk(tree):
    for node in tree:
        if isinstance(node, list):
            yield from walk(node)
        else:
            yield node
print(list(walk([1, [2, [3, 4]], 5])))
def pairs(items):
    it = iter(items)
    for a in it:
        try:
            b = next(it)
        except StopIteration:
            b = None
        yield (a, b)
print(list(pairs([1, 2, 3])))
def nested():
    for i in range(3):
        if i % 2 == 0:
            with_else = "even"
        else:
            with_else = "odd"
        while True:
            yield i, with_else
            break
print(list(nested()))
)py", LR"py([1, 2, 3, 4, 5]
[(1, 2), (3, None)]
[(0, 'even'), (1, 'odd'), (2, 'even')]
)py" },

	{ L"generator_expressions", LR"py(
print(sum(x * x for x in range(10)))
print(max(len(w) for w in ["a", "abc", "ab"]))
g = (c.upper() for c in "abc" if c != "b")
print(next(g), list(g))
print(list(x + y for x in range(3) for y in range(2)))
print(any(n > 3 for n in [1, 5]), all(n > 0 for n in []))
)py", LR"py(285
3
A ['C']
[0, 1, 1, 2, 2, 3]
True True
)py" },

	{ L"comprehensions", LR"py(
print([(x, y) for x in range(3) for y in range(x)])
print([x for x in range(20) if x % 3 == 0 if x % 2 == 0])
print({k: k * k for k in range(4)})
print(sorted({x % 3 for x in range(10)}))
print([[i * j for j in range(3)] for i in range(3)])
x = "outer"
print([x for x in "ab"], x)
words = ["apple", "bob", "kayak"]
print({w: w == w[::-1] for w in words})
)py", LR"py([(1, 0), (2, 0), (2, 1)]
[0, 6, 12, 18]
{0: 0, 1: 1, 2: 4, 3: 9}
[0, 1, 2]
[[0, 0, 0], [0, 1, 2], [0, 2, 4]]
['a', 'b'] outer
{'apple': False, 'bob': True, 'kayak': True}
)py" },

	{ L"enumerate_zip", LR"py(
for i, (a, b) in enumerate(zip("abc", [1, 2, 3]), start=1):
    print(i, a, b)
print(list(enumerate(["x", "y"])), list(zip([1, 2, 3], "ab")))
m = [[1, 2, 3], [4, 5, 6]]
print([list(r) for r in zip(*m)])
)py", LR"py(1 a 1
2 b 2
3 c 3
[(0, 'x'), (1, 'y')] [(1, 'a'), (2, 'b')]
[[1, 4], [2, 5], [3, 6]]
)py" },

	{ L"map_filter", LR"py(
print(list(map(lambda x: x * 2, [1, 2, 3])))
print(list(filter(None, [0, 1, "", 2, None, "a"])))
print(list(map(pow, [2, 3], [3, 2])), list(filter(lambda s: s.startswith("a"), ["ab", "b", "ac"])))
print(list(map(str, range(3))), "".join(map(str, [1, 2, 3])))
)py", LR"py([2, 4, 6]
[1, 2, 'a']
[8, 9] ['ab', 'ac']
['0', '1', '2'] 123
)py" },

	{ L"unpacking", LR"py(
a, *b, c = range(5)
print(a, b, c)
first, (x, y) = 1, (2, 3)
print(first, x, y)
p, q = 1, 2
p, q = q, p
print(p, q)
*init, last = "hello"
print(init, last)
[m, n] = [7, 8]
print(m + n)
try:
    u, v = [1, 2, 3]
except ValueError as e:
    print(e)
try:
    u, v, w = [1, 2]
except ValueError as e:
    print(e)
for k, *rest in [(1, 2, 3), (4,)]:
    print(k, rest)
)py", LR"py(0 [1, 2, 3] 4
1 2 3
2 1
['h', 'e', 'l', 'l'] o
15
too many values to unpack (expected 2, got 3)
not enough values to unpack (expected 3, got 2)
1 [2, 3]
4 []
)py" },

	{ L"loops_else", LR"py(
primes = []
for n in range(2, 30):
    for d in range(2, n):
        if n % d == 0:
            break
    else:
        primes.append(n)
print(primes)
i = 0
while i < 5:
    i += 1
    if i == 2:
        continue
    if i == 4:
        break
    print("i", i)
else:
    print("never")
j = 0
while j < 2:
    j += 1
else:
    print("while else", j)
)py", LR"py([2, 3, 5, 7, 11, 13, 17, 19, 23, 29]
i 1
i 3
while else 2
)py" },

	{ L"builtins_numeric", LR"py(
print(min(3, 1, 2), max([4, 9, 2]), sum([1, 2, 3], 10), abs(-5), abs(-2.5))
print(round(2.5), round(3.5), round(2.675, 2), round(-0.5), round(1234, -2), round(1.25, 1), round(7))
print(divmod(17, 5), divmod(-17, 5), pow(2, 10), pow(3, 4, 5), pow(2, 0.5))
print(max("apple", "pear", key=len), min([], default="none"), max(1, 2.5), min([3, 1], key=lambda v: -v))
print(sum([0.1] * 10), sum([1.5, 2.5]), abs(-(2 ** 70)))
)py", LR"py(1 9 16 5 2.5
2 4 2.67 0 1200 1.2 7
(3, 2) (-4, 3) 1024 1 1.4142135623730951
apple none 2.5 3
1.0 4.0 1180591620717411303424
)py" },

	{ L"conversions", LR"py(
print(int("42"), int("ff", 16), int("0x1f", 0), int(3.9), int(-3.9), float("1.5"), str(10), int("  7  "), float("1e3"))
print(int("-1_000"), int(True), float(3), str(2.0), str(None), bool(""), bool("x"), bool([]), int("0b101", 2))
print(list("abc"), tuple([1, 2]), set([1, 1]), list({"a": 1}), list((1, 2)), str([1, "a"]))
print(int(1e20), int(-2.5e19), float(2 ** 80))
)py", LR"py(42 255 31 3 -3 1.5 10 7 1000.0
-1000 1 3.0 2.0 None False True False 5
['a', 'b', 'c'] (1, 2) {1} ['a'] [1, 2] [1, 'a']
100000000000000000000 -25000000000000000000 1.2089258196146292e+24
)py" },

	{ L"char_codes", LR"py(
print(hex(255), bin(5), oct(8), ord("A"), chr(97), hex(-1), hex(2 ** 64), bin(0))
print(ord("é"), chr(0x263A), len(chr(0x263A)), ord(chr(0x1F600)))
)py", LR"py(0xff 0b101 0o10 65 a -0x1 0x10000000000000000 0b0
233 ☺ 1 128512
)py" },

	{ L"types", LR"py(
print(type(1), type("a"), type([]), type(None), type(1.5), type(True), type({}), type(()))
print(type(1).__name__, type(len).__name__, isinstance(True, int), isinstance(1, bool), type(2 ** 70) == int)
class K:
    pass
print(type(K()) is K, isinstance(K(), object), type(K).__name__, callable(K), callable(3))
)py", LR"py(<class 'int'> <class 'str'> <class 'list'> <class 'NoneType'> <class 'float'> <class 'bool'> <class 'dict'> <class 'tuple'>
int builtin_function_or_method True False True
True True type True False
)py" },

	{ L"bool_logic", LR"py(
print(True + True, True and 0, 0 or "x", not None, 1 < 2 < 3, 3 > 2 > 2, None or [] or 0)
x = 5
print("big" if x > 3 else "small", 1 < x < 10, x == 5 == 5.0, x is not None)
print(True & False, True | False, True ^ True, [] is [], None is None)
)py", LR"py(2 0 x True True False 0
big True True True
False True False False True
)py" },

	{ L"bitwise", LR"py(
print(5 & 3, 5 | 3, 5 ^ 3, ~5, 1 << 70, -16 >> 2, (1 << 70) >> 68)
print(-1 & 0xFF, (2 ** 70) | 1, -(2 ** 70) & 0xFFFF, ~(2 ** 70), (2 ** 64) ^ (2 ** 64 + 5))
x = 0x1234
x |= 0xF000
x &= ~0x0004
x ^= 1
x <<= 4
x >>= 8
print(hex(x), (0x12345678 >> 8) & 0xFF)
)py", LR"py(1 7 6 -6 1180591620717411303424 -4 4
255 1180591620717411303425 0 -1180591620717411303425 5
0xf23 86
)py" },

	{ L"string_literals", LR"py(
print(repr("it's"), repr('say "hi"'), repr("a\nb"), "tab\tend", repr("\\"))
s = """line1
line2"""
print(s)
print(r"\n raw", len("""abc"""), 'single' "joined", "\x41B\101")
print("multi" \
      "line")
)py", LR"py("it's" 'say "hi"' 'a\nb' tab	end '\\'
line1
line2
\n raw 3 singlejoined ABA
multiline
)py" },

	{ L"bytes", LR"py(
b = b"\x00\x01AB"
print(b, len(b), b[2], list(b), b.hex(), b[1:3])
print("hé".encode(), b"abc".decode(), bytes([65, 66]), bytes(3), b"ab" + b"cd", b"x" * 3)
print(b"abcab".count(b"ab"), b"abc".find(b"c"), b"ab" == b"ab", b"ab" < b"b", 65 in b"AB")
)py", LR"py(b'\x00\x01AB' 4 65 [0, 1, 65, 66] 00014142 b'\x01A'
b'h\xc3\xa9' abc b'AB' b'\x00\x00\x00' b'abcd' b'xxx'
2 2 True True True
)py" },

	{ L"int_bytes", LR"py(
print(int.from_bytes(b"\x01\x02", "little"), (1024).to_bytes(2, "big"), int.from_bytes(b"\xff\xff", "big", signed=True))
print((-2).to_bytes(2, "little", signed=True), int.from_bytes(bytes([0x78, 0x56, 0x34, 0x12]), byteorder="little") == 0x12345678)
print((255).bit_length(), (0).bit_length(), (2 ** 100).bit_length(), (-8).bit_length())
)py", LR"py(513 b'\x04\x00' -1
b'\xfe\xff' True
8 0 101 4
)py" },

	{ L"fstrings", LR"py(
name = "x"
vals = [1, 2]
print(f"{name!r} {vals[1] + 1} {len(vals)} {'nested'} {{braces}} {3 * 4:>5}")
width = 6
print(f"[{name:>{width}}] [{3.14159:.{2}f}] {'%s' % 'pct'} {vals}")
print(f"""triple {name}""", f'{"q"}', f"{1}{2}{3}", F"{2 ** 8}")
d = {"k": 1}
print(f"{d['k']} {(lambda q: q * 2)(4)} {[c for c in 'ab']}")
)py", LR"py('x' 3 2 nested {braces}    12
[     x] [3.14] pct [1, 2]
triple x q 123 256
1 8 ['a', 'b']
)py" },

	{ L"arguments", LR"py(
def f(a, b=2, *args, c=3, **kw):
    return (a, b, args, c, kw)
print(f(1))
print(f(1, 5, 6, 7, c=8, d=9))
print(f(b=1, a=0))
def g(x, y, z):
    return x + y + z
print(g(*[1, 2], **{"z": 3}), g(1, *(2, 3)), g(z=1, y=2, x=3))
def keyword_only(*, flag=False):
    return flag
print(keyword_only(), keyword_only(flag=True))
try:
    g(1)
except TypeError:
    print("missing")
try:
    g(1, 2, 3, 4)
except TypeError:
    print("too many")
try:
    g(1, 2, w=3)
except TypeError:
    print("unexpected")
)py", LR"py((1, 2, (), 3, {})
(1, 5, (6, 7), 8, {'d': 9})
(0, 1, (), 3, {})
6 6 6
False True
missing
too many
unexpected
)py" },

	{ L"default_mutable", LR"py(
def append_to(item, bucket=[]):
    bucket.append(item)
    return bucket
print(append_to(1), append_to(2))
def fresh(item, bucket=None):
    if bucket is None:
        bucket = []
    bucket.append(item)
    return bucket
print(fresh(1), fresh(2))
)py", LR"py([1, 2] [1, 2]
[1] [2]
)py" },

	{ L"recursion", LR"py(
def hanoi(n, a, b, c):
    if n == 0:
        return 0
    return hanoi(n - 1, a, c, b) + 1 + hanoi(n - 1, c, b, a)
print(hanoi(10, "a", "b", "c"))
def ackermann(m, n):
    if m == 0:
        return n + 1
    if n == 0:
        return ackermann(m - 1, 1)
    return ackermann(m - 1, ackermann(m, n - 1))
print(ackermann(2, 3))
def depth(n):
    return 0 if n == 0 else 1 + depth(n - 1)
print(depth(150))
)py", LR"py(1023
9
150
)py" },

	{ L"recursion_limit", LR"py(
def forever(n):
    return forever(n + 1)
try:
    forever(0)
except RecursionError:
    print("recursion caught")
print("still alive")
)py", LR"py(recursion caught
still alive
)py" },

	{ L"reversed", LR"py(
print(list(reversed([1, 2, 3])), "".join(reversed("abc")), list(reversed(range(3))), list(reversed(range(1, 10, 3))))
print(list(reversed((1, 2))), list(reversed({"a": 1, "b": 2})))
)py", LR"py([3, 2, 1] cba [2, 1, 0] [7, 4, 1]
[2, 1] ['b', 'a']
)py" },

	{ L"membership", LR"py(
print(2 in [1, 2], "b" in "abc", 3 in {3: 4}, 5 in range(0, 10, 5), "x" not in "abc", (1, 2) in [(1, 2)])
print(4 in range(0, 10, 5), "" in "abc", 1.0 in [1], None in [None])
)py", LR"py(True True True True True True
False True True True
)py" },

	{ L"sets", LR"py(
a = {1, 2, 3}
b = {2, 3, 4}
print(sorted(a | b), sorted(a & b), sorted(a - b), sorted(a ^ b), a <= {1, 2, 3, 4}, a < a, a == {3, 2, 1})
s = set()
s.add(1)
s.add(1)
s.update([2, 3])
s.discard(9)
s.remove(2)
print(sorted(s), len(s), 3 in s, set(), sorted(a.union([7], (8,))), sorted(a.intersection(b)), a.isdisjoint({9}))
c = {1, 2}
c |= {3}
c -= {1}
print(sorted(c), {1, 2}.issubset({1, 2, 3}), {1, 2, 3}.issuperset({2}))
)py", LR"py([1, 2, 3, 4] [2, 3] [1] [1, 4] True False True
[1, 3] 2 True set() [1, 2, 3, 7, 8] [2, 3] True
[2, 3] True True
)py" },

	{ L"any_all", LR"py(
print(any([0, 0, 1]), all([1, 2, 0]), all([]), any([]), any(x > 2 for x in [1, 2, 3]))
)py", LR"py(True False True False True
)py" },

	{ L"with_statement", LR"py(
class Ctx:
    def __init__(self, name, swallow=False):
        self.name = name
        self.swallow = swallow
    def __enter__(self):
        print("enter", self.name)
        return self
    def __exit__(self, kind, value, trace):
        print("exit", self.name, kind.__name__ if kind else None)
        return self.swallow
with Ctx("a") as c:
    print("body", c.name)
with Ctx("b", True):
    raise ValueError("hidden")
print("after b")
try:
    with Ctx("c"), Ctx("d"):
        raise KeyError("k")
except KeyError:
    print("propagated")
)py", LR"py(enter a
body a
exit a None
enter b
exit b ValueError
after b
enter c
enter d
exit d KeyError
exit c KeyError
propagated
)py" },

	{ L"plumb_basics", LR"py(
import plumb
print(hex(plumb.here()), len(plumb.functions()), plumb.name(0x140001000))
print(plumb.byte(0x140001000), hex(plumb.word(0x140001000)), hex(plumb.dword(0x140001000)), hex(plumb.qword(0x140001000)))
print([hex(f) for f in plumb.functions()])
)py", LR"py(0x140001000 3 start
85 0x4855 0xe5894855 0x20ec8348e5894855
['0x140001000', '0x140001010', '0x140001040']
)py" },

	{ L"plumb_code", LR"py(
import plumb as p
from plumb import decompile, read_bytes
print(p.disassemble(0x140001000, 3), end="")
print(read_bytes(0x140001000, 4), read_bytes(0x140001000, 2).hex())
print(decompile(0x140001010))
try:
    decompile(0x150000000)
except RuntimeError as e:
    print("error:", e)
)py", LR"py(140001000  push rbp
140001001  mov rbp, rsp
140001002  sub rsp, 0x20
b'UH\x89\xe5' 5548
int fn_140001010 ( void ) {
	return 0;
}
error: no function at that address
)py" },

	{ L"plumb_names", LR"py(
import plumb
print(plumb.name(0x140001010), plumb.name(0x150000000))
print(plumb.set_name(0x140001010, "helper"), plumb.name(0x140001010))
print([hex(a) for a in plumb.refs_to(0x140001010)], plumb.xrefs(0x140001040), [hex(a) for a in plumb.refs_from(0x140001008)])
print(hex(plumb.image_base()), hex(plumb.entry()))
try:
    plumb.not_a_function()
except AttributeError as e:
    print(e)
for f in plumb.functions():
    print(hex(f), plumb.name(f), plumb.byte(f))
)py", LR"py(fn_140001010 None
True helper
['0x140001008'] [] ['0x140001010']
0x140000000 0x140001000
module 'plumb' has no function 'not_a_function'
0x140001000 start 85
0x140001010 helper 16
0x140001040 fn_140001040 64
)py" },

	{ L"math_module", LR"py(
import math
print(math.sqrt(16), math.floor(2.7), math.ceil(2.1), math.pi, math.gcd(12, 18), math.isqrt(17), math.trunc(-2.5), math.fabs(-3))
from math import sqrt, inf
print(sqrt(2), inf > 10 ** 300, math.floor(-0.5), math.isqrt(10 ** 30))
)py", LR"py(4.0 2 3 3.141592653589793 6 4 -2 3.0
1.4142135623730951 True -1 1000000000000000
)py" },

	{ L"import_error", LR"py(
try:
    import nosuchmodule
except ImportError as e:
    print(e)
)py", LR"py(No module named 'nosuchmodule'
)py" },

	{ L"names_errors", LR"py(
x = 1
del x
try:
    print(x)
except NameError as e:
    print(e)
def f():
    print(y)
    y = 1
try:
    f()
except UnboundLocalError:
    print("unbound")
try:
    undefined_thing()
except NameError as e:
    print(e)
)py", LR"py(name 'x' is not defined
unbound
name 'undefined_thing' is not defined
)py" },

	{ L"sequence_ops", LR"py(
print("ab" * 3, [0] * 3, (1,) * 2, "a" + "b", 3 * "x", [1, 2] + [3], (1,) + (2,))
print([1, 2] < [1, 3], (1, 2) < (1, 2, 0), "abc" < "abd", [1, [2]] == [1, [2]], max([1, 2], [1, 3]))
l = [1, 2]
l += [3]
l += (4,)
l *= 2
print(l, len(l))
)py", LR"py(ababab [0, 0, 0] (1, 1) ab xxx [1, 2, 3] (1, 2)
True True True True [1, 3]
[1, 2, 3, 4, 1, 2, 3, 4] 8
)py" },

	{ L"nested_functions", LR"py(
def outer():
    def fact(n):
        return 1 if n <= 1 else n * fact(n - 1)
    return fact(10)
print(outer())
def make_stack():
    items = []
    def push(x):
        items.append(x)
    def pop():
        return items.pop()
    return push, pop
push, pop = make_stack()
push(1)
push(2)
print(pop(), pop())
def scopes():
    a = 1
    def middle():
        b = 2
        def inner():
            return a + b
        return inner()
    return middle()
print(scopes())
)py", LR"py(3628800
2 1
3
)py" },

	{ L"word_count", LR"py(
text = "the cat the hat the end cat"
counts = {}
for w in text.split():
    counts[w] = counts.get(w, 0) + 1
print(counts)
print(sorted(counts.items(), key=lambda kv: (-kv[1], kv[0])))
top = max(counts, key=counts.get)
print(top, counts[top])
)py", LR"py({'the': 3, 'cat': 2, 'hat': 1, 'end': 1}
[('the', 3), ('cat', 2), ('end', 1), ('hat', 1)]
the 3
)py" },

	{ L"string_alignment", LR"py(
print(f"|{'ab':^6}|{'ab':*<5}|{'ab':>4}|{'abcdef':.3}|")
for name, value in [("alpha", 1), ("b", 22)]:
    print(f"{name:<6}{value:>4}")
)py", LR"py(|  ab  |ab***|  ab|abc|
alpha    1
b       22
)py" },

	{ L"iterator_class", LR"py(
class Countdown:
    def __init__(self, start):
        self.current = start
    def __iter__(self):
        return self
    def __next__(self):
        if self.current <= 0:
            raise StopIteration
        self.current -= 1
        return self.current + 1
print(list(Countdown(3)))
class Range2:
    def __init__(self, n):
        self.n = n
    def __iter__(self):
        for i in range(self.n):
            yield i * 2
print(list(Range2(4)), sum(Range2(3)), 4 in Range2(3))
it = iter([1, 2])
print(next(it), next(it), next(it, "end"))
)py", LR"py([3, 2, 1]
[0, 2, 4, 6] 6 True
1 2 end
)py" },

	{ L"getattr_hook", LR"py(
class Proxy:
    def __init__(self):
        self.real = 1
    def __getattr__(self, name):
        return "virtual " + name
p = Proxy()
print(p.real, p.anything, getattr(p, "other"))
)py", LR"py(1 virtual anything virtual other
)py" },

	{ L"operator_overloads", LR"py(
class Vec:
    def __init__(self, x, y):
        self.x, self.y = x, y
    def __add__(self, o):
        return Vec(self.x + o.x, self.y + o.y)
    def __sub__(self, o):
        return Vec(self.x - o.x, self.y - o.y)
    def __mul__(self, k):
        return Vec(self.x * k, self.y * k)
    def __rmul__(self, k):
        return self * k
    def __neg__(self):
        return Vec(-self.x, -self.y)
    def __eq__(self, o):
        return self.x == o.x and self.y == o.y
    def __hash__(self):
        return hash((self.x, self.y))
    def __repr__(self):
        return f"Vec({self.x}, {self.y})"
a = Vec(1, 2)
print(a + a, a - Vec(1, 1), a * 3, 2 * a, -a, a == Vec(1, 2))
print(len({Vec(1, 2), Vec(1, 2), Vec(0, 0)}), {Vec(1, 2): "found"}[Vec(1, 2)])
)py", LR"py(Vec(2, 4) Vec(0, 1) Vec(3, 6) Vec(2, 4) Vec(-1, -2) True
2 found
)py" },

	{ L"int_overflow_loop", LR"py(
x = 1
for i in range(100):
    x *= 3
print(x % 1000000007, x.bit_length(), x > 2 ** 150)
total = 0
for i in range(1, 101):
    total += i ** 10
print(total)
print(sum(range(10 ** 6)), 10 ** 18 * 10)
)py", LR"py(886041711 159 True
959924142434241924250
499999500000 10000000000000000000
)py" },

	{ L"float_ops", LR"py(
print(7.5 // 2, -7.5 // 2, 7.5 % 2, -7.5 % 2, 2.0 ** 10, 1e308 * 10, -1e308 * 10)
print(0.1 * 3, 1.1 + 2.2, 3.0 * 1.1, 100 * 1.1, 1 / 7)
print(float(10 ** 20), 2 ** 0.5 * 2 ** 0.5, 1.5 == 1.5, 0.1 + 0.2 == 0.3, 3 == 3.0, (2 ** 53 + 1) == float(2 ** 53 + 1))
print((1.5).is_integer(), (2.0).is_integer(), 5 / 2 * 2, int(2.999999), 1e-3)
)py", LR"py(3.0 -4.0 1.5 0.5 1024.0 inf -inf
0.30000000000000004 3.3000000000000003 3.3000000000000003 110.00000000000001 0.14285714285714285
1e+20 2.0000000000000004 True False True False
False True 5.0 2 0.001
)py" },

	{ L"zero_division", LR"py(
for expr in ["1 // 0", "1 % 0", "1.0 / 0", "2 ** 100 // 0"]:
    try:
        eval_result = None
        if expr == "1 // 0":
            eval_result = 1 // 0
        elif expr == "1 % 0":
            eval_result = 1 % 0
        elif expr == "1.0 / 0":
            eval_result = 1.0 / 0
        else:
            eval_result = 2 ** 100 // 0
    except ZeroDivisionError as e:
        print(expr, "->", e)
)py", LR"py(1 // 0 -> division by zero
1 % 0 -> division by zero
1.0 / 0 -> division by zero
2 ** 100 // 0 -> division by zero
)py" },

	{ L"string_iteration", LR"py(
s = "héllo"
print(len(s), s[1], s.upper(), [c for c in s if c in "aeiouéè"], s.encode("utf-8").decode("utf-8") == s)
out = ""
for ch in "abc":
    out = ch + out
print(out, "abc"[1:], "x".join("abc"), "  ".join(["a", "b"]))
)py", LR"py(5 é HÉLLO ['é', 'o'] True
cba bc axbxc a  b
)py" },

	{ L"while_algorithms", LR"py(
def gcd(a, b):
    while b:
        a, b = b, a % b
    return a
def isqrt(n):
    x = n
    y = (x + 1) // 2
    while y < x:
        x = y
        y = (x + n // x) // 2
    return x
def collatz(n):
    steps = 0
    while n != 1:
        n = n // 2 if n % 2 == 0 else 3 * n + 1
        steps += 1
    return steps
print(gcd(1071, 462), isqrt(10 ** 20), collatz(27))
)py", LR"py(21 10000000000 111
)py" },

	{ L"sieve", LR"py(
def sieve(n):
    flags = [True] * (n + 1)
    flags[0] = flags[1] = False
    for i in range(2, int(n ** 0.5) + 1):
        if flags[i]:
            for j in range(i * i, n + 1, i):
                flags[j] = False
    return [i for i, f in enumerate(flags) if f]
p = sieve(1000)
print(len(p), p[-5:], sum(p))
)py", LR"py(168 [971, 977, 983, 991, 997] 76127
)py" },

	{ L"sorting_algorithms", LR"py(
def quicksort(a):
    if len(a) <= 1:
        return a
    pivot = a[len(a) // 2]
    return quicksort([x for x in a if x < pivot]) + [x for x in a if x == pivot] + quicksort([x for x in a if x > pivot])
def bubble(a):
    a = list(a)
    for i in range(len(a)):
        for j in range(len(a) - 1 - i):
            if a[j] > a[j + 1]:
                a[j], a[j + 1] = a[j + 1], a[j]
    return a
data = [5, 3, 8, 1, 9, 2, 7, 3]
print(quicksort(data), bubble(data), sorted(data) == bubble(data))
)py", LR"py([1, 2, 3, 3, 5, 7, 8, 9] [1, 2, 3, 3, 5, 7, 8, 9] True
)py" },

	{ L"class_hierarchy", LR"py(
class Shape:
    def area(self):
        raise NotImplementedError("area")
    def describe(self):
        return f"{type(self).__name__} with area {self.area():.2f}"
class Rect(Shape):
    def __init__(self, w, h):
        self.w, self.h = w, h
    def area(self):
        return self.w * self.h
class Square(Rect):
    def __init__(self, s):
        super().__init__(s, s)
class Circle(Shape):
    def __init__(self, r):
        self.r = r
    def area(self):
        return 3.14159 * self.r ** 2
for s in [Rect(2, 3), Square(2), Circle(1)]:
    print(s.describe())
try:
    Shape().describe()
except NotImplementedError as e:
    print("abstract", e)
print(isinstance(Square(1), Shape), Square.__name__, issubclass(Square, (Circle, Rect)))
)py", LR"py(Rect with area 6.00
Square with area 4.00
Circle with area 3.14
abstract area
True Square True
)py" },

	{ L"linked_list", LR"py(
class Node:
    def __init__(self, value, next=None):
        self.value = value
        self.next = next
class LinkedList:
    def __init__(self):
        self.head = None
        self.size = 0
    def push(self, value):
        self.head = Node(value, self.head)
        self.size += 1
    def __iter__(self):
        node = self.head
        while node:
            yield node.value
            node = node.next
    def __len__(self):
        return self.size
    def reverse(self):
        prev = None
        node = self.head
        while node:
            node.next, prev, node = prev, node, node.next
        self.head = prev
ll = LinkedList()
for i in range(5):
    ll.push(i)
print(list(ll), len(ll))
ll.reverse()
print(list(ll))
)py", LR"py([4, 3, 2, 1, 0] 5
[0, 1, 2, 3, 4]
)py" },

	{ L"dict_of_lists", LR"py(
groups = {}
for word in ["apple", "avocado", "banana", "blueberry", "cherry"]:
    groups.setdefault(word[0], []).append(word)
print(groups)
inverted = {v: k for k, vs in groups.items() for v in vs}
print(inverted["banana"], len(inverted))
nested = {"a": {"b": {"c": 42}}}
print(nested["a"]["b"]["c"], list(nested["a"].keys()))
)py", LR"py({'a': ['apple', 'avocado'], 'b': ['banana', 'blueberry'], 'c': ['cherry']}
b 5
42 ['b']
)py" },

	{ L"stack_queue", LR"py(
stack = []
for c in "([]{})":
    if c in "([{":
        stack.append(c)
    else:
        top = stack.pop()
        assert "([{".index(top) == ")]}".index(c)
print("balanced", stack == [])
queue = [1, 2, 3]
queue.append(4)
first = queue.pop(0)
print(first, queue)
)py", LR"py(balanced True
1 [2, 3, 4]
)py" },

	{ L"matrix", LR"py(
def mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(len(b))) for j in range(len(b[0]))] for i in range(len(a))]
m = [[1, 2], [3, 4]]
print(mul(m, m), mul(mul(m, m), m))
identity = [[1 if i == j else 0 for j in range(3)] for i in range(3)]
print(identity)
)py", LR"py([[7, 10], [15, 22]] [[37, 54], [81, 118]]
[[1, 0, 0], [0, 1, 0], [0, 0, 1]]
)py" },

	{ L"string_building", LR"py(
parts = []
for i in range(5):
    parts.append(str(i) * i)
print(",".join(parts))
s = ""
for i in range(300):
    s += "x"
print(len(s), s[:3], s.count("x"))
table = "\n".join(f"{i:2d} | {i * i:3d}" for i in range(1, 4))
print(table)
)py", LR"py(,1,22,333,4444
300 xxx 300
 1 |   1
 2 |   4
 3 |   9
)py" },

	{ L"hex_dump", LR"py(
data = bytes(range(0x41, 0x51))
for offset in range(0, len(data), 8):
    chunk = data[offset:offset + 8]
    hexes = " ".join(f"{b:02x}" for b in chunk)
    text = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
    print(f"{offset:08x}  {hexes:<23}  {text}")
)py", LR"py(00000000  41 42 43 44 45 46 47 48  ABCDEFGH
00000008  49 4a 4b 4c 4d 4e 4f 50  IJKLMNOP
)py" },

	{ L"lambda_misc", LR"py(
compose = lambda f, g: lambda x: f(g(x))
inc = lambda x: x + 1
dbl = lambda x: x * 2
print(compose(inc, dbl)(5), compose(dbl, inc)(5), (lambda *a, **k: (a, k))(1, b=2))
ops = {"+": lambda a, b: a + b, "-": lambda a, b: a - b}
print(ops["+"](2, 3), ops["-"](2, 3), sorted([3, 1, 2], key=lambda v: -v))
)py", LR"py(11 12 ((1,), {'b': 2})
5 -1 [3, 2, 1]
)py" },

	{ L"pass_and_ellipsis", LR"py(
def todo():
    ...
class Empty:
    pass
if True:
    pass
print(todo(), type(Empty()).__name__)
)py", LR"py(None Empty
)py" },

	{ L"semicolons_inline", LR"py(
a = 1; b = 2; print(a + b)
if a: print("inline if")
for i in range(2): print("inline for", i)
while a < 3: a += 1
print(a)
)py", LR"py(3
inline if
inline for 0
inline for 1
3
)py" },

	{ L"annotations", LR"py(
def typed(a: int, b: str = "x") -> str:
    return b * a
count: int = 3
label: str
print(typed(count), typed(2, "ab"))
)py", LR"py(xxx abab
)py" },

	{ L"chained_assignment", LR"py(
a = b = c = []
a.append(1)
print(a, b, c, a is c)
x = y = 5
x += 1
print(x, y)
d = {}
d["k"] = d2 = {}
d2["inner"] = True
print(d)
)py", LR"py([1] [1] [1] True
6 5
{'k': {'inner': True}}
)py" },

	{ L"augmented_targets", LR"py(
class Box:
    def __init__(self):
        self.n = 1
b = Box()
b.n += 4
b.n *= 2
items = [1, 2, 3]
items[1] += 10
items[-1] **= 2
d = {"a": 1}
d["a"] -= 5
d["a"] //= 2
print(b.n, items, d)
)py", LR"py(10 [1, 12, 9] {'a': -2}
)py" },

	{ L"repr_containers", LR"py(
print([1, "a", None, True, 2.5, (1,), [], {}, {"k": [1]}])
print((), (1, 2), [[]], {1: {2: 3}}, ["it's"], [b"x"])
l = [1]
l.append(l)
print(l)
)py", LR"py([1, 'a', None, True, 2.5, (1,), [], {}, {'k': [1]}]
() (1, 2) [[]] {1: {2: 3}} ["it's"] [b'x']
[1, [...]]
)py" },

	{ L"print_options", LR"py(
print("a", "b", sep="-")
print("no newline", end="")
print(" continued")
print(1, 2, 3, sep="")
print()
print("x", end="!\n")
)py", LR"py(a-b
no newline continued
123

x!
)py" },

	{ L"generator_cleanup_loop", LR"py(
def numbers():
    n = 0
    while True:
        yield n
        n += 1
total = 0
for value in numbers():
    if value > 100:
        break
    total += value
print(total)
gens = [numbers() for _ in range(3)]
print([next(g) for g in gens], [next(g) for g in gens])
)py", LR"py(5050
[0, 0, 0] [1, 1, 1]
)py" },

	{ L"scope_class_body", LR"py(
class Config:
    base = 10
    doubled = base * 2
    names = [n for n in ("a", "b")]
    def get(self):
        return self.doubled
print(Config.doubled, Config().get(), Config.names)
)py", LR"py(20 20 ['a', 'b']
)py" },

	{ L"is_and_identity", LR"py(
a = [1]
b = a
c = [1]
print(a is b, a is c, a == c, None is None, id(a) == id(b))
)py", LR"py(True False True True True
)py" },

	{ L"syntax_error", LR"py(
def broken(:
    pass
)py", LR"py(~error line 2: SyntaxError
)py" },

	{ L"indentation_error", LR"py(
if True:
print("x")
)py", LR"py(~error line 3: IndentationError
)py" },

	{ L"type_errors", LR"py(
try:
    len(5)
except TypeError as e:
    print(e)
try:
    5()
except TypeError as e:
    print(e)
try:
    [1, 2][1.5]
except TypeError as e:
    print("bad index")
try:
    hash([])
except TypeError as e:
    print(e)
try:
    sorted([1, "a"])
except TypeError:
    print("unorderable")
)py", LR"py(object of type 'int' has no len()
'int' object is not callable
bad index
unhashable type: 'list'
unorderable
)py" },

	{ L"exception_in_generator", LR"py(
def bad():
    yield 1
    raise ValueError("inside")
g = bad()
print(next(g))
try:
    next(g)
except ValueError as e:
    print("caught", e)
print(next(g, "finished"))
)py", LR"py(1
caught inside
finished
)py" },

	{ L"nested_try", LR"py(
def classify(x):
    try:
        try:
            return 10 // x
        except ZeroDivisionError:
            return "zero"
        finally:
            print("inner finally", x)
    except TypeError:
        return "type"
    finally:
        print("outer finally", x)
print(classify(2))
print(classify(0))
print(classify("s"))
)py", LR"py(inner finally 2
outer finally 2
5
inner finally 0
outer finally 0
zero
inner finally s
outer finally s
type
)py" },

	{ L"loop_with_finally_break", LR"py(
for i in range(5):
    try:
        if i == 2:
            break
    finally:
        print("f", i)
print("after", i)
)py", LR"py(f 0
f 1
f 2
after 2
)py" },

	{ L"numbers_misc", LR"py(
print(10 ** -2, 0 ** 0, (-2) ** 3, (-8) // 3, 2 ** 62 * 4, -(-9223372036854775808), abs(-9223372036854775808))
print(int("123456789012345678901234567890") * 2, 10 ** 25 // 10 ** 5, (10 ** 25) % 997, str(-(10 ** 20)))
print(17 // -5, 17 % -5, -17 // -5, -17 % -5, (2 ** 70) // -3, (2 ** 70) % -3)
)py", LR"py(0.01 1 -8 -3 18446744073709551616 9223372036854775808 9223372036854775808
246913578024691357802469135780 100000000000000000000 805 -100000000000000000000
-4 -3 3 -2 -393530540239137101142 -2
)py" },

	{ L"jit_overflow_loop", LR"py(
def grow(n):
    x = 1
    total = 0
    for i in range(n):
        x = x * 3
        total += i
    return x, total
print(grow(5))
print(grow(50))
def wrap(n):
    v = 9223372036854775800
    for _ in range(n):
        v += 3
    return v, v - 9223372036854775807
print(wrap(5))
)py", LR"py((243, 10)
(717897987691852588770249, 1225)
(9223372036854775815, 8)
)py" },

	{ L"jit_exceptions", LR"py(
def divide(a, b):
    return a // b
def caller():
    out = []
    for b in [2, 1, 0, 5]:
        try:
            out.append(divide(10, b))
        except ZeroDivisionError as e:
            out.append(str(e))
    return out
print(caller())
def inner_raise(n):
    if n > 2:
        raise ValueError("too big: %d" % n)
    return n
def outer(k):
    try:
        return sum(inner_raise(i) for i in range(k))
    except ValueError as e:
        return "caught " + str(e)
print(outer(3), outer(5))
def pick(flag):
    if flag:
        y = 1
    return y
print(pick(True))
try:
    pick(False)
except UnboundLocalError:
    print("unbound")
)py", LR"py([5, 10, 'division by zero', 2]
3 caught too big: 3
1
unbound
)py" },

	{ L"jit_recursion", LR"py(
def fib(n):
    if n < 2:
        return n
    return fib(n - 1) + fib(n - 2)
print(fib(22), [fib(i) for i in range(10)])
def count_down(n):
    while n > 0:
        n -= 1
    return n
print(count_down(1000), -fib(10) % 7, 7 // -2)
)py", LR"py(17711 [0, 1, 1, 2, 3, 5, 8, 13, 21, 34]
0 1 -4
)py" },

	{ L"jit_loops", LR"py(
def loops():
    out = []
    for i in range(10):
        if i % 2 == 0:
            continue
        if i > 7:
            break
        out.append(i)
    else:
        out.append("no")
    for j in range(3):
        pass
    else:
        out.append("else")
    k = 0
    while k < 5:
        k += 2
    for a, b in [(1, 2), (3, 4)]:
        out.append(a * b)
    for c in "xy":
        out.append(c)
    for d in range(10, 0, -3):
        out.append(d)
    return out, k, j, i
print(loops())
def nested(n):
    count = 0
    for x in range(n):
        for y in range(n):
            if x == y:
                continue
            if y > x:
                break
            count += 1
    return count
print(nested(6), nested(0))
)py", LR"py(([1, 3, 5, 7, 'else', 2, 12, 'x', 'y', 10, 7, 4, 1], 6, 2, 9)
15 0
)py" },

	{ L"jit_semantics", LR"py(
def ops(a, b):
    return a + b, a - b, a * b, a // b, a % b, a & b, a | b, a ^ b, -a, a < b, a == b
print(ops(7, -2))
print(ops(-7, 2))
print(ops(2 ** 62, 2 ** 62))
print(ops(True, 3))
def outer():
    x = 1
    def bump():
        nonlocal x
        x = 100
        return 0
    return x + bump(), x
print(outer())
def strings(s):
    t = s + "!"
    t += s
    return t * 2, t[1:3], len(t)
print(strings("ab"))
def accumulate(items):
    acc = []
    acc += items
    acc += [len(acc)]
    return acc
print(accumulate([1, 2]))
def conditions(v):
    r = []
    if v and v > 1 or not v:
        r.append("a")
    if not (v < 0):
        r.append("b")
    if v == 2 and v != 3:
        r.append("c")
    if None or "":
        r.append("never")
    return r
print(conditions(2), conditions(0), conditions(-1))
)py", LR"py((5, 9, -14, -4, -1, 6, -1, -7, -7, False, False)
(-5, -9, -14, -4, 1, 0, -5, -5, 7, True, False)
(9223372036854775808, 0, 21267647932558653966460912964485513216, 1, 0, 4611686018427387904, 4611686018427387904, 0, -4611686018427387904, False, True)
(4, -2, 3, 0, 1, 1, 3, 2, -1, True, False)
(1, 100)
('ab!abab!ab', 'b!', 5)
[1, 2, 2]
['a', 'b', 'c'] ['a', 'b'] []
)py" },

};

const int32_t python::test_case_count = sizeof ( test_cases ) / sizeof ( test_cases [ 0 ] );

python::test_host::test_host ( ) {

	const uint8_t prologue [ ] = { 0x55, 0x48, 0x89, 0xE5, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x03, 0x00, 0x00, 0x00, 0xC9, 0xC3, 0x90 };

	for ( uint8_t byte : prologue )
		image.push ( byte );

	for ( int32_t i = 16; i < 128; i++ )
		image.push ( static_cast < uint8_t > ( i ) );

}

void python::test_host::print ( const wchar_t* text, int32_t length ) {

	for ( int32_t i = 0; i < length; i++ )
		output.push ( text [ i ] );

}

bool python::test_host::disassemble ( uint64_t address, int32_t count, base::list < wchar_t >& out ) {

	const wchar_t* lines [ ] = { L"push rbp", L"mov rbp, rsp", L"sub rsp, 0x20", L"call 0x140001010" };

	for ( int32_t i = 0; i < count; i++ ) {

		base::list < wchar_t > digits;
		uint64_t where = address + static_cast < uint64_t > ( i );

		do {

			digits.push ( L"0123456789abcdef" [ where & 0xF ] );
			where >>= 4;

		} while ( where );

		for ( int32_t k = digits.count ( ) - 1; k >= 0; k-- )
			out.push ( digits [ static_cast < size_t > ( k ) ] );

		append_text ( out, L"  " );
		append_text ( out, lines [ i % 4 ] );
		out.push ( L'\n' );

	}

	return true;

}

bool python::test_host::functions ( base::list < uint64_t >& out ) {

	out.push ( 0x140001000ull );
	out.push ( 0x140001010ull );
	out.push ( 0x140001040ull );

	return true;

}

bool python::test_host::name ( uint64_t address, base::list < wchar_t >& out ) {

	for ( const test_name& known : names ) {

		if ( known.address == address ) {

			append_text ( out, known.text.data ( ), known.text.count ( ) );

			return true;

		}

	}

	if ( address == 0x140001000ull ) {

		append_text ( out, L"start" );

		return true;

	}

	if ( address == 0x140001010ull || address == 0x140001040ull ) {

		append_text ( out, address == 0x140001010ull ? L"fn_140001010" : L"fn_140001040" );

		return true;

	}

	return false;

}

bool python::test_host::decompile ( uint64_t address, base::list < wchar_t >& out ) {

	base::list < wchar_t > label;

	if ( !name ( address, label ) ) {

		last_failure = L"no function at that address";

		return false;

	}

	append_text ( out, L"int " );
	append_text ( out, label.data ( ), label.count ( ) );
	append_text ( out, L" ( void ) {\n\treturn 0;\n}" );

	return true;

}

bool python::test_host::set_name ( uint64_t address, const wchar_t* text ) {

	test_name& made = names.emplace ( );

	made.address = address;
	append_text ( made.text, text );

	return true;

}

bool python::test_host::read_bytes ( uint64_t address, int32_t size, base::list < uint8_t >& out ) {

	if ( address < image_start || address + static_cast < uint64_t > ( size ) > image_start + static_cast < uint64_t > ( image.count ( ) ) )
		return false;

	for ( int32_t i = 0; i < size; i++ )
		out.push ( image [ static_cast < size_t > ( address - image_start + static_cast < uint64_t > ( i ) ) ] );

	return true;

}

bool python::test_host::refs_to ( uint64_t address, base::list < uint64_t >& out ) {

	if ( address == 0x140001010ull )
		out.push ( 0x140001008ull );

	return true;

}

bool python::test_host::refs_from ( uint64_t address, base::list < uint64_t >& out ) {

	if ( address == 0x140001008ull )
		out.push ( 0x140001010ull );

	return true;

}

bool python::test_host::here ( uint64_t& out ) {

	out = 0x140001000ull;

	return true;

}

bool python::test_host::call ( interpreter& owner, const wchar_t* text, const value* args, int32_t count, value& result, bool& known ) {

	known = true;

	if ( base::same_text ( text, L"image_base" ) ) {

		result = owner.make_unsigned ( 0x140000000ull );

		return true;

	}

	if ( base::same_text ( text, L"entry" ) ) {

		result = owner.make_unsigned ( 0x140001000ull );

		return true;

	}

	known = false;

	return false;

}

const wchar_t* python::test_host::failure ( ) {

	const wchar_t* reason = last_failure;

	last_failure = nullptr;

	return reason;

}

bool python::run_case ( const wchar_t* source, base::list < wchar_t >& output, int64_t step_limit, int64_t* objects_left, mode which ) {

	test_host machine;
	interpreter engine;

	engine.step_limit = step_limit;
	engine.compile_threshold = 1;
	engine.select_mode ( which );

	bool ok = engine.load ( source ) && engine.run ( machine );

	output = machine.output;

	if ( !ok ) {

		append_text ( output, L"error line " );
		append_integer ( output, engine.error.line );
		append_text ( output, L": " );
		append_text ( output, engine.error.message );
		output.push ( L'\n' );

	}

	if ( objects_left )
		*objects_left = engine.memory.count;

	return ok;

}

const wchar_t* python::mode_name ( mode which ) {

	return which == mode::JIT ? L"jit" : L"interpret";

}

int32_t python::self_test ( wchar_t* report, int32_t room ) {

	base::list < wchar_t > text;
	int32_t failures = 0;
	const mode modes [ 2 ] = { mode::INTERPRET, mode::JIT };

	for ( mode which : modes )
		failures += run_suite ( which, text );

	text.push ( 0 );

	if ( report && room > 0 )
		base::copy_text ( text.data ( ), report, room );

	return failures;

}

int32_t python::self_test ( wchar_t* report, int32_t room, mode which ) {

	base::list < wchar_t > text;
	int32_t failures = run_suite ( which, text );

	text.push ( 0 );

	if ( report && room > 0 )
		base::copy_text ( text.data ( ), report, room );

	return failures;

}

int32_t python::run_suite ( mode which, base::list < wchar_t >& text ) {

	int32_t passed = 0;
	int32_t total = 0;

	auto failure = [ & ] ( const wchar_t* name, const base::list < wchar_t >& got, const wchar_t* expected ) {

		append_text ( text, L"FAIL [" );
		append_text ( text, mode_name ( which ) );
		append_text ( text, L"] " );
		append_text ( text, name );
		append_text ( text, L"\n--- got\n" );
		append_text ( text, got.data ( ), got.count ( ) );
		append_text ( text, L"--- expected\n" );
		append_text ( text, expected );

	};

	for ( int32_t i = 0; i < test_case_count; i++ ) {

		const test_case& item = test_cases [ i ];
		base::list < wchar_t > output;

		total++;
		run_case ( item.source, output, 50000000, nullptr, which );

		bool prefix = item.expected [ 0 ] == L'~';
		const wchar_t* expected = prefix ? item.expected + 1 : item.expected;
		int32_t length = base::text_length ( expected );
		bool same = prefix ? output.count ( ) >= length - 1 : output.count ( ) == length;

		for ( int32_t k = 0; same && k < ( prefix ? length - 1 : length ); k++ )
			same = output [ static_cast < size_t > ( k ) ] == expected [ k ];

		if ( same )
			passed++;
		else
			failure ( item.name, output, item.expected );

	}

	{

		base::list < wchar_t > output;
		int64_t left = 0;

		total++;
		run_case ( L"for i in range(30000):\n    a = []\n    a.append(a)\n    d = {'self': None}\n    d['self'] = d\nprint('cycles')\n", output, 50000000, &left, which );

		bool same = output.count ( ) == 7 && base::starts_with ( output.data ( ), output.count ( ), L"cycles\n" ) && left < 2000;

		if ( same )
			passed++;
		else
			failure ( L"cycle_collection", output, L"cycles\n (and few objects left)\n" );

	}

	{

		base::list < wchar_t > output;

		total++;
		run_case ( L"while True:\n    pass\n", output, 100000, nullptr, which );

		const wchar_t* wanted = L"error line 2: RuntimeError: the script ran past its step limit\n";

		bool same = output.count ( ) == base::text_length ( wanted ) && base::starts_with ( output.data ( ), output.count ( ), wanted );

		if ( same )
			passed++;
		else
			failure ( L"step_limit", output, wanted );

	}

	{

		base::list < wchar_t > output;

		total++;
		run_case ( L"def spin():\n    x = 0\n    while True:\n        x += 1\nprint('start')\nspin()\n", output, 100000, nullptr, which );

		const wchar_t* wanted = L"start\nerror line 4: RuntimeError: the script ran past its step limit\n";

		bool same = output.count ( ) == base::text_length ( wanted ) && base::starts_with ( output.data ( ), output.count ( ), wanted );

		if ( same )
			passed++;
		else
			failure ( L"step_limit_in_function", output, wanted );

	}

	{

		test_host machine;
		interpreter engine;

		total++;
		engine.select_mode ( which );

		bool ok = engine.load ( L"def f(n):\n    return n * 2\ndef g():\n    yield 1\nprint(sum(f(i) for i in range(10)), list(g()))\n" ) && engine.run ( machine );
		bool same = ok && engine.current_mode ( ) == which && machine.output.count ( ) == 7 && base::starts_with ( machine.output.data ( ), machine.output.count ( ), L"90 [1]\n" );

#if defined ( __x86_64__ ) || defined ( _M_X64 )

		bool compiled = engine.code.functions [ 0 ].compiled != nullptr;

		same = same && compiled == ( which != mode::INTERPRET ) && engine.code.functions [ 1 ].compiled == nullptr;

#endif

		if ( same )
			passed++;
		else
			failure ( L"mode_engaged", machine.output, L"90 [1]\n (f compiled outside interpret mode, generator never)\n" );

	}

	{

		test_host machine;
		interpreter engine;
		const wchar_t* wanted = L"([-4, -10, 'z', 10], [0, 1, 4], 5)\n";

		total++;
		engine.select_mode ( which );

		bool ok = engine.load ( L"def mixed(n):\n    out = []\n    for i in range(n):\n        try:\n            if i == 1:\n                continue\n            if i == 5:\n                break\n            out.append(10 // (i - 3))\n        except ZeroDivisionError:\n            out.append('z')\n    sq = [x * x for x in range(3)]\n    def inner(k):\n        return k + len(out)\n    return out, sq, inner(1)\nprint(mixed(8))\n" ) && engine.run ( machine );
		bool same = ok && machine.output.count ( ) == base::text_length ( wanted ) && base::starts_with ( machine.output.data ( ), machine.output.count ( ), wanted );

#if defined ( __x86_64__ ) || defined ( _M_X64 )

		same = same && ( engine.code.functions [ 0 ].compiled != nullptr ) == ( which != mode::INTERPRET );

#endif

		if ( same )
			passed++;
		else
			failure ( L"construct_fallback", machine.output, L"([-4, -10, 'z', 10], [0, 1, 4], 5)\n (mixed compiled, try and nested def handed to the interpreter)\n" );

	}

	append_text ( text, mode_name ( which ) );
	append_text ( text, L": " );
	append_integer ( text, passed );
	text.push ( L'/' );
	append_integer ( text, total );
	append_text ( text, L" python tests passed\n" );

	return total - passed;

}