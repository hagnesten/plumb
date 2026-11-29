#include "wasm/tests/tests.h"
#include "wasm/decoder/decoder.h"
#include "wasm/printer/printer.h"
#include "base/strings/strings.h"

const wasm::text_case wasm::text_cases [ ] = {
	{ { 0x20, 0x00 }, 2, L"local.get 0" },
	{ { 0x21, 0x83, 0x01 }, 3, L"local.set 131" },
	{ { 0x6A }, 1, L"i32.add" },
	{ { 0x41, 0x7F }, 2, L"i32.const -1" },
	{ { 0x41, 0x80, 0x01 }, 3, L"i32.const 128" },
	{ { 0x41, 0xFF, 0xFF, 0xFF, 0xFF, 0x07 }, 6, L"i32.const 2147483647" },
	{ { 0x42, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x7F }, 11, L"i64.const -9223372036854775808" },
	{ { 0x28, 0x02, 0x08 }, 3, L"i32.load offset=8" },
	{ { 0x28, 0x00, 0x00 }, 3, L"i32.load align=1" },
	{ { 0x2D, 0x00, 0x00 }, 3, L"i32.load8_u" },
	{ { 0x37, 0x03, 0x90, 0x03 }, 4, L"i64.store offset=400" },
	{ { 0x10, 0x05 }, 2, L"call 5" },
	{ { 0x11, 0x03, 0x00 }, 3, L"call_indirect (type 3)" },
	{ { 0x11, 0x03, 0x01 }, 3, L"call_indirect 1 (type 3)" },
	{ { 0x13, 0x02, 0x04 }, 3, L"return_call_indirect 4 (type 2)" },
	{ { 0x02, 0x40 }, 2, L"block" },
	{ { 0x03, 0x7F }, 2, L"loop (result i32)" },
	{ { 0x04, 0x05 }, 2, L"if (type 5)" },
	{ { 0x0E, 0x03, 0x00, 0x01, 0x02, 0x03 }, 6, L"br_table 0 1 2 3" },
	{ { 0x0C, 0x02 }, 2, L"br 2" },
	{ { 0x0D, 0x00 }, 2, L"br_if 0" },
	{ { 0x43, 0x00, 0x00, 0xC0, 0x3F }, 5, L"f32.const 0x1.8p+0 (;=1.5;)" },
	{ { 0x43, 0x00, 0x00, 0xC0, 0x7F }, 5, L"f32.const nan" },
	{ { 0x44, 0, 0, 0, 0, 0, 0, 0xF0, 0x7F }, 9, L"f64.const inf" },
	{ { 0x44, 0, 0, 0, 0, 0, 0, 0, 0x80 }, 9, L"f64.const -0x0p+0" },
	{ { 0x44, 0, 0, 0, 0, 0, 0, 0x24, 0x40 }, 9, L"f64.const 0x1.4p+3 (;=10;)" },
	{ { 0x3F, 0x00 }, 2, L"memory.size" },
	{ { 0xFC, 0x0A, 0x00, 0x00 }, 4, L"memory.copy" },
	{ { 0xFC, 0x08, 0x03, 0x00 }, 4, L"memory.init 3" },
	{ { 0xFC, 0x0C, 0x01, 0x00 }, 4, L"table.init 0 1" },
	{ { 0xFC, 0x08, 0x03, 0x02 }, 4, L"memory.init 2 3" },
	{ { 0xFC, 0x02 }, 2, L"i32.trunc_sat_f64_s" },
	{ { 0xFD, 0x0C, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF }, 18, L"v128.const i32x4 0x00000001 0x00000002 0x00000003 0xffffffff" },
	{ { 0xFD, 0x0D, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 }, 18, L"i8x16.shuffle 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15" },
	{ { 0xFD, 0x15, 0x03 }, 3, L"i8x16.extract_lane_s 3" },
	{ { 0xFD, 0x54, 0x00, 0x00, 0x01 }, 5, L"v128.load8_lane 1" },
	{ { 0xFD, 0x00, 0x04, 0x10 }, 4, L"v128.load offset=16" },
	{ { 0xFD, 0xAE, 0x01 }, 3, L"i32x4.add" },
	{ { 0xFD, 0x93, 0x02 }, 3, L"i32x4.relaxed_dot_i8x16_i7x16_add_s" },
	{ { 0xFE, 0x03, 0x00 }, 3, L"atomic.fence" },
	{ { 0xFE, 0x10, 0x02, 0x04 }, 4, L"i32.atomic.load offset=4" },
	{ { 0xFE, 0x48, 0x02, 0x00 }, 4, L"i32.atomic.rmw.cmpxchg" },
	{ { 0x1C, 0x01, 0x7F }, 3, L"select (result i32)" },
	{ { 0xD0, 0x70 }, 2, L"ref.null func" },
	{ { 0xD2, 0x07 }, 2, L"ref.func 7" },
	{ { 0x1F, 0x40, 0x02, 0x00, 0x01, 0x02, 0x02, 0x00 }, 8, L"try_table (catch 1 2) (catch_all 0)" },
	{ { 0xC4 }, 1, L"i64.extend32_s" },
	{ { 0xFB, 0x00, 0x02 }, 3, L"struct.new 2" },
	{ { 0xFB, 0x01, 0x02 }, 3, L"struct.new_default 2" },
	{ { 0xFB, 0x02, 0x00, 0x03 }, 4, L"struct.get 0 3" },
	{ { 0xFB, 0x03, 0x00, 0x01 }, 4, L"struct.get_s 0 1" },
	{ { 0xFB, 0x04, 0x00, 0x02 }, 4, L"struct.get_u 0 2" },
	{ { 0xFB, 0x05, 0x00, 0x00 }, 4, L"struct.set 0 0" },
	{ { 0xFB, 0x06, 0x01 }, 3, L"array.new 1" },
	{ { 0xFB, 0x07, 0x01 }, 3, L"array.new_default 1" },
	{ { 0xFB, 0x08, 0x01, 0x04 }, 4, L"array.new_fixed 1 4" },
	{ { 0xFB, 0x09, 0x01, 0x02 }, 4, L"array.new_data 1 2" },
	{ { 0xFB, 0x0A, 0x01, 0x03 }, 4, L"array.new_elem 1 3" },
	{ { 0xFB, 0x0B, 0x01 }, 3, L"array.get 1" },
	{ { 0xFB, 0x0C, 0x01 }, 3, L"array.get_s 1" },
	{ { 0xFB, 0x0D, 0x01 }, 3, L"array.get_u 1" },
	{ { 0xFB, 0x0E, 0x01 }, 3, L"array.set 1" },
	{ { 0xFB, 0x0F }, 2, L"array.len" },
	{ { 0xFB, 0x10, 0x01 }, 3, L"array.fill 1" },
	{ { 0xFB, 0x11, 0x01, 0x02 }, 4, L"array.copy 1 2" },
	{ { 0xFB, 0x12, 0x01, 0x00 }, 4, L"array.init_data 1 0" },
	{ { 0xFB, 0x13, 0x01, 0x00 }, 4, L"array.init_elem 1 0" },
	{ { 0xFB, 0x14, 0x6E }, 3, L"ref.test (ref any)" },
	{ { 0xFB, 0x15, 0x6D }, 3, L"ref.test eqref" },
	{ { 0xFB, 0x16, 0x03 }, 3, L"ref.cast (ref 3)" },
	{ { 0xFB, 0x17, 0x03 }, 3, L"ref.cast (ref null 3)" },
	{ { 0xFB, 0x17, 0x71 }, 3, L"ref.cast nullref" },
	{ { 0xFB, 0x18, 0x01, 0x00, 0x6E, 0x03 }, 6, L"br_on_cast 0 anyref (ref 3)" },
	{ { 0xFB, 0x19, 0x02, 0x01, 0x6E, 0x03 }, 6, L"br_on_cast_fail 1 (ref any) (ref null 3)" },
	{ { 0xFB, 0x18, 0x03, 0x02, 0x6D, 0x6C }, 6, L"br_on_cast 2 eqref i31ref" },
	{ { 0xFB, 0x1A }, 2, L"any.convert_extern" },
	{ { 0xFB, 0x1B }, 2, L"extern.convert_any" },
	{ { 0xFB, 0x1C }, 2, L"ref.i31" },
	{ { 0xFB, 0x1D }, 2, L"i31.get_s" },
	{ { 0xFB, 0x1E }, 2, L"i31.get_u" },
	{ { 0x14, 0x04 }, 2, L"call_ref 4" },
	{ { 0x15, 0x04 }, 2, L"return_call_ref 4" },
	{ { 0xD3 }, 1, L"ref.eq" },
	{ { 0xD4 }, 1, L"ref.as_non_null" },
	{ { 0xD5, 0x01 }, 2, L"br_on_null 1" },
	{ { 0xD6, 0x00 }, 2, L"br_on_non_null 0" },
	{ { 0xD0, 0x05 }, 2, L"ref.null 5" },
	{ { 0xD0, 0x6E }, 2, L"ref.null any" },
	{ { 0x02, 0x64, 0x05 }, 3, L"block (result (ref 5))" },
	{ { 0x03, 0x63, 0x6B }, 3, L"loop (result structref)" },
	{ { 0x04, 0x64, 0x6A }, 3, L"if (result (ref array))" },
	{ { 0x1C, 0x01, 0x63, 0x05 }, 4, L"select (result (ref null 5))" },
	{ { 0x1C, 0x01, 0x63, 0x70 }, 4, L"select (result funcref)" },
	{ { 0x1C, 0x01, 0x69 }, 3, L"select (result exnref)" },
	{ { 0xFB, 0x82, 0x01, 0x00 }, 4, L"string.const 0" },
	{ { 0xFB, 0x80, 0x01, 0x01 }, 4, L"string.new_utf8 1" },
	{ { 0xFB, 0x81, 0x01, 0x00 }, 4, L"string.new_wtf16" },
	{ { 0xFB, 0x86, 0x01, 0x00 }, 4, L"string.encode_utf8" },
	{ { 0xFB, 0x88, 0x01 }, 3, L"string.concat" },
	{ { 0xFB, 0x89, 0x01 }, 3, L"string.eq" },
	{ { 0xFB, 0x90, 0x01 }, 3, L"string.as_wtf8" },
	{ { 0xFB, 0x92, 0x01, 0x02 }, 4, L"stringview_wtf8.encode_utf8 2" },
	{ { 0xFB, 0x9A, 0x01 }, 3, L"stringview_wtf16.get_codeunit" },
	{ { 0xFB, 0x9B, 0x01, 0x00 }, 4, L"stringview_wtf16.encode" },
	{ { 0xFB, 0xA1, 0x01 }, 3, L"stringview_iter.next" },
	{ { 0xFB, 0xA8, 0x01 }, 3, L"string.compare" },
	{ { 0xFB, 0xA9, 0x01 }, 3, L"string.from_code_point" },
	{ { 0xFB, 0xB7, 0x01 }, 3, L"string.encode_wtf8_array" },
	{ { 0x1C, 0x01, 0x67 }, 3, L"select (result stringref)" },
	{ { 0x28, 0x02, 0x80, 0x80, 0x80, 0x80, 0x10 }, 7, L"i32.load offset=4294967296" },
	{ { 0x29, 0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01 }, 12, L"i64.load offset=18446744073709551615" },
	{ { 0x28, 0x42, 0x01, 0x10 }, 4, L"i32.load 1 offset=16" },
	{ { 0x36, 0x40, 0x02, 0x00 }, 4, L"i32.store 2 align=1" },
	{ { 0xFD, 0x00, 0x44, 0x02, 0x00 }, 5, L"v128.load 2" },
	{ { 0xFD, 0x54, 0x40, 0x01, 0x00, 0x03 }, 6, L"v128.load8_lane 1 3" },
	{ { 0xFE, 0x10, 0x42, 0x03, 0x08 }, 5, L"i32.atomic.load 3 offset=8" },
	{ { 0x3F, 0x02 }, 2, L"memory.size 2" },
	{ { 0xFC, 0x0A, 0x01, 0x02 }, 4, L"memory.copy 1 2" },
	{ { 0xFC, 0x13 }, 2, L"i64.add128" },
	{ { 0xFC, 0x14 }, 2, L"i64.sub128" },
	{ { 0xFC, 0x15 }, 2, L"i64.mul_wide_s" },
	{ { 0xFC, 0x16 }, 2, L"i64.mul_wide_u" },
	{ { 0xFD, 0x80, 0x02 }, 3, L"i8x16.relaxed_swizzle" },
	{ { 0xFD, 0x89, 0x02 }, 3, L"i8x16.relaxed_laneselect" },
	{ { 0x1F, 0x40, 0x04, 0x00, 0x00, 0x02, 0x01, 0x00, 0x01, 0x02, 0x02, 0x03, 0x00 }, 13, L"try_table (catch 0 2) (catch_ref 0 1) (catch_all 2) (catch_all_ref 0)" },
	{ { 0x1F, 0x7F, 0x00 }, 3, L"try_table (result i32)" },
	{ { 0x0A }, 1, L"throw_ref" },
	{ { 0x08, 0x01 }, 2, L"throw 1" },
	{ { 0x06, 0x40 }, 2, L"try" },
	{ { 0x07, 0x00 }, 2, L"catch 0" },
	{ { 0x19 }, 1, L"catch_all" },
	{ { 0x18, 0x01 }, 2, L"delegate 1" },
	{ { 0x09, 0x00 }, 2, L"rethrow 0" },
	{ { 0x12, 0x03 }, 2, L"return_call 3" },
	{ { 0xFB, 0x1F }, 2, nullptr },
	{ { 0xFB, 0x8F, 0x01 }, 3, nullptr },
	{ { 0xFB, 0x18, 0x04, 0x00, 0x6E, 0x6E }, 6, nullptr },
	{ { 0xFB, 0x02, 0x00 }, 3, nullptr },
	{ { 0x1F, 0x40, 0x01, 0x04, 0x00 }, 5, nullptr },
	{ { 0xFF }, 1, nullptr },
	{ { 0x41 }, 1, nullptr },
	{ { 0x28, 0x02 }, 2, nullptr },
	{ { 0xFD, 0x9A, 0x01 }, 3, nullptr },
};

const int32_t wasm::text_case_count = static_cast < int32_t > ( sizeof ( text_cases ) / sizeof ( text_cases [ 0 ] ) );

const wasm::flow_case wasm::flow_cases [ ] = {
	{ { 0x0C, 0x00 }, 2, flow::JUMP, role::BREAK },
	{ { 0x0D, 0x01 }, 2, flow::BRANCH, role::BREAK_IF },
	{ { 0x04, 0x40 }, 2, flow::BRANCH, role::IF },
	{ { 0x05 }, 1, flow::JUMP, role::ELSE },
	{ { 0x0B }, 1, flow::NONE, role::END },
	{ { 0x0F }, 1, flow::RETURN, role::RETURN },
	{ { 0x00 }, 1, flow::STOP, role::STOP },
	{ { 0x10, 0x00 }, 2, flow::CALL, role::CALL },
	{ { 0x12, 0x00 }, 2, flow::JUMP, role::TAIL },
	{ { 0x0E, 0x00, 0x00 }, 3, flow::JUMP, role::BREAK_TABLE },
	{ { 0xFB, 0x18, 0x00, 0x01, 0x6E, 0x6B }, 6, flow::BRANCH, role::BREAK_IF },
	{ { 0xFB, 0x19, 0x00, 0x01, 0x6E, 0x6B }, 6, flow::BRANCH, role::BREAK_IF },
	{ { 0xD5, 0x00 }, 2, flow::BRANCH, role::BREAK_IF },
	{ { 0xD6, 0x00 }, 2, flow::BRANCH, role::BREAK_IF },
	{ { 0x14, 0x00 }, 2, flow::CALL, role::CALL },
	{ { 0x15, 0x00 }, 2, flow::JUMP, role::TAIL },
	{ { 0x13, 0x00, 0x00 }, 3, flow::JUMP, role::TAIL },
	{ { 0x0A }, 1, flow::STOP, role::STOP },
	{ { 0x08, 0x00 }, 2, flow::STOP, role::STOP },
	{ { 0x09, 0x00 }, 2, flow::STOP, role::STOP },
	{ { 0x1F, 0x40, 0x00 }, 3, flow::NONE, role::TRY_TABLE },
	{ { 0x06, 0x40 }, 2, flow::NONE, role::TRY },
	{ { 0x07, 0x00 }, 2, flow::NONE, role::CATCH },
	{ { 0x18, 0x00 }, 2, flow::NONE, role::DELEGATE },
};

const int32_t wasm::flow_case_count = static_cast < int32_t > ( sizeof ( flow_cases ) / sizeof ( flow_cases [ 0 ] ) );

const wasm::text_case wasm::named_cases [ ] = {
	{ { 0x11, 0x03, 0x01 }, 3, L"call_indirect $tab1 (type $ty3)" },
	{ { 0x11, 0x03, 0x00 }, 3, L"call_indirect (type $ty3)" },
	{ { 0x20, 0x02 }, 2, L"local.get $v2" },
	{ { 0x22, 0x00 }, 2, L"local.tee $v0" },
	{ { 0xFB, 0x02, 0x03, 0x01 }, 4, L"struct.get $ty3 $f3_1" },
	{ { 0xFB, 0x82, 0x01, 0x00 }, 4, L"string.const \"hi\"" },
	{ { 0x02, 0x40 }, 2, L"block $lbl" },
	{ { 0x03, 0x7F }, 2, L"loop $lbl (result i32)" },
	{ { 0x04, 0x03 }, 2, L"if $lbl (type $ty3)" },
	{ { 0xD0, 0x03 }, 2, L"ref.null $ty3" },
	{ { 0x1C, 0x01, 0x64, 0x03 }, 4, L"select (result (ref $ty3))" },
	{ { 0x28, 0x42, 0x01, 0x10 }, 4, L"i32.load $mem1 offset=16" },
	{ { 0x1F, 0x40, 0x01, 0x00, 0x02, 0x00 }, 6, L"try_table $lbl (catch $tag2 0)" },
	{ { 0xFB, 0x18, 0x01, 0x00, 0x6E, 0x03 }, 6, L"br_on_cast 0 anyref (ref $ty3)" },
	{ { 0xFB, 0x09, 0x03, 0x01 }, 4, L"array.new_data $ty3 $dat1" },
	{ { 0xFB, 0x13, 0x03, 0x02 }, 4, L"array.init_elem $ty3 $elm2" },
	{ { 0xFC, 0x0C, 0x02, 0x01 }, 4, L"table.init $tab1 $elm2" },
	{ { 0xFC, 0x09, 0x01 }, 3, L"data.drop $dat1" },
	{ { 0x25, 0x01 }, 2, L"table.get $tab1" },
	{ { 0x07, 0x01 }, 2, L"catch $tag1" },
	{ { 0x14, 0x03 }, 2, L"call_ref $ty3" },
	{ { 0x10, 0x04 }, 2, L"call $fn4" },
	{ { 0x23, 0x01 }, 2, L"global.get $gl1" },
	{ { 0xFB, 0x80, 0x01, 0x01 }, 4, L"string.new_utf8 $mem1" },
};

const int32_t wasm::named_case_count = static_cast < int32_t > ( sizeof ( named_cases ) / sizeof ( named_cases [ 0 ] ) );

const wasm::range_case wasm::range_cases [ ] = {
	{ 0xFB, 0x00, 0x1E },
	{ 0xFB, 0x80, 0x8E },
	{ 0xFB, 0x90, 0x95 },
	{ 0xFB, 0x98, 0x9C },
	{ 0xFB, 0xA0, 0xA4 },
	{ 0xFB, 0xA8, 0xA9 },
	{ 0xFB, 0xB0, 0xB7 },
	{ 0xFC, 0x00, 0x11 },
	{ 0xFC, 0x13, 0x16 },
	{ 0xFD, 0x00, 0x99 },
	{ 0xFD, 0x100, 0x113 },
	{ 0xFE, 0x00, 0x03 },
	{ 0xFE, 0x10, 0x4E },
};

const int32_t wasm::range_case_count = static_cast < int32_t > ( sizeof ( range_cases ) / sizeof ( range_cases [ 0 ] ) );

const uint8_t wasm::locals_case [ 9 ] = { 0x07, 0x02, 0x02, 0x7F, 0x01, 0x7C, 0x20, 0x00, 0x0B };

const uint8_t wasm::typed_locals_case [ 9 ] = { 0x08, 0x02, 0x01, 0x63, 0x05, 0x02, 0x64, 0x70, 0x0B };

bool wasm::test_names ( const void* context, kind type, uint32_t index, uint64_t scope, wchar_t* out, int32_t room ) {

	text_line line = { out, room, 0 };

	out [ 0 ] = 0;

	if ( context )
		return false;

	switch ( type ) {

		case kind::TYPE:
		case kind::TYPEDEF:
			line.put ( "ty" );
			break;

		case kind::TABLE:
			line.put ( "tab" );
			break;

		case kind::LOCAL:
			line.put ( "v" );
			break;

		case kind::VALUES:

			if ( index == 1 )
				return false;

			line.put ( "loc" );
			break;

		case kind::FIELD:
			line.put ( "f" );
			put_decimal ( line, scope );
			line.put ( "_" );
			break;

		case kind::MEMORY:
			line.put ( "mem" );
			break;

		case kind::TAG:
			line.put ( "tag" );
			break;

		case kind::DATA:
			line.put ( "dat" );
			break;

		case kind::ELEM:
			line.put ( "elm" );
			break;

		case kind::FUNCTION:
			line.put ( "fn" );
			break;

		case kind::GLOBAL:
			line.put ( "gl" );
			break;

		case kind::STRING:
			line.put ( "hi" );
			return true;

		case kind::BLOCK:

			if ( scope != 0x100 )
				return false;

			line.put ( "lbl" );

			return true;

		default:
			return false;

	}

	put_decimal ( line, index );

	return true;

}

int32_t wasm::self_test ( wchar_t* report, int32_t room ) {

	text_line out = { report, room, 0 };
	int32_t failures = 0;
	int32_t passed = 0;

	if ( report && room > 0 )
		report [ 0 ] = 0;

	for ( int32_t i = 1; i < opcode_count; i++ ) {

		if ( opcodes [ i - 1 ].code < opcodes [ i ].code ) {

			passed++;

			continue;

		}

		failures++;
		out.put ( L"opcode table out of order at " );
		put_hex ( out, opcodes [ i ].code, 0 );
		out.put ( L"\n" );

	}

	for ( int32_t i = 0; i < text_case_count; i++ ) {

		const text_case& item = text_cases [ i ];
		instruction ins;
		wchar_t text [ 200 ];
		bool ok = decode ( item.bytes, item.length, 0x100, ins ) && ins.length == item.length;

		format_text ( ins, text, 200 );

		if ( item.text ? ( ok && base::same_text ( text, item.text ) ) : !ok ) {

			passed++;

			continue;

		}

		failures++;
		out.put ( L"fail case " );
		put_decimal ( out, static_cast < uint64_t > ( i ) );
		out.put ( L": got \"" );
		out.put ( ok ? text : L"(bad)" );
		out.put ( L"\" want \"" );
		out.put ( item.text ? item.text : L"(bad)" );
		out.put ( L"\"\n" );

	}

	for ( int32_t i = 0; i < flow_case_count; i++ ) {

		const flow_case& item = flow_cases [ i ];
		instruction ins;

		if ( decode ( item.bytes, item.length, 0x100, ins ) && ins.control == item.control && ins.kind == item.kind ) {

			passed++;

			continue;

		}

		failures++;
		out.put ( L"flow fail case " );
		put_decimal ( out, static_cast < uint64_t > ( i ) );
		out.put ( L"\n" );

	}

	for ( int32_t i = 0; i < named_case_count; i++ ) {

		const text_case& item = named_cases [ i ];
		instruction ins;
		wchar_t text [ 200 ];
		bool ok = decode ( item.bytes, item.length, 0x100, ins ) && ins.length == item.length;

		format_text ( ins, text, 200, test_names, nullptr );

		if ( ok && base::same_text ( text, item.text ) ) {

			passed++;

			continue;

		}

		failures++;
		out.put ( L"fail named case " );
		put_decimal ( out, static_cast < uint64_t > ( i ) );
		out.put ( L": got \"" );
		out.put ( ok ? text : L"(bad)" );
		out.put ( L"\" want \"" );
		out.put ( item.text );
		out.put ( L"\"\n" );

	}

	for ( int32_t i = 0; i < range_case_count; i++ ) {

		const range_case& item = range_cases [ i ];

		for ( uint32_t code = item.first; code <= item.last; code++ ) {

			uint8_t bytes [ 32 ] = { };
			int32_t length = 0;
			uint32_t rest = code;
			instruction ins;

			bytes [ length++ ] = static_cast < uint8_t > ( item.prefix );

			do {

				uint8_t piece = static_cast < uint8_t > ( rest & 0x7F );

				rest >>= 7;
				bytes [ length++ ] = static_cast < uint8_t > ( piece | ( rest ? 0x80 : 0 ) );

			} while ( rest );

			if ( decode ( bytes, sizeof ( bytes ), 0x100, ins ) && ins.opcode == ( ( item.prefix << 16 ) | code ) && ins.name ) {

				passed++;

				continue;

			}

			failures++;
			out.put ( L"missing opcode " );
			put_hex ( out, ( item.prefix << 16 ) | code, 0 );
			out.put ( L"\n" );

		}

	}

	instruction head;
	wchar_t text [ 200 ];
	bool ok = decode_locals ( locals_case, sizeof ( locals_case ), 0x100, head ) && head.length == 6;

	format_text ( head, text, 200 );

	if ( ok && base::same_text ( text, L".local i32 x2, f64" ) )
		passed++;
	else {

		failures++;
		out.put ( L"locals fail: " );
		out.put ( ok ? text : L"(bad)" );
		out.put ( L"\n" );

	}

	ok = decode_locals ( typed_locals_case, sizeof ( typed_locals_case ), 0x100, head ) && head.length == 8;
	format_text ( head, text, 200, test_names, nullptr );

	if ( ok && base::same_text ( text, L".local $loc0 (ref null $ty5), (ref func), $loc2 (ref func)" ) )
		passed++;
	else {

		failures++;
		out.put ( L"typed locals fail: " );
		out.put ( ok ? text : L"(bad)" );
		out.put ( L"\n" );

	}

	out.put ( L"wasm: " );
	put_decimal ( out, static_cast < uint64_t > ( passed ) );
	out.put ( L" passed, " );
	put_decimal ( out, static_cast < uint64_t > ( failures ) );
	out.put ( L" failed\n" );

	return failures;

}
