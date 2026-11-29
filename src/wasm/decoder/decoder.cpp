#include "wasm/decoder/decoder.h"
#include "base/leb/leb.h"

const wasm::opcode_info wasm::opcodes [ ] = {
	{ 0x00, "unreachable", form::NONE, 0, role::STOP },
	{ 0x01, "nop", form::NONE, 0, role::PLAIN },
	{ 0x02, "block", form::BLOCK, 0, role::BLOCK },
	{ 0x03, "loop", form::BLOCK, 0, role::LOOP },
	{ 0x04, "if", form::BLOCK, 0, role::IF },
	{ 0x05, "else", form::NONE, 0, role::ELSE },
	{ 0x06, "try", form::BLOCK, 0, role::TRY },
	{ 0x07, "catch", form::TAG, 0, role::CATCH },
	{ 0x08, "throw", form::TAG, 0, role::STOP },
	{ 0x09, "rethrow", form::DEPTH, 0, role::STOP },
	{ 0x0A, "throw_ref", form::NONE, 0, role::STOP },
	{ 0x0B, "end", form::NONE, 0, role::END },
	{ 0x0C, "br", form::DEPTH, 0, role::BREAK },
	{ 0x0D, "br_if", form::DEPTH, 0, role::BREAK_IF },
	{ 0x0E, "br_table", form::TABLE_BRANCH, 0, role::BREAK_TABLE },
	{ 0x0F, "return", form::NONE, 0, role::RETURN },
	{ 0x10, "call", form::FUNCTION, 0, role::CALL },
	{ 0x11, "call_indirect", form::INDIRECT, 0, role::CALL },
	{ 0x12, "return_call", form::FUNCTION, 0, role::TAIL },
	{ 0x13, "return_call_indirect", form::INDIRECT, 0, role::TAIL },
	{ 0x14, "call_ref", form::TYPEDEF, 0, role::CALL },
	{ 0x15, "return_call_ref", form::TYPEDEF, 0, role::TAIL },
	{ 0x18, "delegate", form::DEPTH, 0, role::DELEGATE },
	{ 0x19, "catch_all", form::NONE, 0, role::CATCH },
	{ 0x1A, "drop", form::NONE, 0, role::PLAIN },
	{ 0x1B, "select", form::NONE, 0, role::PLAIN },
	{ 0x1C, "select", form::SELECT, 0, role::PLAIN },
	{ 0x1F, "try_table", form::TRY_TABLE, 0, role::TRY_TABLE },
	{ 0x20, "local.get", form::LOCAL, 0, role::PLAIN },
	{ 0x21, "local.set", form::LOCAL, 0, role::PLAIN },
	{ 0x22, "local.tee", form::LOCAL, 0, role::PLAIN },
	{ 0x23, "global.get", form::GLOBAL, 0, role::PLAIN },
	{ 0x24, "global.set", form::GLOBAL, 0, role::PLAIN },
	{ 0x25, "table.get", form::TABLE, 0, role::PLAIN },
	{ 0x26, "table.set", form::TABLE, 0, role::PLAIN },
	{ 0x28, "i32.load", form::MEMARG, 2, role::PLAIN },
	{ 0x29, "i64.load", form::MEMARG, 3, role::PLAIN },
	{ 0x2A, "f32.load", form::MEMARG, 2, role::PLAIN },
	{ 0x2B, "f64.load", form::MEMARG, 3, role::PLAIN },
	{ 0x2C, "i32.load8_s", form::MEMARG, 0, role::PLAIN },
	{ 0x2D, "i32.load8_u", form::MEMARG, 0, role::PLAIN },
	{ 0x2E, "i32.load16_s", form::MEMARG, 1, role::PLAIN },
	{ 0x2F, "i32.load16_u", form::MEMARG, 1, role::PLAIN },
	{ 0x30, "i64.load8_s", form::MEMARG, 0, role::PLAIN },
	{ 0x31, "i64.load8_u", form::MEMARG, 0, role::PLAIN },
	{ 0x32, "i64.load16_s", form::MEMARG, 1, role::PLAIN },
	{ 0x33, "i64.load16_u", form::MEMARG, 1, role::PLAIN },
	{ 0x34, "i64.load32_s", form::MEMARG, 2, role::PLAIN },
	{ 0x35, "i64.load32_u", form::MEMARG, 2, role::PLAIN },
	{ 0x36, "i32.store", form::MEMARG, 2, role::PLAIN },
	{ 0x37, "i64.store", form::MEMARG, 3, role::PLAIN },
	{ 0x38, "f32.store", form::MEMARG, 2, role::PLAIN },
	{ 0x39, "f64.store", form::MEMARG, 3, role::PLAIN },
	{ 0x3A, "i32.store8", form::MEMARG, 0, role::PLAIN },
	{ 0x3B, "i32.store16", form::MEMARG, 1, role::PLAIN },
	{ 0x3C, "i64.store8", form::MEMARG, 0, role::PLAIN },
	{ 0x3D, "i64.store16", form::MEMARG, 1, role::PLAIN },
	{ 0x3E, "i64.store32", form::MEMARG, 2, role::PLAIN },
	{ 0x3F, "memory.size", form::MEMORY, 0, role::PLAIN },
	{ 0x40, "memory.grow", form::MEMORY, 0, role::PLAIN },
	{ 0x41, "i32.const", form::I32, 0, role::PLAIN },
	{ 0x42, "i64.const", form::I64, 0, role::PLAIN },
	{ 0x43, "f32.const", form::F32, 0, role::PLAIN },
	{ 0x44, "f64.const", form::F64, 0, role::PLAIN },
	{ 0x45, "i32.eqz", form::NONE, 0, role::PLAIN },
	{ 0x46, "i32.eq", form::NONE, 0, role::PLAIN },
	{ 0x47, "i32.ne", form::NONE, 0, role::PLAIN },
	{ 0x48, "i32.lt_s", form::NONE, 0, role::PLAIN },
	{ 0x49, "i32.lt_u", form::NONE, 0, role::PLAIN },
	{ 0x4A, "i32.gt_s", form::NONE, 0, role::PLAIN },
	{ 0x4B, "i32.gt_u", form::NONE, 0, role::PLAIN },
	{ 0x4C, "i32.le_s", form::NONE, 0, role::PLAIN },
	{ 0x4D, "i32.le_u", form::NONE, 0, role::PLAIN },
	{ 0x4E, "i32.ge_s", form::NONE, 0, role::PLAIN },
	{ 0x4F, "i32.ge_u", form::NONE, 0, role::PLAIN },
	{ 0x50, "i64.eqz", form::NONE, 0, role::PLAIN },
	{ 0x51, "i64.eq", form::NONE, 0, role::PLAIN },
	{ 0x52, "i64.ne", form::NONE, 0, role::PLAIN },
	{ 0x53, "i64.lt_s", form::NONE, 0, role::PLAIN },
	{ 0x54, "i64.lt_u", form::NONE, 0, role::PLAIN },
	{ 0x55, "i64.gt_s", form::NONE, 0, role::PLAIN },
	{ 0x56, "i64.gt_u", form::NONE, 0, role::PLAIN },
	{ 0x57, "i64.le_s", form::NONE, 0, role::PLAIN },
	{ 0x58, "i64.le_u", form::NONE, 0, role::PLAIN },
	{ 0x59, "i64.ge_s", form::NONE, 0, role::PLAIN },
	{ 0x5A, "i64.ge_u", form::NONE, 0, role::PLAIN },
	{ 0x5B, "f32.eq", form::NONE, 0, role::PLAIN },
	{ 0x5C, "f32.ne", form::NONE, 0, role::PLAIN },
	{ 0x5D, "f32.lt", form::NONE, 0, role::PLAIN },
	{ 0x5E, "f32.gt", form::NONE, 0, role::PLAIN },
	{ 0x5F, "f32.le", form::NONE, 0, role::PLAIN },
	{ 0x60, "f32.ge", form::NONE, 0, role::PLAIN },
	{ 0x61, "f64.eq", form::NONE, 0, role::PLAIN },
	{ 0x62, "f64.ne", form::NONE, 0, role::PLAIN },
	{ 0x63, "f64.lt", form::NONE, 0, role::PLAIN },
	{ 0x64, "f64.gt", form::NONE, 0, role::PLAIN },
	{ 0x65, "f64.le", form::NONE, 0, role::PLAIN },
	{ 0x66, "f64.ge", form::NONE, 0, role::PLAIN },
	{ 0x67, "i32.clz", form::NONE, 0, role::PLAIN },
	{ 0x68, "i32.ctz", form::NONE, 0, role::PLAIN },
	{ 0x69, "i32.popcnt", form::NONE, 0, role::PLAIN },
	{ 0x6A, "i32.add", form::NONE, 0, role::PLAIN },
	{ 0x6B, "i32.sub", form::NONE, 0, role::PLAIN },
	{ 0x6C, "i32.mul", form::NONE, 0, role::PLAIN },
	{ 0x6D, "i32.div_s", form::NONE, 0, role::PLAIN },
	{ 0x6E, "i32.div_u", form::NONE, 0, role::PLAIN },
	{ 0x6F, "i32.rem_s", form::NONE, 0, role::PLAIN },
	{ 0x70, "i32.rem_u", form::NONE, 0, role::PLAIN },
	{ 0x71, "i32.and", form::NONE, 0, role::PLAIN },
	{ 0x72, "i32.or", form::NONE, 0, role::PLAIN },
	{ 0x73, "i32.xor", form::NONE, 0, role::PLAIN },
	{ 0x74, "i32.shl", form::NONE, 0, role::PLAIN },
	{ 0x75, "i32.shr_s", form::NONE, 0, role::PLAIN },
	{ 0x76, "i32.shr_u", form::NONE, 0, role::PLAIN },
	{ 0x77, "i32.rotl", form::NONE, 0, role::PLAIN },
	{ 0x78, "i32.rotr", form::NONE, 0, role::PLAIN },
	{ 0x79, "i64.clz", form::NONE, 0, role::PLAIN },
	{ 0x7A, "i64.ctz", form::NONE, 0, role::PLAIN },
	{ 0x7B, "i64.popcnt", form::NONE, 0, role::PLAIN },
	{ 0x7C, "i64.add", form::NONE, 0, role::PLAIN },
	{ 0x7D, "i64.sub", form::NONE, 0, role::PLAIN },
	{ 0x7E, "i64.mul", form::NONE, 0, role::PLAIN },
	{ 0x7F, "i64.div_s", form::NONE, 0, role::PLAIN },
	{ 0x80, "i64.div_u", form::NONE, 0, role::PLAIN },
	{ 0x81, "i64.rem_s", form::NONE, 0, role::PLAIN },
	{ 0x82, "i64.rem_u", form::NONE, 0, role::PLAIN },
	{ 0x83, "i64.and", form::NONE, 0, role::PLAIN },
	{ 0x84, "i64.or", form::NONE, 0, role::PLAIN },
	{ 0x85, "i64.xor", form::NONE, 0, role::PLAIN },
	{ 0x86, "i64.shl", form::NONE, 0, role::PLAIN },
	{ 0x87, "i64.shr_s", form::NONE, 0, role::PLAIN },
	{ 0x88, "i64.shr_u", form::NONE, 0, role::PLAIN },
	{ 0x89, "i64.rotl", form::NONE, 0, role::PLAIN },
	{ 0x8A, "i64.rotr", form::NONE, 0, role::PLAIN },
	{ 0x8B, "f32.abs", form::NONE, 0, role::PLAIN },
	{ 0x8C, "f32.neg", form::NONE, 0, role::PLAIN },
	{ 0x8D, "f32.ceil", form::NONE, 0, role::PLAIN },
	{ 0x8E, "f32.floor", form::NONE, 0, role::PLAIN },
	{ 0x8F, "f32.trunc", form::NONE, 0, role::PLAIN },
	{ 0x90, "f32.nearest", form::NONE, 0, role::PLAIN },
	{ 0x91, "f32.sqrt", form::NONE, 0, role::PLAIN },
	{ 0x92, "f32.add", form::NONE, 0, role::PLAIN },
	{ 0x93, "f32.sub", form::NONE, 0, role::PLAIN },
	{ 0x94, "f32.mul", form::NONE, 0, role::PLAIN },
	{ 0x95, "f32.div", form::NONE, 0, role::PLAIN },
	{ 0x96, "f32.min", form::NONE, 0, role::PLAIN },
	{ 0x97, "f32.max", form::NONE, 0, role::PLAIN },
	{ 0x98, "f32.copysign", form::NONE, 0, role::PLAIN },
	{ 0x99, "f64.abs", form::NONE, 0, role::PLAIN },
	{ 0x9A, "f64.neg", form::NONE, 0, role::PLAIN },
	{ 0x9B, "f64.ceil", form::NONE, 0, role::PLAIN },
	{ 0x9C, "f64.floor", form::NONE, 0, role::PLAIN },
	{ 0x9D, "f64.trunc", form::NONE, 0, role::PLAIN },
	{ 0x9E, "f64.nearest", form::NONE, 0, role::PLAIN },
	{ 0x9F, "f64.sqrt", form::NONE, 0, role::PLAIN },
	{ 0xA0, "f64.add", form::NONE, 0, role::PLAIN },
	{ 0xA1, "f64.sub", form::NONE, 0, role::PLAIN },
	{ 0xA2, "f64.mul", form::NONE, 0, role::PLAIN },
	{ 0xA3, "f64.div", form::NONE, 0, role::PLAIN },
	{ 0xA4, "f64.min", form::NONE, 0, role::PLAIN },
	{ 0xA5, "f64.max", form::NONE, 0, role::PLAIN },
	{ 0xA6, "f64.copysign", form::NONE, 0, role::PLAIN },
	{ 0xA7, "i32.wrap_i64", form::NONE, 0, role::PLAIN },
	{ 0xA8, "i32.trunc_f32_s", form::NONE, 0, role::PLAIN },
	{ 0xA9, "i32.trunc_f32_u", form::NONE, 0, role::PLAIN },
	{ 0xAA, "i32.trunc_f64_s", form::NONE, 0, role::PLAIN },
	{ 0xAB, "i32.trunc_f64_u", form::NONE, 0, role::PLAIN },
	{ 0xAC, "i64.extend_i32_s", form::NONE, 0, role::PLAIN },
	{ 0xAD, "i64.extend_i32_u", form::NONE, 0, role::PLAIN },
	{ 0xAE, "i64.trunc_f32_s", form::NONE, 0, role::PLAIN },
	{ 0xAF, "i64.trunc_f32_u", form::NONE, 0, role::PLAIN },
	{ 0xB0, "i64.trunc_f64_s", form::NONE, 0, role::PLAIN },
	{ 0xB1, "i64.trunc_f64_u", form::NONE, 0, role::PLAIN },
	{ 0xB2, "f32.convert_i32_s", form::NONE, 0, role::PLAIN },
	{ 0xB3, "f32.convert_i32_u", form::NONE, 0, role::PLAIN },
	{ 0xB4, "f32.convert_i64_s", form::NONE, 0, role::PLAIN },
	{ 0xB5, "f32.convert_i64_u", form::NONE, 0, role::PLAIN },
	{ 0xB6, "f32.demote_f64", form::NONE, 0, role::PLAIN },
	{ 0xB7, "f64.convert_i32_s", form::NONE, 0, role::PLAIN },
	{ 0xB8, "f64.convert_i32_u", form::NONE, 0, role::PLAIN },
	{ 0xB9, "f64.convert_i64_s", form::NONE, 0, role::PLAIN },
	{ 0xBA, "f64.convert_i64_u", form::NONE, 0, role::PLAIN },
	{ 0xBB, "f64.promote_f32", form::NONE, 0, role::PLAIN },
	{ 0xBC, "i32.reinterpret_f32", form::NONE, 0, role::PLAIN },
	{ 0xBD, "i64.reinterpret_f64", form::NONE, 0, role::PLAIN },
	{ 0xBE, "f32.reinterpret_i32", form::NONE, 0, role::PLAIN },
	{ 0xBF, "f64.reinterpret_i64", form::NONE, 0, role::PLAIN },
	{ 0xC0, "i32.extend8_s", form::NONE, 0, role::PLAIN },
	{ 0xC1, "i32.extend16_s", form::NONE, 0, role::PLAIN },
	{ 0xC2, "i64.extend8_s", form::NONE, 0, role::PLAIN },
	{ 0xC3, "i64.extend16_s", form::NONE, 0, role::PLAIN },
	{ 0xC4, "i64.extend32_s", form::NONE, 0, role::PLAIN },
	{ 0xD0, "ref.null", form::HEAP, 0, role::PLAIN },
	{ 0xD1, "ref.is_null", form::NONE, 0, role::PLAIN },
	{ 0xD2, "ref.func", form::FUNCTION, 0, role::PLAIN },
	{ 0xD3, "ref.eq", form::NONE, 0, role::PLAIN },
	{ 0xD4, "ref.as_non_null", form::NONE, 0, role::PLAIN },
	{ 0xD5, "br_on_null", form::DEPTH, 0, role::BREAK_IF },
	{ 0xD6, "br_on_non_null", form::DEPTH, 0, role::BREAK_IF },
	{ 0xFB0000, "struct.new", form::TYPEDEF, 0, role::PLAIN },
	{ 0xFB0001, "struct.new_default", form::TYPEDEF, 0, role::PLAIN },
	{ 0xFB0002, "struct.get", form::TYPE_FIELD, 0, role::PLAIN },
	{ 0xFB0003, "struct.get_s", form::TYPE_FIELD, 0, role::PLAIN },
	{ 0xFB0004, "struct.get_u", form::TYPE_FIELD, 0, role::PLAIN },
	{ 0xFB0005, "struct.set", form::TYPE_FIELD, 0, role::PLAIN },
	{ 0xFB0006, "array.new", form::TYPEDEF, 0, role::PLAIN },
	{ 0xFB0007, "array.new_default", form::TYPEDEF, 0, role::PLAIN },
	{ 0xFB0008, "array.new_fixed", form::TYPE_COUNT, 0, role::PLAIN },
	{ 0xFB0009, "array.new_data", form::TYPE_DATA, 0, role::PLAIN },
	{ 0xFB000A, "array.new_elem", form::TYPE_ELEM, 0, role::PLAIN },
	{ 0xFB000B, "array.get", form::TYPEDEF, 0, role::PLAIN },
	{ 0xFB000C, "array.get_s", form::TYPEDEF, 0, role::PLAIN },
	{ 0xFB000D, "array.get_u", form::TYPEDEF, 0, role::PLAIN },
	{ 0xFB000E, "array.set", form::TYPEDEF, 0, role::PLAIN },
	{ 0xFB000F, "array.len", form::NONE, 0, role::PLAIN },
	{ 0xFB0010, "array.fill", form::TYPEDEF, 0, role::PLAIN },
	{ 0xFB0011, "array.copy", form::TWO_TYPES, 0, role::PLAIN },
	{ 0xFB0012, "array.init_data", form::TYPE_DATA, 0, role::PLAIN },
	{ 0xFB0013, "array.init_elem", form::TYPE_ELEM, 0, role::PLAIN },
	{ 0xFB0014, "ref.test", form::REF_TYPE, 0, role::PLAIN },
	{ 0xFB0015, "ref.test", form::REF_TYPE, 1, role::PLAIN },
	{ 0xFB0016, "ref.cast", form::REF_TYPE, 0, role::PLAIN },
	{ 0xFB0017, "ref.cast", form::REF_TYPE, 1, role::PLAIN },
	{ 0xFB0018, "br_on_cast", form::CAST_BRANCH, 0, role::BREAK_IF },
	{ 0xFB0019, "br_on_cast_fail", form::CAST_BRANCH, 0, role::BREAK_IF },
	{ 0xFB001A, "any.convert_extern", form::NONE, 0, role::PLAIN },
	{ 0xFB001B, "extern.convert_any", form::NONE, 0, role::PLAIN },
	{ 0xFB001C, "ref.i31", form::NONE, 0, role::PLAIN },
	{ 0xFB001D, "i31.get_s", form::NONE, 0, role::PLAIN },
	{ 0xFB001E, "i31.get_u", form::NONE, 0, role::PLAIN },
	{ 0xFB0080, "string.new_utf8", form::MEMORY, 0, role::PLAIN },
	{ 0xFB0081, "string.new_wtf16", form::MEMORY, 0, role::PLAIN },
	{ 0xFB0082, "string.const", form::STRING, 0, role::PLAIN },
	{ 0xFB0083, "string.measure_utf8", form::NONE, 0, role::PLAIN },
	{ 0xFB0084, "string.measure_wtf8", form::NONE, 0, role::PLAIN },
	{ 0xFB0085, "string.measure_wtf16", form::NONE, 0, role::PLAIN },
	{ 0xFB0086, "string.encode_utf8", form::MEMORY, 0, role::PLAIN },
	{ 0xFB0087, "string.encode_wtf16", form::MEMORY, 0, role::PLAIN },
	{ 0xFB0088, "string.concat", form::NONE, 0, role::PLAIN },
	{ 0xFB0089, "string.eq", form::NONE, 0, role::PLAIN },
	{ 0xFB008A, "string.is_usv_sequence", form::NONE, 0, role::PLAIN },
	{ 0xFB008B, "string.new_lossy_utf8", form::MEMORY, 0, role::PLAIN },
	{ 0xFB008C, "string.new_wtf8", form::MEMORY, 0, role::PLAIN },
	{ 0xFB008D, "string.encode_lossy_utf8", form::MEMORY, 0, role::PLAIN },
	{ 0xFB008E, "string.encode_wtf8", form::MEMORY, 0, role::PLAIN },
	{ 0xFB0090, "string.as_wtf8", form::NONE, 0, role::PLAIN },
	{ 0xFB0091, "stringview_wtf8.advance", form::NONE, 0, role::PLAIN },
	{ 0xFB0092, "stringview_wtf8.encode_utf8", form::MEMORY, 0, role::PLAIN },
	{ 0xFB0093, "stringview_wtf8.slice", form::NONE, 0, role::PLAIN },
	{ 0xFB0094, "stringview_wtf8.encode_lossy_utf8", form::MEMORY, 0, role::PLAIN },
	{ 0xFB0095, "stringview_wtf8.encode_wtf8", form::MEMORY, 0, role::PLAIN },
	{ 0xFB0098, "string.as_wtf16", form::NONE, 0, role::PLAIN },
	{ 0xFB0099, "stringview_wtf16.length", form::NONE, 0, role::PLAIN },
	{ 0xFB009A, "stringview_wtf16.get_codeunit", form::NONE, 0, role::PLAIN },
	{ 0xFB009B, "stringview_wtf16.encode", form::MEMORY, 0, role::PLAIN },
	{ 0xFB009C, "stringview_wtf16.slice", form::NONE, 0, role::PLAIN },
	{ 0xFB00A0, "string.as_iter", form::NONE, 0, role::PLAIN },
	{ 0xFB00A1, "stringview_iter.next", form::NONE, 0, role::PLAIN },
	{ 0xFB00A2, "stringview_iter.advance", form::NONE, 0, role::PLAIN },
	{ 0xFB00A3, "stringview_iter.rewind", form::NONE, 0, role::PLAIN },
	{ 0xFB00A4, "stringview_iter.slice", form::NONE, 0, role::PLAIN },
	{ 0xFB00A8, "string.compare", form::NONE, 0, role::PLAIN },
	{ 0xFB00A9, "string.from_code_point", form::NONE, 0, role::PLAIN },
	{ 0xFB00B0, "string.new_utf8_array", form::NONE, 0, role::PLAIN },
	{ 0xFB00B1, "string.new_wtf16_array", form::NONE, 0, role::PLAIN },
	{ 0xFB00B2, "string.encode_utf8_array", form::NONE, 0, role::PLAIN },
	{ 0xFB00B3, "string.encode_wtf16_array", form::NONE, 0, role::PLAIN },
	{ 0xFB00B4, "string.new_lossy_utf8_array", form::NONE, 0, role::PLAIN },
	{ 0xFB00B5, "string.new_wtf8_array", form::NONE, 0, role::PLAIN },
	{ 0xFB00B6, "string.encode_lossy_utf8_array", form::NONE, 0, role::PLAIN },
	{ 0xFB00B7, "string.encode_wtf8_array", form::NONE, 0, role::PLAIN },
	{ 0xFC0000, "i32.trunc_sat_f32_s", form::NONE, 0, role::PLAIN },
	{ 0xFC0001, "i32.trunc_sat_f32_u", form::NONE, 0, role::PLAIN },
	{ 0xFC0002, "i32.trunc_sat_f64_s", form::NONE, 0, role::PLAIN },
	{ 0xFC0003, "i32.trunc_sat_f64_u", form::NONE, 0, role::PLAIN },
	{ 0xFC0004, "i64.trunc_sat_f32_s", form::NONE, 0, role::PLAIN },
	{ 0xFC0005, "i64.trunc_sat_f32_u", form::NONE, 0, role::PLAIN },
	{ 0xFC0006, "i64.trunc_sat_f64_s", form::NONE, 0, role::PLAIN },
	{ 0xFC0007, "i64.trunc_sat_f64_u", form::NONE, 0, role::PLAIN },
	{ 0xFC0008, "memory.init", form::DATA_MEMORY, 0, role::PLAIN },
	{ 0xFC0009, "data.drop", form::DATA, 0, role::PLAIN },
	{ 0xFC000A, "memory.copy", form::TWO_MEMORIES, 0, role::PLAIN },
	{ 0xFC000B, "memory.fill", form::MEMORY, 0, role::PLAIN },
	{ 0xFC000C, "table.init", form::ELEM_TABLE, 0, role::PLAIN },
	{ 0xFC000D, "elem.drop", form::ELEM, 0, role::PLAIN },
	{ 0xFC000E, "table.copy", form::TWO_TABLES, 0, role::PLAIN },
	{ 0xFC000F, "table.grow", form::TABLE, 0, role::PLAIN },
	{ 0xFC0010, "table.size", form::TABLE, 0, role::PLAIN },
	{ 0xFC0011, "table.fill", form::TABLE, 0, role::PLAIN },
	{ 0xFC0013, "i64.add128", form::NONE, 0, role::PLAIN },
	{ 0xFC0014, "i64.sub128", form::NONE, 0, role::PLAIN },
	{ 0xFC0015, "i64.mul_wide_s", form::NONE, 0, role::PLAIN },
	{ 0xFC0016, "i64.mul_wide_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0000, "v128.load", form::MEMARG, 4, role::PLAIN },
	{ 0xFD0001, "v128.load8x8_s", form::MEMARG, 3, role::PLAIN },
	{ 0xFD0002, "v128.load8x8_u", form::MEMARG, 3, role::PLAIN },
	{ 0xFD0003, "v128.load16x4_s", form::MEMARG, 3, role::PLAIN },
	{ 0xFD0004, "v128.load16x4_u", form::MEMARG, 3, role::PLAIN },
	{ 0xFD0005, "v128.load32x2_s", form::MEMARG, 3, role::PLAIN },
	{ 0xFD0006, "v128.load32x2_u", form::MEMARG, 3, role::PLAIN },
	{ 0xFD0007, "v128.load8_splat", form::MEMARG, 0, role::PLAIN },
	{ 0xFD0008, "v128.load16_splat", form::MEMARG, 1, role::PLAIN },
	{ 0xFD0009, "v128.load32_splat", form::MEMARG, 2, role::PLAIN },
	{ 0xFD000A, "v128.load64_splat", form::MEMARG, 3, role::PLAIN },
	{ 0xFD000B, "v128.store", form::MEMARG, 4, role::PLAIN },
	{ 0xFD000C, "v128.const", form::V128, 0, role::PLAIN },
	{ 0xFD000D, "i8x16.shuffle", form::SHUFFLE, 0, role::PLAIN },
	{ 0xFD000E, "i8x16.swizzle", form::NONE, 0, role::PLAIN },
	{ 0xFD000F, "i8x16.splat", form::NONE, 0, role::PLAIN },
	{ 0xFD0010, "i16x8.splat", form::NONE, 0, role::PLAIN },
	{ 0xFD0011, "i32x4.splat", form::NONE, 0, role::PLAIN },
	{ 0xFD0012, "i64x2.splat", form::NONE, 0, role::PLAIN },
	{ 0xFD0013, "f32x4.splat", form::NONE, 0, role::PLAIN },
	{ 0xFD0014, "f64x2.splat", form::NONE, 0, role::PLAIN },
	{ 0xFD0015, "i8x16.extract_lane_s", form::LANE, 0, role::PLAIN },
	{ 0xFD0016, "i8x16.extract_lane_u", form::LANE, 0, role::PLAIN },
	{ 0xFD0017, "i8x16.replace_lane", form::LANE, 0, role::PLAIN },
	{ 0xFD0018, "i16x8.extract_lane_s", form::LANE, 0, role::PLAIN },
	{ 0xFD0019, "i16x8.extract_lane_u", form::LANE, 0, role::PLAIN },
	{ 0xFD001A, "i16x8.replace_lane", form::LANE, 0, role::PLAIN },
	{ 0xFD001B, "i32x4.extract_lane", form::LANE, 0, role::PLAIN },
	{ 0xFD001C, "i32x4.replace_lane", form::LANE, 0, role::PLAIN },
	{ 0xFD001D, "i64x2.extract_lane", form::LANE, 0, role::PLAIN },
	{ 0xFD001E, "i64x2.replace_lane", form::LANE, 0, role::PLAIN },
	{ 0xFD001F, "f32x4.extract_lane", form::LANE, 0, role::PLAIN },
	{ 0xFD0020, "f32x4.replace_lane", form::LANE, 0, role::PLAIN },
	{ 0xFD0021, "f64x2.extract_lane", form::LANE, 0, role::PLAIN },
	{ 0xFD0022, "f64x2.replace_lane", form::LANE, 0, role::PLAIN },
	{ 0xFD0023, "i8x16.eq", form::NONE, 0, role::PLAIN },
	{ 0xFD0024, "i8x16.ne", form::NONE, 0, role::PLAIN },
	{ 0xFD0025, "i8x16.lt_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0026, "i8x16.lt_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0027, "i8x16.gt_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0028, "i8x16.gt_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0029, "i8x16.le_s", form::NONE, 0, role::PLAIN },
	{ 0xFD002A, "i8x16.le_u", form::NONE, 0, role::PLAIN },
	{ 0xFD002B, "i8x16.ge_s", form::NONE, 0, role::PLAIN },
	{ 0xFD002C, "i8x16.ge_u", form::NONE, 0, role::PLAIN },
	{ 0xFD002D, "i16x8.eq", form::NONE, 0, role::PLAIN },
	{ 0xFD002E, "i16x8.ne", form::NONE, 0, role::PLAIN },
	{ 0xFD002F, "i16x8.lt_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0030, "i16x8.lt_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0031, "i16x8.gt_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0032, "i16x8.gt_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0033, "i16x8.le_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0034, "i16x8.le_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0035, "i16x8.ge_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0036, "i16x8.ge_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0037, "i32x4.eq", form::NONE, 0, role::PLAIN },
	{ 0xFD0038, "i32x4.ne", form::NONE, 0, role::PLAIN },
	{ 0xFD0039, "i32x4.lt_s", form::NONE, 0, role::PLAIN },
	{ 0xFD003A, "i32x4.lt_u", form::NONE, 0, role::PLAIN },
	{ 0xFD003B, "i32x4.gt_s", form::NONE, 0, role::PLAIN },
	{ 0xFD003C, "i32x4.gt_u", form::NONE, 0, role::PLAIN },
	{ 0xFD003D, "i32x4.le_s", form::NONE, 0, role::PLAIN },
	{ 0xFD003E, "i32x4.le_u", form::NONE, 0, role::PLAIN },
	{ 0xFD003F, "i32x4.ge_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0040, "i32x4.ge_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0041, "f32x4.eq", form::NONE, 0, role::PLAIN },
	{ 0xFD0042, "f32x4.ne", form::NONE, 0, role::PLAIN },
	{ 0xFD0043, "f32x4.lt", form::NONE, 0, role::PLAIN },
	{ 0xFD0044, "f32x4.gt", form::NONE, 0, role::PLAIN },
	{ 0xFD0045, "f32x4.le", form::NONE, 0, role::PLAIN },
	{ 0xFD0046, "f32x4.ge", form::NONE, 0, role::PLAIN },
	{ 0xFD0047, "f64x2.eq", form::NONE, 0, role::PLAIN },
	{ 0xFD0048, "f64x2.ne", form::NONE, 0, role::PLAIN },
	{ 0xFD0049, "f64x2.lt", form::NONE, 0, role::PLAIN },
	{ 0xFD004A, "f64x2.gt", form::NONE, 0, role::PLAIN },
	{ 0xFD004B, "f64x2.le", form::NONE, 0, role::PLAIN },
	{ 0xFD004C, "f64x2.ge", form::NONE, 0, role::PLAIN },
	{ 0xFD004D, "v128.not", form::NONE, 0, role::PLAIN },
	{ 0xFD004E, "v128.and", form::NONE, 0, role::PLAIN },
	{ 0xFD004F, "v128.andnot", form::NONE, 0, role::PLAIN },
	{ 0xFD0050, "v128.or", form::NONE, 0, role::PLAIN },
	{ 0xFD0051, "v128.xor", form::NONE, 0, role::PLAIN },
	{ 0xFD0052, "v128.bitselect", form::NONE, 0, role::PLAIN },
	{ 0xFD0053, "v128.any_true", form::NONE, 0, role::PLAIN },
	{ 0xFD0054, "v128.load8_lane", form::MEMARG_LANE, 0, role::PLAIN },
	{ 0xFD0055, "v128.load16_lane", form::MEMARG_LANE, 1, role::PLAIN },
	{ 0xFD0056, "v128.load32_lane", form::MEMARG_LANE, 2, role::PLAIN },
	{ 0xFD0057, "v128.load64_lane", form::MEMARG_LANE, 3, role::PLAIN },
	{ 0xFD0058, "v128.store8_lane", form::MEMARG_LANE, 0, role::PLAIN },
	{ 0xFD0059, "v128.store16_lane", form::MEMARG_LANE, 1, role::PLAIN },
	{ 0xFD005A, "v128.store32_lane", form::MEMARG_LANE, 2, role::PLAIN },
	{ 0xFD005B, "v128.store64_lane", form::MEMARG_LANE, 3, role::PLAIN },
	{ 0xFD005C, "v128.load32_zero", form::MEMARG, 2, role::PLAIN },
	{ 0xFD005D, "v128.load64_zero", form::MEMARG, 3, role::PLAIN },
	{ 0xFD005E, "f32x4.demote_f64x2_zero", form::NONE, 0, role::PLAIN },
	{ 0xFD005F, "f64x2.promote_low_f32x4", form::NONE, 0, role::PLAIN },
	{ 0xFD0060, "i8x16.abs", form::NONE, 0, role::PLAIN },
	{ 0xFD0061, "i8x16.neg", form::NONE, 0, role::PLAIN },
	{ 0xFD0062, "i8x16.popcnt", form::NONE, 0, role::PLAIN },
	{ 0xFD0063, "i8x16.all_true", form::NONE, 0, role::PLAIN },
	{ 0xFD0064, "i8x16.bitmask", form::NONE, 0, role::PLAIN },
	{ 0xFD0065, "i8x16.narrow_i16x8_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0066, "i8x16.narrow_i16x8_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0067, "f32x4.ceil", form::NONE, 0, role::PLAIN },
	{ 0xFD0068, "f32x4.floor", form::NONE, 0, role::PLAIN },
	{ 0xFD0069, "f32x4.trunc", form::NONE, 0, role::PLAIN },
	{ 0xFD006A, "f32x4.nearest", form::NONE, 0, role::PLAIN },
	{ 0xFD006B, "i8x16.shl", form::NONE, 0, role::PLAIN },
	{ 0xFD006C, "i8x16.shr_s", form::NONE, 0, role::PLAIN },
	{ 0xFD006D, "i8x16.shr_u", form::NONE, 0, role::PLAIN },
	{ 0xFD006E, "i8x16.add", form::NONE, 0, role::PLAIN },
	{ 0xFD006F, "i8x16.add_sat_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0070, "i8x16.add_sat_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0071, "i8x16.sub", form::NONE, 0, role::PLAIN },
	{ 0xFD0072, "i8x16.sub_sat_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0073, "i8x16.sub_sat_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0074, "f64x2.ceil", form::NONE, 0, role::PLAIN },
	{ 0xFD0075, "f64x2.floor", form::NONE, 0, role::PLAIN },
	{ 0xFD0076, "i8x16.min_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0077, "i8x16.min_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0078, "i8x16.max_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0079, "i8x16.max_u", form::NONE, 0, role::PLAIN },
	{ 0xFD007A, "f64x2.trunc", form::NONE, 0, role::PLAIN },
	{ 0xFD007B, "i8x16.avgr_u", form::NONE, 0, role::PLAIN },
	{ 0xFD007C, "i16x8.extadd_pairwise_i8x16_s", form::NONE, 0, role::PLAIN },
	{ 0xFD007D, "i16x8.extadd_pairwise_i8x16_u", form::NONE, 0, role::PLAIN },
	{ 0xFD007E, "i32x4.extadd_pairwise_i16x8_s", form::NONE, 0, role::PLAIN },
	{ 0xFD007F, "i32x4.extadd_pairwise_i16x8_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0080, "i16x8.abs", form::NONE, 0, role::PLAIN },
	{ 0xFD0081, "i16x8.neg", form::NONE, 0, role::PLAIN },
	{ 0xFD0082, "i16x8.q15mulr_sat_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0083, "i16x8.all_true", form::NONE, 0, role::PLAIN },
	{ 0xFD0084, "i16x8.bitmask", form::NONE, 0, role::PLAIN },
	{ 0xFD0085, "i16x8.narrow_i32x4_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0086, "i16x8.narrow_i32x4_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0087, "i16x8.extend_low_i8x16_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0088, "i16x8.extend_high_i8x16_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0089, "i16x8.extend_low_i8x16_u", form::NONE, 0, role::PLAIN },
	{ 0xFD008A, "i16x8.extend_high_i8x16_u", form::NONE, 0, role::PLAIN },
	{ 0xFD008B, "i16x8.shl", form::NONE, 0, role::PLAIN },
	{ 0xFD008C, "i16x8.shr_s", form::NONE, 0, role::PLAIN },
	{ 0xFD008D, "i16x8.shr_u", form::NONE, 0, role::PLAIN },
	{ 0xFD008E, "i16x8.add", form::NONE, 0, role::PLAIN },
	{ 0xFD008F, "i16x8.add_sat_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0090, "i16x8.add_sat_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0091, "i16x8.sub", form::NONE, 0, role::PLAIN },
	{ 0xFD0092, "i16x8.sub_sat_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0093, "i16x8.sub_sat_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0094, "f64x2.nearest", form::NONE, 0, role::PLAIN },
	{ 0xFD0095, "i16x8.mul", form::NONE, 0, role::PLAIN },
	{ 0xFD0096, "i16x8.min_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0097, "i16x8.min_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0098, "i16x8.max_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0099, "i16x8.max_u", form::NONE, 0, role::PLAIN },
	{ 0xFD009B, "i16x8.avgr_u", form::NONE, 0, role::PLAIN },
	{ 0xFD009C, "i16x8.extmul_low_i8x16_s", form::NONE, 0, role::PLAIN },
	{ 0xFD009D, "i16x8.extmul_high_i8x16_s", form::NONE, 0, role::PLAIN },
	{ 0xFD009E, "i16x8.extmul_low_i8x16_u", form::NONE, 0, role::PLAIN },
	{ 0xFD009F, "i16x8.extmul_high_i8x16_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00A0, "i32x4.abs", form::NONE, 0, role::PLAIN },
	{ 0xFD00A1, "i32x4.neg", form::NONE, 0, role::PLAIN },
	{ 0xFD00A3, "i32x4.all_true", form::NONE, 0, role::PLAIN },
	{ 0xFD00A4, "i32x4.bitmask", form::NONE, 0, role::PLAIN },
	{ 0xFD00A7, "i32x4.extend_low_i16x8_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00A8, "i32x4.extend_high_i16x8_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00A9, "i32x4.extend_low_i16x8_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00AA, "i32x4.extend_high_i16x8_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00AB, "i32x4.shl", form::NONE, 0, role::PLAIN },
	{ 0xFD00AC, "i32x4.shr_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00AD, "i32x4.shr_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00AE, "i32x4.add", form::NONE, 0, role::PLAIN },
	{ 0xFD00B1, "i32x4.sub", form::NONE, 0, role::PLAIN },
	{ 0xFD00B5, "i32x4.mul", form::NONE, 0, role::PLAIN },
	{ 0xFD00B6, "i32x4.min_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00B7, "i32x4.min_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00B8, "i32x4.max_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00B9, "i32x4.max_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00BA, "i32x4.dot_i16x8_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00BC, "i32x4.extmul_low_i16x8_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00BD, "i32x4.extmul_high_i16x8_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00BE, "i32x4.extmul_low_i16x8_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00BF, "i32x4.extmul_high_i16x8_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00C0, "i64x2.abs", form::NONE, 0, role::PLAIN },
	{ 0xFD00C1, "i64x2.neg", form::NONE, 0, role::PLAIN },
	{ 0xFD00C3, "i64x2.all_true", form::NONE, 0, role::PLAIN },
	{ 0xFD00C4, "i64x2.bitmask", form::NONE, 0, role::PLAIN },
	{ 0xFD00C7, "i64x2.extend_low_i32x4_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00C8, "i64x2.extend_high_i32x4_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00C9, "i64x2.extend_low_i32x4_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00CA, "i64x2.extend_high_i32x4_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00CB, "i64x2.shl", form::NONE, 0, role::PLAIN },
	{ 0xFD00CC, "i64x2.shr_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00CD, "i64x2.shr_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00CE, "i64x2.add", form::NONE, 0, role::PLAIN },
	{ 0xFD00D1, "i64x2.sub", form::NONE, 0, role::PLAIN },
	{ 0xFD00D5, "i64x2.mul", form::NONE, 0, role::PLAIN },
	{ 0xFD00D6, "i64x2.eq", form::NONE, 0, role::PLAIN },
	{ 0xFD00D7, "i64x2.ne", form::NONE, 0, role::PLAIN },
	{ 0xFD00D8, "i64x2.lt_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00D9, "i64x2.gt_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00DA, "i64x2.le_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00DB, "i64x2.ge_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00DC, "i64x2.extmul_low_i32x4_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00DD, "i64x2.extmul_high_i32x4_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00DE, "i64x2.extmul_low_i32x4_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00DF, "i64x2.extmul_high_i32x4_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00E0, "f32x4.abs", form::NONE, 0, role::PLAIN },
	{ 0xFD00E1, "f32x4.neg", form::NONE, 0, role::PLAIN },
	{ 0xFD00E3, "f32x4.sqrt", form::NONE, 0, role::PLAIN },
	{ 0xFD00E4, "f32x4.add", form::NONE, 0, role::PLAIN },
	{ 0xFD00E5, "f32x4.sub", form::NONE, 0, role::PLAIN },
	{ 0xFD00E6, "f32x4.mul", form::NONE, 0, role::PLAIN },
	{ 0xFD00E7, "f32x4.div", form::NONE, 0, role::PLAIN },
	{ 0xFD00E8, "f32x4.min", form::NONE, 0, role::PLAIN },
	{ 0xFD00E9, "f32x4.max", form::NONE, 0, role::PLAIN },
	{ 0xFD00EA, "f32x4.pmin", form::NONE, 0, role::PLAIN },
	{ 0xFD00EB, "f32x4.pmax", form::NONE, 0, role::PLAIN },
	{ 0xFD00EC, "f64x2.abs", form::NONE, 0, role::PLAIN },
	{ 0xFD00ED, "f64x2.neg", form::NONE, 0, role::PLAIN },
	{ 0xFD00EF, "f64x2.sqrt", form::NONE, 0, role::PLAIN },
	{ 0xFD00F0, "f64x2.add", form::NONE, 0, role::PLAIN },
	{ 0xFD00F1, "f64x2.sub", form::NONE, 0, role::PLAIN },
	{ 0xFD00F2, "f64x2.mul", form::NONE, 0, role::PLAIN },
	{ 0xFD00F3, "f64x2.div", form::NONE, 0, role::PLAIN },
	{ 0xFD00F4, "f64x2.min", form::NONE, 0, role::PLAIN },
	{ 0xFD00F5, "f64x2.max", form::NONE, 0, role::PLAIN },
	{ 0xFD00F6, "f64x2.pmin", form::NONE, 0, role::PLAIN },
	{ 0xFD00F7, "f64x2.pmax", form::NONE, 0, role::PLAIN },
	{ 0xFD00F8, "i32x4.trunc_sat_f32x4_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00F9, "i32x4.trunc_sat_f32x4_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00FA, "f32x4.convert_i32x4_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00FB, "f32x4.convert_i32x4_u", form::NONE, 0, role::PLAIN },
	{ 0xFD00FC, "i32x4.trunc_sat_f64x2_s_zero", form::NONE, 0, role::PLAIN },
	{ 0xFD00FD, "i32x4.trunc_sat_f64x2_u_zero", form::NONE, 0, role::PLAIN },
	{ 0xFD00FE, "f64x2.convert_low_i32x4_s", form::NONE, 0, role::PLAIN },
	{ 0xFD00FF, "f64x2.convert_low_i32x4_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0100, "i8x16.relaxed_swizzle", form::NONE, 0, role::PLAIN },
	{ 0xFD0101, "i32x4.relaxed_trunc_f32x4_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0102, "i32x4.relaxed_trunc_f32x4_u", form::NONE, 0, role::PLAIN },
	{ 0xFD0103, "i32x4.relaxed_trunc_f64x2_s_zero", form::NONE, 0, role::PLAIN },
	{ 0xFD0104, "i32x4.relaxed_trunc_f64x2_u_zero", form::NONE, 0, role::PLAIN },
	{ 0xFD0105, "f32x4.relaxed_madd", form::NONE, 0, role::PLAIN },
	{ 0xFD0106, "f32x4.relaxed_nmadd", form::NONE, 0, role::PLAIN },
	{ 0xFD0107, "f64x2.relaxed_madd", form::NONE, 0, role::PLAIN },
	{ 0xFD0108, "f64x2.relaxed_nmadd", form::NONE, 0, role::PLAIN },
	{ 0xFD0109, "i8x16.relaxed_laneselect", form::NONE, 0, role::PLAIN },
	{ 0xFD010A, "i16x8.relaxed_laneselect", form::NONE, 0, role::PLAIN },
	{ 0xFD010B, "i32x4.relaxed_laneselect", form::NONE, 0, role::PLAIN },
	{ 0xFD010C, "i64x2.relaxed_laneselect", form::NONE, 0, role::PLAIN },
	{ 0xFD010D, "f32x4.relaxed_min", form::NONE, 0, role::PLAIN },
	{ 0xFD010E, "f32x4.relaxed_max", form::NONE, 0, role::PLAIN },
	{ 0xFD010F, "f64x2.relaxed_min", form::NONE, 0, role::PLAIN },
	{ 0xFD0110, "f64x2.relaxed_max", form::NONE, 0, role::PLAIN },
	{ 0xFD0111, "i16x8.relaxed_q15mulr_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0112, "i16x8.relaxed_dot_i8x16_i7x16_s", form::NONE, 0, role::PLAIN },
	{ 0xFD0113, "i32x4.relaxed_dot_i8x16_i7x16_add_s", form::NONE, 0, role::PLAIN },
	{ 0xFE0000, "memory.atomic.notify", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0001, "memory.atomic.wait32", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0002, "memory.atomic.wait64", form::MEMARG, 3, role::PLAIN },
	{ 0xFE0003, "atomic.fence", form::FENCE, 0, role::PLAIN },
	{ 0xFE0010, "i32.atomic.load", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0011, "i64.atomic.load", form::MEMARG, 3, role::PLAIN },
	{ 0xFE0012, "i32.atomic.load8_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE0013, "i32.atomic.load16_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0014, "i64.atomic.load8_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE0015, "i64.atomic.load16_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0016, "i64.atomic.load32_u", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0017, "i32.atomic.store", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0018, "i64.atomic.store", form::MEMARG, 3, role::PLAIN },
	{ 0xFE0019, "i32.atomic.store8", form::MEMARG, 0, role::PLAIN },
	{ 0xFE001A, "i32.atomic.store16", form::MEMARG, 1, role::PLAIN },
	{ 0xFE001B, "i64.atomic.store8", form::MEMARG, 0, role::PLAIN },
	{ 0xFE001C, "i64.atomic.store16", form::MEMARG, 1, role::PLAIN },
	{ 0xFE001D, "i64.atomic.store32", form::MEMARG, 2, role::PLAIN },
	{ 0xFE001E, "i32.atomic.rmw.add", form::MEMARG, 2, role::PLAIN },
	{ 0xFE001F, "i64.atomic.rmw.add", form::MEMARG, 3, role::PLAIN },
	{ 0xFE0020, "i32.atomic.rmw8.add_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE0021, "i32.atomic.rmw16.add_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0022, "i64.atomic.rmw8.add_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE0023, "i64.atomic.rmw16.add_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0024, "i64.atomic.rmw32.add_u", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0025, "i32.atomic.rmw.sub", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0026, "i64.atomic.rmw.sub", form::MEMARG, 3, role::PLAIN },
	{ 0xFE0027, "i32.atomic.rmw8.sub_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE0028, "i32.atomic.rmw16.sub_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0029, "i64.atomic.rmw8.sub_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE002A, "i64.atomic.rmw16.sub_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE002B, "i64.atomic.rmw32.sub_u", form::MEMARG, 2, role::PLAIN },
	{ 0xFE002C, "i32.atomic.rmw.and", form::MEMARG, 2, role::PLAIN },
	{ 0xFE002D, "i64.atomic.rmw.and", form::MEMARG, 3, role::PLAIN },
	{ 0xFE002E, "i32.atomic.rmw8.and_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE002F, "i32.atomic.rmw16.and_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0030, "i64.atomic.rmw8.and_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE0031, "i64.atomic.rmw16.and_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0032, "i64.atomic.rmw32.and_u", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0033, "i32.atomic.rmw.or", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0034, "i64.atomic.rmw.or", form::MEMARG, 3, role::PLAIN },
	{ 0xFE0035, "i32.atomic.rmw8.or_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE0036, "i32.atomic.rmw16.or_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0037, "i64.atomic.rmw8.or_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE0038, "i64.atomic.rmw16.or_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0039, "i64.atomic.rmw32.or_u", form::MEMARG, 2, role::PLAIN },
	{ 0xFE003A, "i32.atomic.rmw.xor", form::MEMARG, 2, role::PLAIN },
	{ 0xFE003B, "i64.atomic.rmw.xor", form::MEMARG, 3, role::PLAIN },
	{ 0xFE003C, "i32.atomic.rmw8.xor_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE003D, "i32.atomic.rmw16.xor_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE003E, "i64.atomic.rmw8.xor_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE003F, "i64.atomic.rmw16.xor_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0040, "i64.atomic.rmw32.xor_u", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0041, "i32.atomic.rmw.xchg", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0042, "i64.atomic.rmw.xchg", form::MEMARG, 3, role::PLAIN },
	{ 0xFE0043, "i32.atomic.rmw8.xchg_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE0044, "i32.atomic.rmw16.xchg_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0045, "i64.atomic.rmw8.xchg_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE0046, "i64.atomic.rmw16.xchg_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE0047, "i64.atomic.rmw32.xchg_u", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0048, "i32.atomic.rmw.cmpxchg", form::MEMARG, 2, role::PLAIN },
	{ 0xFE0049, "i64.atomic.rmw.cmpxchg", form::MEMARG, 3, role::PLAIN },
	{ 0xFE004A, "i32.atomic.rmw8.cmpxchg_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE004B, "i32.atomic.rmw16.cmpxchg_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE004C, "i64.atomic.rmw8.cmpxchg_u", form::MEMARG, 0, role::PLAIN },
	{ 0xFE004D, "i64.atomic.rmw16.cmpxchg_u", form::MEMARG, 1, role::PLAIN },
	{ 0xFE004E, "i64.atomic.rmw32.cmpxchg_u", form::MEMARG, 2, role::PLAIN },
};

const int32_t wasm::opcode_count = static_cast < int32_t > ( sizeof ( opcodes ) / sizeof ( opcodes [ 0 ] ) );

bool wasm::read_index ( const uint8_t* bytes, uint64_t size, uint64_t& at, operand& out, kind type ) {

	out.type = type;
	out.at = static_cast < uint32_t > ( at );

	return base::read_u32 ( bytes, size, at, out.index );

}

bool wasm::read_memarg ( const uint8_t* bytes, uint64_t size, uint64_t& at, uint8_t natural, operand& out ) {

	uint32_t flags = 0;
	uint64_t offset = 0;

	out.type = kind::MEMARG;
	out.at = static_cast < uint32_t > ( at );

	if ( !base::read_u32 ( bytes, size, at, flags ) )
		return false;

	if ( flags & 0x40 ) {

		if ( !base::read_u32 ( bytes, size, at, out.index ) )
			return false;

		flags &= ~0x40u;

	}

	if ( flags > 16 || !base::read_unsigned ( bytes, size, at, offset ) )
		return false;

	out.value = static_cast < int64_t > ( offset );
	out.extra = flags;
	out.count = natural;

	return true;

}

bool wasm::read_block ( const uint8_t* bytes, uint64_t size, uint64_t& at, operand& out ) {

	out.type = kind::BLOCK;
	out.at = static_cast < uint32_t > ( at );

	if ( at >= size )
		return false;

	uint8_t first = bytes [ at ];

	if ( first == 0x63 || first == 0x64 ) {

		int64_t heap = 0;

		at++;

		if ( !base::read_signed ( bytes, size, at, heap, 33 ) )
			return false;

		out.value = first == 0x63 ? -0x1D : -0x1C;
		out.extra = static_cast < uint64_t > ( heap );

		return true;

	}

	return base::read_signed ( bytes, size, at, out.value, 33 );

}

const wasm::opcode_info* wasm::find_opcode ( uint32_t code ) {

	int32_t low = 0;
	int32_t high = opcode_count - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint32_t value = opcodes [ middle ].code;

		if ( value == code )
			return &opcodes [ middle ];

		if ( value < code )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

bool wasm::read_value_type ( const uint8_t* bytes, uint64_t size, uint64_t& at, int64_t& value ) {

	int64_t heap = 0;

	return read_typed ( bytes, size, at, value, heap );

}

bool wasm::read_typed ( const uint8_t* bytes, uint64_t size, uint64_t& at, int64_t& value, int64_t& heap ) {

	heap = 0;

	if ( at >= size )
		return false;

	uint8_t first = bytes [ at ];

	if ( first == 0x63 || first == 0x64 ) {

		at++;

		if ( !base::read_signed ( bytes, size, at, heap, 33 ) )
			return false;

		value = first == 0x63 ? -0x1D : -0x1C;

		return true;

	}

	return base::read_signed ( bytes, size, at, value, 33 );

}

bool wasm::read_heap ( const uint8_t* bytes, uint64_t size, uint64_t& at, operand& out, bool nullable ) {

	out.type = kind::REFTYPE;
	out.at = static_cast < uint32_t > ( at );
	out.extra = nullable ? 1 : 0;

	return base::read_signed ( bytes, size, at, out.value, 33 );

}

bool wasm::structured ( role kind ) {

	return kind == role::BLOCK || kind == role::LOOP || kind == role::IF || kind == role::TRY || kind == role::TRY_TABLE;

}

bool wasm::decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out ) {

	out = instruction ( );
	out.address = address;
	out.bytes = bytes;

	if ( !size )
		return false;

	uint64_t at = 1;
	uint32_t code = bytes [ 0 ];

	if ( code == 0xFB || code == 0xFC || code == 0xFD || code == 0xFE ) {

		uint32_t sub = 0;

		if ( !base::read_u32 ( bytes, size, at, sub ) || sub > 0xFFFF )
			return false;

		code = ( code << 16 ) | sub;

	}

	const opcode_info* info = find_opcode ( code );

	if ( !info )
		return false;

	operand* ops = out.operands;
	bool ok = true;

	switch ( info->shape ) {

		case form::NONE:
			break;

		case form::BLOCK:
			ok = read_block ( bytes, size, at, ops [ 0 ] );
			out.count = 1;
			break;

		case form::DEPTH:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::DEPTH );
			out.count = 1;
			break;

		case form::TABLE_BRANCH: {

			uint32_t total = 0;

			ops [ 0 ].type = kind::TARGETS;

			if ( !base::read_u32 ( bytes, size, at, total ) || total > 0x100000 ) {

				ok = false;

				break;

			}

			ops [ 0 ].at = static_cast < uint32_t > ( at );
			ops [ 0 ].count = total;

			for ( uint32_t i = 0; i < total && ok; i++ ) {

				uint32_t depth = 0;

				ok = base::read_u32 ( bytes, size, at, depth );

			}

			ok = ok && read_index ( bytes, size, at, ops [ 1 ], kind::DEPTH );
			out.count = 1;

			break;

		}

		case form::FUNCTION:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::FUNCTION );
			out.count = 1;
			break;

		case form::INDIRECT:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::TYPE ) && read_index ( bytes, size, at, ops [ 1 ], kind::TABLE );
			out.count = 2;
			break;

		case form::TYPE:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::TYPE );
			out.count = 1;
			break;

		case form::LOCAL:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::LOCAL );
			out.count = 1;
			break;

		case form::GLOBAL:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::GLOBAL );
			out.count = 1;
			break;

		case form::TABLE:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::TABLE );
			out.count = 1;
			break;

		case form::TWO_TABLES:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::TABLE ) && read_index ( bytes, size, at, ops [ 1 ], kind::TABLE );
			out.count = 2;
			break;

		case form::ELEM_TABLE:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::ELEM ) && read_index ( bytes, size, at, ops [ 1 ], kind::TABLE );
			out.count = 2;
			break;

		case form::ELEM:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::ELEM );
			out.count = 1;
			break;

		case form::DATA_MEMORY:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::DATA ) && read_index ( bytes, size, at, ops [ 1 ], kind::MEMORY );
			out.count = 2;
			break;

		case form::DATA:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::DATA );
			out.count = 1;
			break;

		case form::MEMORY:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::MEMORY );
			out.count = 1;
			break;

		case form::TWO_MEMORIES:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::MEMORY ) && read_index ( bytes, size, at, ops [ 1 ], kind::MEMORY );
			out.count = 2;
			break;

		case form::MEMARG:
			ok = read_memarg ( bytes, size, at, info->align, ops [ 0 ] );
			out.count = 1;
			break;

		case form::MEMARG_LANE:
			ok = read_memarg ( bytes, size, at, info->align, ops [ 0 ] ) && at < size;

			if ( ok ) {

				ops [ 1 ].type = kind::LANE;
				ops [ 1 ].at = static_cast < uint32_t > ( at );
				ops [ 1 ].value = bytes [ at++ ];

			}

			out.count = 2;

			break;

		case form::I32:
			ops [ 0 ].type = kind::I32;
			ops [ 0 ].at = static_cast < uint32_t > ( at );
			ok = base::read_signed ( bytes, size, at, ops [ 0 ].value, 32 );
			out.count = 1;
			break;

		case form::I64:
			ops [ 0 ].type = kind::I64;
			ops [ 0 ].at = static_cast < uint32_t > ( at );
			ok = base::read_signed ( bytes, size, at, ops [ 0 ].value, 64 );
			out.count = 1;
			break;

		case form::F32:
		case form::F64: {

			uint32_t width = info->shape == form::F32 ? 4 : 8;

			ops [ 0 ].type = info->shape == form::F32 ? kind::F32 : kind::F64;
			ops [ 0 ].at = static_cast < uint32_t > ( at );
			ok = at + width <= size;

			for ( uint32_t i = 0; ok && i < width; i++ )
				ops [ 0 ].extra |= static_cast < uint64_t > ( bytes [ at + i ] ) << ( i * 8 );

			at += width;
			out.count = 1;

			break;

		}

		case form::SELECT: {

			uint32_t total = 0;

			ops [ 0 ].type = kind::VALUES;
			ok = base::read_u32 ( bytes, size, at, total ) && total <= 16;
			ops [ 0 ].at = static_cast < uint32_t > ( at );
			ops [ 0 ].count = total;

			for ( uint32_t i = 0; ok && i < total; i++ ) {

				int64_t value = 0;

				ok = read_value_type ( bytes, size, at, value );

			}

			out.count = 1;

			break;

		}

		case form::HEAP:
			ops [ 0 ].type = kind::HEAP;
			ops [ 0 ].at = static_cast < uint32_t > ( at );
			ok = base::read_signed ( bytes, size, at, ops [ 0 ].value, 33 );
			out.count = 1;
			break;

		case form::LANE:
			ok = at < size;

			if ( ok ) {

				ops [ 0 ].type = kind::LANE;
				ops [ 0 ].at = static_cast < uint32_t > ( at );
				ops [ 0 ].value = bytes [ at++ ];

			}

			out.count = 1;

			break;

		case form::V128:
		case form::SHUFFLE:
			ok = at + 16 <= size;
			ops [ 0 ].type = info->shape == form::V128 ? kind::V128 : kind::SHUFFLE;
			ops [ 0 ].at = static_cast < uint32_t > ( at );
			at += 16;
			out.count = 1;
			break;

		case form::TAG:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::TAG );
			out.count = 1;
			break;

		case form::TRY_TABLE: {

			uint32_t total = 0;

			ok = read_block ( bytes, size, at, ops [ 0 ] ) && base::read_u32 ( bytes, size, at, total ) && total <= 0x10000;
			ops [ 1 ].type = kind::CATCHES;
			ops [ 1 ].at = static_cast < uint32_t > ( at );
			ops [ 1 ].count = total;

			for ( uint32_t i = 0; ok && i < total; i++ ) {

				uint8_t clause = at < size ? bytes [ at ] : 0xFF;
				uint32_t value = 0;

				at++;

				if ( clause > 3 ) {

					ok = false;

					break;

				}

				if ( clause < 2 )
					ok = base::read_u32 ( bytes, size, at, value );

				ok = ok && base::read_u32 ( bytes, size, at, value );

			}

			out.count = 2;

			break;

		}

		case form::FENCE:
			ok = at < size && bytes [ at ] == 0;
			at++;
			break;

		case form::TYPEDEF:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::TYPEDEF );
			out.count = 1;
			break;

		case form::TYPE_FIELD:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::TYPEDEF ) && read_index ( bytes, size, at, ops [ 1 ], kind::FIELD );
			ops [ 1 ].extra = ops [ 0 ].index;
			out.count = 2;
			break;

		case form::TYPE_COUNT:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::TYPEDEF ) && read_index ( bytes, size, at, ops [ 1 ], kind::NUMBER );
			out.count = 2;
			break;

		case form::TYPE_DATA:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::TYPEDEF ) && read_index ( bytes, size, at, ops [ 1 ], kind::DATA );
			out.count = 2;
			break;

		case form::TYPE_ELEM:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::TYPEDEF ) && read_index ( bytes, size, at, ops [ 1 ], kind::ELEM );
			out.count = 2;
			break;

		case form::TWO_TYPES:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::TYPEDEF ) && read_index ( bytes, size, at, ops [ 1 ], kind::TYPEDEF );
			out.count = 2;
			break;

		case form::REF_TYPE:
			ok = read_heap ( bytes, size, at, ops [ 0 ], info->align != 0 );
			out.count = 1;
			break;

		case form::CAST_BRANCH: {

			uint8_t flags = at < size ? bytes [ at ] : 0xFF;

			at++;
			ok = flags <= 3 && read_index ( bytes, size, at, ops [ 0 ], kind::DEPTH ) && read_heap ( bytes, size, at, ops [ 1 ], ( flags & 1 ) != 0 ) && read_heap ( bytes, size, at, ops [ 2 ], ( flags & 2 ) != 0 );
			out.count = 3;

			break;

		}

		case form::STRING:
			ok = read_index ( bytes, size, at, ops [ 0 ], kind::STRING );
			out.count = 1;
			break;

	}

	if ( !ok || at > size )
		return false;

	out.name = info->name;
	out.opcode = code;
	out.kind = info->kind;
	out.length = static_cast < uint32_t > ( at );

	switch ( info->kind ) {

		case role::BREAK:
		case role::ELSE:
		case role::TAIL:
			out.control = flow::JUMP;
			break;

		case role::BREAK_IF:
		case role::IF:
			out.control = flow::BRANCH;
			break;

		case role::BREAK_TABLE:
			out.control = flow::JUMP;
			break;

		case role::RETURN:
			out.control = flow::RETURN;
			break;

		case role::CALL:
			out.control = flow::CALL;
			break;

		case role::STOP:
			out.control = flow::STOP;
			break;

		default:
			break;

	}

	return true;

}

bool wasm::decode_locals ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out ) {

	out = instruction ( );
	out.address = address;
	out.bytes = bytes;

	uint64_t at = 0;
	uint32_t body = 0;
	uint32_t groups = 0;

	if ( !base::read_u32 ( bytes, size, at, body ) || at + body > size )
		return false;

	uint64_t end = at + body;

	if ( !base::read_u32 ( bytes, end, at, groups ) || groups > 0x100000 )
		return false;

	operand& item = out.operands [ 0 ];

	item.type = kind::VALUES;
	item.at = static_cast < uint32_t > ( at );
	item.count = groups;
	item.extra = end;

	for ( uint32_t i = 0; i < groups; i++ ) {

		uint32_t repeat = 0;
		int64_t value = 0;

		if ( !base::read_u32 ( bytes, end, at, repeat ) || !read_value_type ( bytes, end, at, value ) )
			return false;

	}

	out.name = ".local";
	out.kind = role::LOCALS;
	out.count = groups ? 1 : 0;
	out.length = static_cast < uint32_t > ( at );

	return true;

}
