#include "idc/tests/tests.h"
#include "idc/engine/engine.h"
#include "idc/convert/convert.h"
#include "base/strings/strings.h"

const idc::test_case idc::test_cases [ ] = {

	{ L"arithmetic",
		L"static main() {\n"
		L"  msg(\"%d %d %d\\n\", 7/2, -7/2, -7%2);\n"
		L"  msg(\"%d %d\\n\", 1 << 63, -8 >> 1);\n"
		L"  msg(\"%d\\n\", 0x100000000 * 0x100000000);\n"
		L"  msg(\"%x %X %o\\n\", 255, 255, 8);\n"
		L"  msg(\"%d %d %d\\n\", !0, ~0, -(-3));\n"
		L"  msg(\"%d %d\\n\", 0x10 && 0, 0 || 5);\n"
		L"  msg(\"%d\\n\", 5 > 3 ? 10 : 20);\n"
		L"  msg(\"%d %d\\n\", 'AB', 0b101);\n"
		L"  msg(\"%d %d\\n\", 07, 0xFFFFFFFFFFFFFFFF > 0);\n"
		L"}\n",
		L"3 -3 -1\n-9223372036854775808 -4\n0\nff FF 10\n1 -1 3\n0 1\n10\n16706 5\n7 0\n", 0 },

	{ L"strings",
		L"static main() {\n"
		L"  auto s = \"hello\";\n"
		L"  msg(\"[%s][%s][%s][%s][%s]\\n\", s[1:3], s[1], s[-1], s[2:], s[:2]);\n"
		L"  s[1:3] = \"EL\";\n"
		L"  msg(\"[%s]\\n\", s);\n"
		L"  msg(\"%d %d %d\\n\", strlen(\"abc\"), strstr(\"hello\", \"ll\"), strstr(\"abc\", \"\"));\n"
		L"  msg(\"[%s][%s]\\n\", substr(\"hello\", 2, -1), substr(\"hello\", 3, 100));\n"
		L"  msg(\"%s|%s\\n\", toupper(\"aB\"), tolower(\"aB\"));\n"
		L"  msg(\"%d %d %d\\n\", atol(\"12\"), xtol(\"ff\"), atol(\"0x10\"));\n"
		L"  msg(\"%d [%s]\\n\", ord(\"A\"), trim(\"a b  \"));\n"
		L"  msg(\"%s %s %s\\n\", ltoa(255, 16), ltoa(10, 2), ltoa(-5, 10));\n"
		L"  msg(\"[%s] %d [%s]\\n\", \"a\" + 65, 65 + \"a\", \"a\" + 1.5);\n"
		L"  msg(\"%d %d %d\\n\", \"10\" * 2, \" 0x10\" * 1, \"12abc\" * 2);\n"
		L"  msg(\"[%s]\\n\", sprintf(\"%5s|%-5s|%.2s\", \"ab\", \"ab\", \"abcdef\"));\n"
		L"  msg(\"[%s]\\n\", sprintf(\"%#x %+d %x %05d\", 255, 5, -1, -3));\n"
		L"  msg(\"%s %s\\n\", \"con\" \"cat\", form(\"%d-%s\", 5, \"x\"));\n"
		L"  msg(\"%d %d %d %d\\n\", \"abc\" == \"abc\", \"abc\" < \"abd\", \"5\" == 5, \"abc\" == 0);\n"
		L"  msg(\"[%s][%s][%s]\\n\", s[9], s[-9:2], s[3:1]);\n"
		L"}\n",
		L"[el][e][o][llo][he]\n[hELlo]\n3 2 -1\n[llo][lo]\nAB|ab\n12 255 0\n65 [a b  ]\nFF 1010 18446744073709551611\n[aA] 65 [a1.5]\n20 16 24\n[   ab|ab   |ab]\n[0xff +5 ffffffffffffffff -0003]\nconcat 5-x\n1 1 1 0\n[][hE][]\n", 0 },

	{ L"floats",
		L"static main() {\n"
		L"  msg(\"%s|%s|%s|%s|%s\\n\", 1.5 + 1, 10 / 4.0, 0.1, 100.0, -0.5);\n"
		L"  msg(\"%d %d %d\\n\", 1.9, 3 == 3.0, 1.5 > 1);\n"
		L"  msg(\"%s %d %s\\n\", float(3), long(3.9), 123456789.0);\n"
		L"  msg(\"%f|%5.1f|%g\\n\", 2.25, 2.0, 1e-5);\n"
		L"}\n",
		L"2.5|2.5|1.0e-1|1.0e2|-5.0e-1\n1 1 1\n3.0 3 1.23456789e8\n2.25|  2.0|1.0e-5\n", 0 },

	{ L"float_text",
		L"static main() {\n"
		L"  auto k, y;\n"
		L"  msg(\"%s|%s|%s|%s|%s|%s\\n\", 1.0, 2.0, 10.0, 0.5, 1e-5, 123456789.0);\n"
		L"  msg(\"%s|%s|%s|%s\\n\", 1e25, 1e26, 1e24, 1e23);\n"
		L"  msg(\"%s|%s|%s\\n\", 1e300 * 1e300, 1e-300 * 1e-300, 1e4000);\n"
		L"  msg(\"%s|%s|%s|%s\\n\", 0.0, -0.0, 0.0 * -1, -1.5);\n"
		L"  msg(\"%s|%s|%s\\n\", 0.1 + 0.2, 0.3, 1.0 / 7);\n"
		L"  msg(\"%s|%s|%s\\n\", 123456789012345678901234567890.0, 1.0e-10, 9.99999999999999999999999999);\n"
		L"  msg(\"%s|%s|%s\\n\", 0.125, 3.0e-1, 1.0 / 1024);\n"
		L"  msg(\"%s|%s\\n\", 18446744073709551616.0, 9223372036854775807.0);\n"
		L"  msg(\"%s|%s|%s\\n\", 1 / 3.0, 2.0 / 3, 1e4096);\n"
		L"  msg(\"%s|%s|%s\\n\", 1e-28, 1e-4096, 999999999999999999999999.0);\n"
		L"  msg(\"%s|%s|%s\\n\", 1e4930, 7e4000, 3e-4000);\n"
		L"  msg(\"%s|%s|%s\\n\", 1e112, 1e-352, 1234567890123456789012345.0);\n"
		L"  msg(\"[%s][%s][%s]\\n\", \"a\" + 1.5, \"x\" + 1e30, \"y\" + 2.0 / 3);\n"
		L"  y = 1.0;\n"
		L"  for (k = 1; k < 16383; k++) y = y / 2;\n"
		L"  msg(\"%s %s\\n\", y, y * 3 - y * 2);\n"
		L"  y = float(\"3.3621031431120935063e-4932\");\n"
		L"  msg(\"%s %s %s\\n\", y, y * 2, y * 1e10);\n"
		L"  print(1.5, -0.25);\n"
		L"}\n",
		L"1.0|2.0|1.0e1|5.0e-1|1.0e-5|1.23456789e8\n"
		L"1.0e25|1.0e26|1.0e24|1.0e23\n"
		L"1.0e600|9.99999999999999999999998e-601|1.0e4000\n"
		L"0.0|0.0|0.0|-1.5\n"
		L"3.0e-1|3.0e-1|1.42857142857142857142857e-1\n"
		L"1.23456789012345678901235e24|1.0e-10|1.0e1\n"
		L"1.25e-1|3.0e-1|9.765625e-4\n"
		L"1.8446744073709551616e19|9.223372036854775807e18\n"
		L"3.33333333333333333333333e-1|6.66666666666666666666667e-1|1.00000000000000000000001e4096\n"
		L"9.99999999999999999999999e-29|9.99999999999999999999999e-4097|9.99999999999999999999998e23\n"
		L"9.99999999999999999999998e4929|7.00000000000000000000001e4000|3.0e-4000\n"
		L"1.00000000000000000000001e112|9.99999999999999999999997e-353|1.23456789012345678901234e24\n"
		L"[a1.5][x1.0e30][y6.66666666666666666666667e-1]\n"
		L"3.36210314311209350626268e-4932 3.36210314311209350626268e-4932\n"
		L"3.36e-4932 6.7e-4932 3.36210314311209350630001e-4922\n"
		L"\"1.5\"\n\"-2.5e-1\"\n", 0 },

	{ L"float_format",
		L"static main() {\n"
		L"  msg(\"[%f][%e][%g][%.3f][%10.2f][%-8.1f][%E][%G]\\n\", 1.5, 1.5, 1.5, 1.5, 1.5, 1.5, 1.5, 1.5);\n"
		L"  msg(\"[%f][%e][%g][%.3f][%10.2f]\\n\", 2.0 / 3, 2.0 / 3, 2.0 / 3, 2.0 / 3, 2.0 / 3);\n"
		L"  msg(\"[%f][%d][%x][%5s][%f][%e]\\n\", 3, 3.7, 3.7, 2.5, \"2.5\", 1e300);\n"
		L"  msg(\"[%5f][%.0f][%.2f][%8f][%08.3f][%+f][%10f][%10e][%10.3e][%10.3g][%1.1f]\\n\", 2.0 / 3, 2.0 / 3, 2.0 / 3, 2.0 / 3, 2.0 / 3, 2.0 / 3, 2.0 / 3, 2.0 / 3, 2.0 / 3, 2.0 / 3, 2.0 / 3);\n"
		L"  msg(\"[%5f][%.0f][%.2f][%8f][%08.3f][%+f][%10f][%10e][%10.3e][%10.3g][%1.1f]\\n\", 123.456, 123.456, 123.456, 123.456, 123.456, 123.456, 123.456, 123.456, 123.456, 123.456, 123.456);\n"
		L"  msg(\"[%5f][%.0f][%.2f][%8f][%08.3f][%+f][%10f][%10e][%10.3e][%10.3g][%1.1f]\\n\", -2.5, -2.5, -2.5, -2.5, -2.5, -2.5, -2.5, -2.5, -2.5, -2.5, -2.5);\n"
		L"  msg(\"[%5f][%.0f][%.2f][%8f][%08.3f][%+f][%10f][%10e][%10.3e][%10.3g][%1.1f]\\n\", 1e20, 1e20, 1e20, 1e20, 1e20, 1e20, 1e20, 1e20, 1e20, 1e20, 1e20);\n"
		L"  msg(\"[%5f][%.0f][%.2f][%8f][%08.3f][%+f][%10f][%10e][%10.3e][%10.3g][%1.1f]\\n\", 1e-5, 1e-5, 1e-5, 1e-5, 1e-5, 1e-5, 1e-5, 1e-5, 1e-5, 1e-5, 1e-5);\n"
		L"  msg(\"[%5f][%.0f][%.2f][%8f][%08.3f][%+f][%10f][%10e][%10.3e][%10.3g][%1.1f]\\n\", 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);\n"
		L"  msg(\"[%5.2f][%5.2f][%5.2f][%3.0f][%3.0f][%6.2f][%5.1f][%5.3f]\\n\", 0.999, 9.999, 0.125, 2.5, 3.5, 2.675, 0.05, 1.0005);\n"
		L"  msg(\"[%10.2f][%10.2f][%10.2f][%12.4f][%5.1f]\\n\", 1e300, 1.0 / 3, -1.0 / 3, 1e10, 99.99);\n"
		L"  msg(\"[%f][%f][%f][%e][%g]\\n\", 1.0 / 3, 1e300, 1e-300, 123456789.0, 1.5e-7);\n"
		L"  msg(\"[%s][%10s][%-10s|][%.3s]\\n\", 2.0 / 3, 1.5, 1.5, 2.0 / 3);\n"
		L"  msg(\"[%c][%5d][%-5x|][%05d]\\n\", 65.7, 3.7, 255.9, -3.2);\n"
		L"  msg(\"[%10.2lf][%Lf][%lf][%*.*f][%-*f]\\n\", 1.5, 1.5, 1.5, 8, 3, 1.5, 6, 2.5);\n"
		L"  msg(\"[%10.f][%10.0f][%0.2f][%.20f][%30.20f]\\n\", 1.5, 1.5, 1.5, 2.0 / 3, 2.0 / 3);\n"
		L"  msg(\"[%3f][%4f][%1f][%2f]\\n\", 1.5, 2.0 / 3, 2.0 / 3, 1e20);\n"
		L"  msg(\"[%4.1f][%4.1f][%4.1f][%4.1f][%4.1f]\\n\", 1.5, 15.0, 0.15, 0.015, 150.0);\n"
		L"  msg(\"[%20.2f][%20.2f][%20.2f][%20.2f]\\n\", 1.5e15, 1.5e16, 1.5e-16, 1.5e-17);\n"
		L"  msg(\"[%1f][%1f][%30f][%30f]\\n\", 1.5e10, 1.5e-10, 1.5e11, 1.5e-11);\n"
		L"  msg(\"[%10f][%10f][%10f][%10f][%10f]\\n\", 1234567.0, 12345678.0, 0.000123, 1.0 / 3 * 100000, 1.0 / 3 / 1000);\n"
		L"  msg(\"[%10.3f][%10.3f][%10.3f]\\n\", 1234567.0, 1.0 / 3 * 100000, 1.0 / 3 / 1000);\n"
		L"  msg(\"[%-10.3f|][%+10.3f][% 10.3f][% f][%#10.3f][%#f]\\n\", 1.5, 1.5, 1.5, 1.5, 1.5, 1.5);\n"
		L"  msg(\"[%10f][%10.2f][%10.2f][%5.3f][%5.3f][%6.3f][%5.4f]\\n\", -1.5e10, -1.5e5, -1.5e-7, 1.0005, 1.5, 1.0005, 1.00005);\n"
		L"  msg(\"[%f][%s][%5.1f]\\n\", float(\"-\"), float(\"-\"), float(\"-\"));\n"
		L"  msg(\"a%db|\", 1e30);\n"
		L"  msg(\"[%s]\\n\", sprintf(\"a%xb\", -1e30));\n"
		L"}\n",
		L"[1.5][1.5][1.5][1.5][      1.50][1.5     ][1.5][1.5]\n"
		L"[6.666666666666667e-1][6.666666666666667e-1][6.666666666666667e-1][6.666666666666667e-1][      0.66]\n"
		L"[3.0][3][3][  2.5][2.5][1.0e300]\n"
		L"[0.6666666666666667][6.666666666666667e-1][6.666666666666667e-1][0.6666666666666667][0000.666][+6.666666666666667e-1][0.6666666666666667][0.6666666666666667][     0.666][     0.666][6.666666666666667e-1]\n"
		L"[123.456][1.23456e2][1.23456e2][ 123.456][0123.456][+1.23456e2][   123.456][   123.456][   123.456][   123.456][1.23456e2]\n"
		L"[ -2.5][-2.5][-2.5][    -2.5][-002.500][-2.5][      -2.5][      -2.5][    -2.500][    -2.500][-2.5]\n"
		L"[1.0e20][1.0e20][1.0e20][  1.0e20][1.000e20][+1.0e20][    1.0e20][    1.0e20][  1.000e20][  1.000e20][1.0e20]\n"
		L"[0.00001][1.0e-5][1.0e-5][ 0.00001][1.000e-5][+1.0e-5][   0.00001][   0.00001][     0.000][     0.000][1.0e-5]\n"
		L"[  0.0][0.0][0.0][     0.0][0000.000][+0.0][       0.0][       0.0][     0.000][     0.000][0.0]\n"
		L"[ 0.99][ 9.99][ 0.12][2.5][3.5][  2.67][  0.0][1.0005]\n"
		L"[  1.00e300][      0.33][     -0.33][   1.0000e10][ 99.9]\n"
		L"[3.333333333333333e-1][1.0e300][1.0e-300][1.23456789e8][1.5e-7]\n"
		L"[6.66666666666666666666667e-1][       1.5][1.5       |][6.6]\n"
		L"[A][    3][ff   |][-0003]\n"
		L"[      1.50][1.5][1.5][   1.500][2.5   ]\n"
		L"[       1.5][       1.5][1.5][6.666666666666667e-1][        0.66666666666666670000]\n"
		L"[1.5][0.6666666666666667][0.6666666666666667][1.0e20]\n"
		L"[ 1.5][1.5e1][ 0.1][1.5e-2][1.5e2]\n"
		L"[ 1500000000000000.00][             1.50e16][                0.00][            1.50e-17]\n"
		L"[1.5e10][1.5e-10][                150000000000.0][                0.000000000015]\n"
		L"[ 1234567.0][12345678.0][  0.000123][33333.33333333333][0.0003333333333333333]\n"
		L"[   1.234e6][ 33333.333][     0.000]\n"
		L"[1.500     |][    +1.500][     1.500][ 1.5][     1.500][1.5]\n"
		L"[-15000000000.0][-150000.00][  -1.50e-7][1.0005][  1.5][ 1.000][1.00005]\n"
		L"[-0.0][-0.0][ -0.0]\n"
		L"a[a]\n", 0 },

	{ L"float_rules",
		L"static t(x) { auto e; try { msg(\"%d \", long(x)); } catch (e) { msg(\"[%s] \", e.description); } }\n"
		L"static f(s) { msg(\"%s \", float(s)); }\n"
		L"static c(a, b) { msg(\"%d%d%d%d%d%d \", a == b, a != b, a < b, a > b, a <= b, a >= b); }\n"
		L"static op(a, b, o) {\n"
		L"  auto e, x;\n"
		L"  try {\n"
		L"    if (o == 0) x = a + b;\n"
		L"    if (o == 1) x = a - b;\n"
		L"    if (o == 2) x = a * b;\n"
		L"    if (o == 3) x = a / b;\n"
		L"    if (o == 4) x = a % b;\n"
		L"    if (o == 5) x = a & b;\n"
		L"    if (o == 6) x = ~a;\n"
		L"    if (o == 7) x = !a;\n"
		L"    if (o == 8) x = a && b;\n"
		L"    if (o == 9) x = a ? 1 : 2;\n"
		L"    if (o == 10) { if (a) x = 1; }\n"
		L"    msg(\"%s \", x);\n"
		L"  } catch (e) { msg(\"[%s] \", e.description); }\n"
		L"}\n"
		L"static main() {\n"
		L"  auto k, x, y, m, n;\n"
		L"  t(3.9); t(-3.9); t(0.5); t(-0.5); t(2147483648.0); t(-2147483649.0); t(9223372036854775807.0); t(9223372036854775808.0); t(-9223372036854775808.0); t(1e30);\n"
		L"  msg(\"\\n\");\n"
		L"  f(\"1.5\"); f(\" 1.5\"); f(\"abc\"); f(\"1e3\"); f(\"0x10\"); f(\"-2.5e-3x\"); f(\"  +7\"); f(\".5\"); f(\"5.\"); f(\"\"); f(\"-\"); f(\"1e\"); f(\"\\t2\");\n"
		L"  msg(\"\\n\");\n"
		L"  f(\"--1\"); f(\"+-1\"); f(\"1-2\"); f(\"1z\"); f(\"1x\"); f(\"1.2.3\"); f(\"-x\"); f(\"-e5\"); f(\"1e5000\"); f(\"-1e4940\"); f(\"-1e-4940\"); f(\"-0e5000\"); f(\"1e4932\");\n"
		L"  msg(\"\\n\");\n"
		L"  f(\"12345678901234567890123456e-5\"); f(\"0.1234567890123456789012345678\"); f(\"-1e4956\"); f(\"-1e4957\"); f(\"-0.001e4958\"); f(\"-100e4955\"); f(\"1e1.5\"); f(\"5e+-1\"); f(\"1.5z\"); f(\"1E+2\");\n"
		L"  msg(\"\\n\");\n"
		L"  msg(\"%s|%s|%s\\n\", float(-7), float(0x7fffffffffffffff), float(-9223372036854775807 - 1));\n"
		L"  n = float(\"-\");\n"
		L"  c(n, 0); c(n, 0.0); c(0, n); c(n, -1.0); c(n, n); c(n, -1e-10); c(1.5, 1); c(2.0, 2); c(-1e-30, 0);\n"
		L"  msg(\"%d %d %d\\n\", 1.5 == \"1.5\", \"1.5\" < 2.0, 0.1 + 0.2 == 0.3);\n"
		L"  msg(\"%s %s %s %s %s %s\\n\", n + n, n - 0.0, 0.0 - n, n * 1, -n, -(1.5 - 1.5));\n"
		L"  op(1.0, 0.0, 3); op(1, 0.0, 3); op(1.5, 0, 3); op(0.0, 0.0, 3); op(5.5, 2, 4); op(1.5, 1, 5); op(1.5, 0, 6); op(1.5, 0, 7); op(2.5, 0, 8); op(0.5, 0, 9); op(0.5, 0, 10);\n"
		L"  msg(\"\\n\");\n"
		L"  op(1.5, \"2\", 0); op(1.5, \"2\", 1); op(\"2\", 1.5, 2);\n"
		L"  x = 1.5; x++; y = 1.5; y--;\n"
		L"  msg(\"%s %s\\n\", x, y);\n"
		L"  y = 1.0;\n"
		L"  for (k = 1; k < 16384; k++) y = y * 2;\n"
		L"  m = 0.0 - y;\n"
		L"  op(y, 2, 2); op(m, 2, 2); op(y, -2, 2); op(y, y, 0); op(m, m, 0); op(m, y, 1); op(y, m, 1); op(y * 1.5, m, 1); op(y, -0.5, 3); op(m, 0.5, 3); op(y, y * 0.75, 0);\n"
		L"  msg(\"\\n\");\n"
		L"  x = 1.0;\n"
		L"  for (k = 1; k < 16383; k++) x = x / 2;\n"
		L"  op(x, 2, 3); op(x, 0.5, 2); op(x * 1.5, x, 1); op(x, 1e10, 3); op(1e-4900, 1e-100, 2); op(1.0, y * 2.0 + 0.0 + y, 3);\n"
		L"  msg(\"\\n\");\n"
		L"  msg(\"[%s] %d [%s] %d [%s] %d\\n\", trim(\"ab\\0\\0\"), strlen(trim(\"ab\\0\\0\")), trim(\"a\\0b\\0\"), strlen(trim(\"a\\0b\\0\")), trim(\"  x  \"), strlen(trim(\"  x  \")));\n"
		L"}\n",
		L"3 -3 0 0 2147483648 -2147483649 9223372036854775807 [Floating point value doesn't fit into 32bit long integer] [Floating point value doesn't fit into 32bit long integer] [Floating point value doesn't fit into 32bit long integer] \n"
		L"1.5 1.5 0.0 1.0e3 0.0 -2.5e-3 7.0 5.0e-1 5.0 0.0 -0.0 0.0 2.0 \n"
		L"-0.0 0.0 1.0 0.0 1.0 0.0 0.0 -0.0 0.0 -0.0 0.0 -0.0 1.0e4932 \n"
		L"1.23456789012345678901235e19 1.23456789012345678901235e-1 -0.0 0.0 -0.0 0.0 1.0e1 0.0 0.0 1.0e2 \n"
		L"-7.0|9.223372036854775807e18|-9.223372036854775808e18\n"
		L"011010 011010 010101 010101 100011 010101 010101 100011 011010 1 1 1\n"
		L"0.0 0.0 0.0 0.0 0.0 0.0\n"
		L"[Zero divide] [Zero divide] [Zero divide] [Zero divide] [IDC type conversion error] [IDC type conversion error] [IDC type conversion error] [IDC type conversion error] [IDC type conversion error] [IDC type conversion error] [IDC type conversion error] \n"
		L"3.5 -5.0e-1 3.0 2.5 5.0e-1\n"
		L"0.0 -0.0 0.0 0.0 0.0 [Floating point operation underflow/overflow] [Floating point operation underflow/overflow] 0.0 -0.0 0.0 1.04101505843757779445004e4932 \n"
		L"[Floating point operation underflow/overflow] [Floating point operation underflow/overflow] [Floating point operation underflow/overflow] [Floating point operation underflow/overflow] [Floating point operation underflow/overflow] [Floating point operation underflow/overflow] \n"
		L"[ab] 2 [a] 1 [  x  ] 5\n", 0 },

	{ L"classes",
		L"class Point {\n"
		L"  Point(x, y) { this.x = x; this.y = y; }\n"
		L"  sum() { return this.x + this.y; }\n"
		L"};\n"
		L"class P3 : Point {\n"
		L"  P3(x, y, z) : Point(x, y) { this.z = z; }\n"
		L"  sum() { return Point::sum(this) + this.z; }\n"
		L"};\n"
		L"class Lazy {\n"
		L"  __getattr__(name) { return \"computed \" + name; }\n"
		L"  __setattr__(name, v) { setattr(this, name, v * 2); }\n"
		L"};\n"
		L"static main() {\n"
		L"  auto p = Point(2, 3), o, k, l;\n"
		L"  msg(\"%d %d\\n\", p.sum(), p.x);\n"
		L"  p = P3(1, 2, 3);\n"
		L"  msg(\"%d %d\\n\", p.sum(), p.y);\n"
		L"  o = object();\n"
		L"  o.a = 5; o[0] = 7; o.b = \"bee\";\n"
		L"  msg(\"%d %d %d\\n\", hasattr(o, \"a\"), hasattr(o, \"zz\"), o[0]);\n"
		L"  setattr(o, \"c\", 9);\n"
		L"  delattr(o, \"a\");\n"
		L"  for (k = firstattr(o); k != 0; k = nextattr(o, k)) msg(\"%s \", k);\n"
		L"  msg(\"%s\\n\", getattr(o, \"b\"));\n"
		L"  o = {\"n\": 1, m: \"two\"};\n"
		L"  msg(\"%d %s\\n\", o.n, o.m);\n"
		L"  l = new Lazy();\n"
		L"  l.x = 5;\n"
		L"  msg(\"%d %s\\n\", l.x, l.y);\n"
		L"  o = [10, 20, 30, 40];\n"
		L"  k = o[1:3];\n"
		L"  msg(\"%d %d %d\\n\", hasattr(k, 0), k[1], k[2]);\n"
		L"  msg(\"%s %d\\n\", p, p == p);\n"
		L"}\n",
		L"5 2\n6 2\n1 0 7\n0 b c bee\n1 two\n10 computed y\n0 20 30\n<obj> 1\n", 0 },

	{ L"exceptions",
		L"static thrower(x) { throw x * 2; }\n"
		L"static main() {\n"
		L"  auto e, o;\n"
		L"  try { thrower(21); } catch (e) { msg(\"caught %d\\n\", e); }\n"
		L"  try { throw \"str\"; } catch (e) { msg(\"caught %s\\n\", e); }\n"
		L"  try { e = 1 / 0; } catch (e) { msg(\"[%s] %d %s\\n\", e.description, e.line, e.file); }\n"
		L"  o = object();\n"
		L"  try { e = o.zzz; } catch (e) { msg(\"[%s]\\n\", e.description); }\n"
		L"  try { e = nosuch(1); } catch (e) { msg(\"[%s]\\n\", e.description); }\n"
		L"  try { e = substr(); } catch (e) { msg(\"[%s]\\n\", e.description); }\n"
		L"  try { try { throw 1; } catch (e) { throw e + 1; } } catch (e) { msg(\"nested %d\\n\", e); }\n"
		L"  try { e = !\"x\"; } catch (e) { msg(\"[%s]\\n\", e.description); }\n"
		L"  try { e = 7.5 % 2; } catch (e) { msg(\"[%s]\\n\", e.description); }\n"
		L"}\n",
		L"caught 42\ncaught str\n[Zero divide] 6 test.idc\n[No such attribute: object.zzz]\n[The IDC function 'nosuch' is not supported in Plumb.]\n[Bad number of arguments for function 'substr']\nnested 2\n[IDC type conversion error]\n[IDC type conversion error]\n", 0 },

	{ L"loops",
		L"static main() {\n"
		L"  auto i = 0, total = 0;\n"
		L"  do { i++; } while (i < 5);\n"
		L"  msg(\"%d\\n\", i);\n"
		L"  for (i = 0; i < 10; i++) { if (i == 3) continue; if (i == 6) break; total = total + i; }\n"
		L"  msg(\"%d %d\\n\", i, total);\n"
		L"  i = 0; while (1) { i++; if (i > 100) break; }\n"
		L"  msg(\"%d\\n\", i);\n"
		L"  i = 1; i += 4; i -= 1; i *= 3; i <<= 1; i |= 1; i %= 7;\n"
		L"  msg(\"%d\\n\", i);\n"
		L"  for (i = 0, total = 10; i < 3; i++, total--) ;\n"
		L"  msg(\"%d %d %d %d\\n\", i, total, i++, ++i);\n"
		L"}\n",
		L"5\n6 12\n101\n4\n3 7 3 5\n", 0 },

	{ L"functions",
		L"static fact(n) { if (n <= 1) return 1; return n * fact(n - 1); }\n"
		L"static fib(n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }\n"
		L"static inc(v) { v = v + 1; }\n"
		L"static add(a, b = 10) { return a + b; }\n"
		L"extern counter;\n"
		L"static bump() { counter++; }\n"
		L"static main() {\n"
		L"  auto i = 5, r, f;\n"
		L"  msg(\"%d %d\\n\", fact(10), fib(20));\n"
		L"  inc(i); msg(\"%d\\n\", i);\n"
		L"  inc(&i); msg(\"%d\\n\", i);\n"
		L"  r = &i; r = 9; msg(\"%d\\n\", i);\n"
		L"  bump(); bump(); msg(\"%d\\n\", counter);\n"
		L"  f = fact; msg(\"%d %d %d\\n\", f(5), add(1), add(1, 2));\n"
		L"  msg(\"%d %d %d %d\\n\", value_is_string(\"a\"), value_is_long(1), value_is_float(1.5), value_is_func(f));\n"
		L"  msg(\"%s %s %s\\n\", typeof(1), typeof(\"a\"), typeof(object()));\n"
		L"}\n",
		L"3628800 6765\n5\n6\n9\n2\n120 11 3\n1 1 1 1\nlong string object\n", 0 },

	{ L"print",
		L"static main() { print(1, \"two\", 1.5); print(-1); }\n",
		L"          1.        1h           1o 0000000000000000000000000000000000000000000000000000000000000001b '........'\n\"two\"\n\"1.5\"\n"
		L"         -1. FFFFFFFFFFFFFFFFh 1777777777777777777777o 1111111111111111111111111111111111111111111111111111111111111111b '........'\n", 0 },

	{ L"preprocessor",
		L"#include <idc.idc>\n"
		L"#define TWO 2\n"
		L"#define SQUARE(x) ((x) * (x))\n"
		L"#ifdef __EA64__\n"
		L"#define BITS 64\n"
		L"#else\n"
		L"#define BITS 32\n"
		L"#endif\n"
		L"#if TWO > 1 && defined(SQUARE)\n"
		L"#define OK \"yes\"\n"
		L"#endif\n"
		L"/* a comment\n spanning lines */\n"
		L"static main() { msg(\"%d %d %d %s %d %d\\n\", TWO, SQUARE(TWO + 1), BITS, OK, BADADDR, is_code(FF_CODE | FF_IVL)); }\n",
		L"2 9 64 yes -1 1\n", 0 },

	{ L"undefined_variable",
		L"static main() { msg(\"%d\\n\", nope); }\n",
		L"error 1,29: Variable 'nope' is undefined.\n", 0 },

	{ L"missing_semicolon",
		L"static main() { auto x = 1 x = 2; }\n",
		L"error 1,28: Expected ';' after the declaration. Near 'x'.\n", 0 },

	{ L"uncaught",
		L"static main() { auto o = object(); msg(\"%d\", o.missing); }\n",
		L"error 1,48: No such attribute: object.missing\n", 0 },

	{ L"step_limit",
		L"static main() { auto e; try { while (1) { } } catch (e) { msg(\"caught\\n\"); } }\n",
		L"error 1,31: The script ran past its step limit.\n", 10000 },

	{ L"recursion_limit",
		L"static f(n) { return f(n + 1); }\nstatic main() { f(0); }\n",
		L"error 1,23: Too many nested calls: the limit is 200.\n", 0 },

	{ L"qexit",
		L"static main() { msg(\"a\\n\"); qexit(0); msg(\"b\\n\"); }\n",
		L"a\n", 0 },

	{ L"refused",
		L"static main() { exec_idc(\"x\"); }\n",
		L"error 1,25: 'exec_idc' runs code from outside the script, which isn't allowed in Plumb.\n", 0 },

	{ L"no_switch",
		L"static main() { switch (1) { } }\n",
		L"error 1,17: IDC has no switch statement. Use if/else instead. Near 'switch'.\n", 0 },

	{ L"no_file",
		L"static main() { msg(\"%x\\n\", get_wide_byte(0x1000)); }\n",
		L"error 1,42: No file is open.\n", 0 },

	{ L"native_loops",
		L"static main() {\n"
		L"  auto i; auto j; auto total = 0; auto odd = 0;\n"
		L"  for (i = 0; i < 100; i++) {\n"
		L"    if (i % 2) { odd++; continue; }\n"
		L"    total = total + i * 3 - (i >> 1);\n"
		L"    if (i > 90) break;\n"
		L"  }\n"
		L"  msg(\"%d %d %d\\n\", total, odd, i);\n"
		L"  auto x = 1; auto n = 0;\n"
		L"  while (x < 1000000) { x <<= 3; n += 2; }\n"
		L"  msg(\"%d %d\\n\", x, n);\n"
		L"  auto a = -5; auto b = 0;\n"
		L"  do { b = b ^ (a & 0xff); a = a + 1; } while (a != 3);\n"
		L"  msg(\"%d %d\\n\", a, b);\n"
		L"  auto s = 0;\n"
		L"  for (j = 0; j < 3; j++) { s = s + j; }\n"
		L"  s = \"x\";\n"
		L"  for (j = 0; j < 3; j++) { s = s + (65 + j); }\n"
		L"  msg(\"%s\\n\", s);\n"
		L"  auto t;\n"
		L"  t = !0 + -(-7) * 10 + (~0) * 100 + ((3 > 2) && (2 > 3)) * 1000 + ((1 < 0) || (5 >= 5)) * 10000;\n"
		L"  msg(\"%d\\n\", t);\n"
		L"}\n",
		L"5405 46 92\n2097152 14\n3 248\nxABC\n9971\n", 0 },

	{ L"native_step_limit",
		L"static main() { auto i = 0; while (1) { i = i + 1; } }\n",
		L"error 1,29: The script ran past its step limit.\n", 5000 },

	{ L"native_fallback_in_loops",
		L"static find(n) {\n"
		L"  auto i; auto e;\n"
		L"  for (i = 0; i < 10; i++) {\n"
		L"    try {\n"
		L"      if (i == 1) continue;\n"
		L"      if (i == n) return i * 10;\n"
		L"      if (i == 4) throw i;\n"
		L"    } catch (e) { msg(\"caught %d \", e); break; }\n"
		L"  }\n"
		L"  return -1;\n"
		L"}\n"
		L"static main() {\n"
		L"  auto i; auto e; auto total = 0;\n"
		L"  msg(\"%d %d %d\\n\", find(3), find(7), find(1));\n"
		L"  for (i = 0; i < 5; i++) {\n"
		L"    try { if (i == 2) continue; total = total + i; } catch (e) { }\n"
		L"    total = total + 100;\n"
		L"  }\n"
		L"  msg(\"%d\\n\", total);\n"
		L"}\n",
		L"caught 4 caught 4 30 -1 -1\n408\n", 0 },

};

const int32_t idc::test_case_count = sizeof ( idc::test_cases ) / sizeof ( idc::test_cases [ 0 ] );

void idc::test_host::print ( const wchar_t* text, int32_t length ) {

	append ( output, text, length );

}

void idc::run_case ( const test_case& item, base::list < wchar_t >& output, bool jit, int32_t* compiled ) {

	engine* machine = new engine ( );
	test_host terminal;

	machine->jit_enabled = jit;

	if ( item.step_limit )
		machine->step_limit = item.step_limit;

	bool ok = machine->load ( item.source, L"test.idc", terminal ) && machine->run ( terminal );

	output = terminal.output;

	if ( compiled ) {

		*compiled = 0;

		for ( native_entry entry : machine->natives )
			*compiled += entry ? 1 : 0;

	}

	if ( !ok ) {

		append ( output, L"error " );
		append_signed ( output, machine->error.line );
		output.push ( L',' );
		append_signed ( output, machine->error.column );
		append ( output, L": " );
		append ( output, machine->error.message );
		output.push ( L'\n' );

	}

	delete machine;

}

int32_t idc::self_test ( wchar_t* report, int32_t room ) {

	base::list < wchar_t > text;
	int32_t passed = 0;

	for ( int32_t i = 0; i < test_case_count * 2; i++ ) {

		const test_case& item = test_cases [ i / 2 ];
		bool jit = ( i & 1 ) != 0;
		base::list < wchar_t > output;

		run_case ( item, output, jit );

		int32_t length = base::text_length ( item.expected );
		bool same = output.count ( ) == length;

		for ( int32_t k = 0; same && k < length; k++ )
			same = output [ static_cast < size_t > ( k ) ] == item.expected [ k ];

		if ( same ) {

			passed++;

			continue;

		}

		append ( text, L"idc test " );
		append ( text, item.name );
		append ( text, jit ? L" (jit)" : L" (interpreted)" );
		append ( text, L" failed\n--- got\n" );
		append ( text, output.data ( ), output.count ( ) );
		append ( text, L"--- expected\n" );
		append ( text, item.expected );

	}

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		base::list < wchar_t > output;
		int32_t compiled = -1;
		int32_t wanted = 0;

#if defined ( _M_X64 ) || defined ( __x86_64__ )

		wanted = pass * 2;

#endif

		run_case ( test_cases [ test_case_count - 1 ], output, pass == 1, &compiled );

		if ( compiled == wanted ) {

			passed++;

			continue;

		}

		append ( text, L"idc test native_fallback_in_loops compiled " );
		append_signed ( text, compiled );
		append ( text, L" functions, wanted " );
		append_signed ( text, wanted );
		append ( text, L"\n" );

	}

	append_signed ( text, passed );
	text.push ( L'/' );
	append_signed ( text, test_case_count * 2 + 2 );
	append ( text, L" idc tests passed, interpreted and jit\n" );

	int32_t used = base::text_length ( report );

	for ( int32_t i = 0; i < text.count ( ) && used < room - 1; i++ )
		report [ used++ ] = text [ static_cast < size_t > ( i ) ];

	report [ used ] = 0;

	return test_case_count * 2 + 2 - passed;

}