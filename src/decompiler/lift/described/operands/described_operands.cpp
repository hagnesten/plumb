#include "decompiler/lift/described/operands/described_operands.h"
#include "decompiler/lift/described/assignment/described_assignment.h"
#include "isa/words/words.h"

bool decompiler::described_operand ( const dcpu& cpu, const char* text, int32_t length, doperand& out ) {

	while ( length > 0 && *text == ' ' ) {

		text++;
		length--;

	}

	while ( length > 0 && text [ length - 1 ] == ' ' )
		length--;

	out = doperand ( );

	if ( length <= 0 )
		return false;

	if ( cpu.pointers ) {

		int32_t at = text [ 0 ] == '-' ? 1 : 0;

		for ( int32_t p = 0; p < 3 && at < length; p++ ) {

			const char* name = cpu.pointers [ p ];

			if ( !name || text [ at ] != name [ 0 ] || ( at + 1 < length && text [ at + 1 ] != '+' ) )
				continue;

			out.kind = dkind::MEM;
			out.reg = cpu.pointer_base + 2 * p;
			out.pre = at == 1;

			if ( at + 2 == length )
				out.post = true;
			else if ( at + 2 < length ) {

				char number [ 32 ];
				int32_t n = 0;

				for ( int32_t i = at + 2; i < length && n < 31; i++ )
					number [ n++ ] = text [ i ];

				number [ n ] = 0;

				const char* cursor = number;
				int64_t value = 0;

				if ( !::isa::take_value ( cursor, value ) || *cursor )
					return false;

				out.value = value;

			}

			return true;

		}

	}

	if ( text [ 0 ] == '-' && length > 3 && text [ 1 ] == '(' && text [ length - 1 ] == ')' ) {

		int32_t reg = described_register ( cpu, text + 2, length - 3 );

		if ( reg < 0 )
			return false;

		out.kind = dkind::MEM;
		out.reg = reg;
		out.pre = true;

		return true;

	}

	if ( text [ 0 ] == '(' && length > 2 ) {

		int32_t close = 1;

		while ( close < length && text [ close ] != ')' )
			close++;

		if ( close >= length )
			return false;

		const char* tail = text + close + 1;
		int32_t tail_length = length - close - 1;
		int32_t comma = 1;

		while ( comma < close && text [ comma ] != ',' )
			comma++;

		if ( comma == close ) {

			int32_t reg = described_register ( cpu, text + 1, close - 1 );

			if ( reg >= 0 && ( tail_length == 0 || ( tail_length == 1 && tail [ 0 ] == '+' ) ) ) {

				out.kind = dkind::MEM;
				out.reg = reg;
				out.post = tail_length == 1;

				return true;

			}

			int32_t sign_at = 2;

			while ( sign_at < close && text [ sign_at ] != '+' && text [ sign_at ] != '-' )
				sign_at++;

			int32_t indexed = sign_at < close && tail_length == 0 ? described_register ( cpu, text + 1, sign_at - 1 ) : -1;

			if ( indexed >= 0 ) {

				char offset [ 32 ];
				int32_t m = 0;
				int64_t amount = 0;

				for ( int32_t i = sign_at + 1; i < close && m < 31; i++ )
					offset [ m++ ] = text [ i ];

				offset [ m ] = 0;

				const char* cursor = offset;

				if ( m && ::isa::take_value ( cursor, amount ) && !*cursor ) {

					out.kind = dkind::MEM;
					out.reg = indexed;
					out.value = text [ sign_at ] == '-' ? -amount : amount;

					return true;

				}

			}

			char number [ 32 ];
			int32_t n = 0;
			int64_t value = 0;

			for ( int32_t i = 1; i < close && n < 31; i++ )
				number [ n++ ] = text [ i ];

			number [ n ] = 0;

			const char* at = number;

			if ( ::isa::take_value ( at, value ) && !*at ) {

				out.kind = dkind::MEM;
				out.reg = -1;
				out.value = value;

				return true;

			}

			out.kind = dkind::OTHER;

			return true;

		}

		int32_t second = comma + 1;
		int32_t second_end = second;

		while ( second_end < close && text [ second_end ] != ',' )
			second_end++;

		if ( second_end != close || tail_length ) {

			out.kind = dkind::OTHER;

			return true;

		}

		char number [ 32 ];
		int32_t n = 0;
		int64_t value = 0;

		for ( int32_t i = 1; i < comma && n < 31; i++ )
			number [ n++ ] = text [ i ];

		number [ n ] = 0;

		const char* at = number;

		if ( !::isa::take_value ( at, value ) || *at ) {

			out.kind = dkind::OTHER;

			return true;

		}

		if ( close - second == 2 && text [ second ] == 'p' && text [ second + 1 ] == 'c' ) {

			out.kind = dkind::MEM;
			out.reg = -1;
			out.value = value;
			out.hashed = true;

			return true;

		}

		int32_t base = described_register ( cpu, text + second, close - second );

		if ( base < 0 ) {

			out.kind = dkind::OTHER;

			return true;

		}

		out.kind = dkind::MEM;
		out.reg = base;
		out.value = value;

		return true;

	}

	if ( length > 1 ) {

		uint64_t mask = 0;
		int32_t piece = 0;
		bool listed = true;
		bool separated = false;

		for ( int32_t i = 0; i <= length && listed; i++ ) {

			if ( i < length && text [ i ] != '/' )
				continue;

			int32_t dash = piece;

			while ( dash < i && text [ dash ] != '-' )
				dash++;

			int32_t first = described_register ( cpu, text + piece, dash - piece );
			int32_t last = dash < i ? described_register ( cpu, text + dash + 1, i - dash - 1 ) : first;

			if ( first < 0 || last < first )
				listed = false;
			else {

				for ( int32_t r = first; r <= last && r < 64; r++ )
					mask |= 1ull << r;

			}

			separated = separated || dash < i || i < length;
			piece = i + 1;

		}

		if ( listed && separated ) {

			out.kind = dkind::LIST;
			out.value = static_cast < int64_t > ( mask );

			return true;

		}

	}

	if ( text [ 0 ] == '@' && length > 3 && text [ 1 ] == '(' && text [ length - 1 ] == ')' ) {

		int32_t comma = 2;

		while ( comma < length - 1 && text [ comma ] != ',' )
			comma++;

		if ( comma >= length - 1 )
			return false;

		int32_t after = comma + 1;

		while ( after < length - 1 && text [ after ] == ' ' )
			after++;

		int32_t base = described_register ( cpu, text + after, length - after - 1 );
		int32_t first = described_register ( cpu, text + 2, comma - 2 );

		if ( base < 0 )
			return false;

		out.kind = dkind::MEM;
		out.reg = base;

		if ( first >= 0 ) {

			out.index = first;

			return true;

		}

		char number [ 32 ];
		int32_t n = 0;
		int64_t value = 0;

		for ( int32_t i = 2; i < comma && n < 31; i++ )
			number [ n++ ] = text [ i ];

		number [ n ] = 0;

		const char* at = number;

		if ( !::isa::take_value ( at, value ) || *at )
			return false;

		out.value = value;

		return true;

	}

	if ( text [ 0 ] == '@' && text [ 1 ] == '-' && length > 2 ) {

		int32_t reg = described_register ( cpu, text + 2, length - 2 );

		if ( reg < 0 )
			return false;

		out.kind = dkind::MEM;
		out.reg = reg;
		out.pre = true;

		return true;

	}

	if ( text [ 0 ] == '@' && length > 1 ) {

		bool post = text [ length - 1 ] == '+';
		int32_t reg = described_register ( cpu, text + 1, length - 1 - ( post ? 1 : 0 ) );

		if ( reg < 0 )
			return false;

		out.kind = dkind::MEM;
		out.reg = reg;
		out.post = post;

		return true;

	}

	if ( text [ 0 ] == '&' && length > 1 ) {

		char number [ 32 ];
		int32_t n = 0;
		int64_t value = 0;

		for ( int32_t i = 1; i < length && n < 31; i++ )
			number [ n++ ] = text [ i ];

		number [ n ] = 0;

		const char* at = number;

		if ( !::isa::take_value ( at, value ) || *at )
			return false;

		out.kind = dkind::MEM;
		out.reg = -1;
		out.value = value;

		return true;

	}

	if ( length > 5 && text [ 0 ] == '%' && ( text [ 1 ] == 'h' || text [ 1 ] == 'l' ) && text [ 3 ] == '(' && text [ length - 1 ] == ')' ) {

		char number [ 32 ];
		int32_t n = 0;
		int64_t value = 0;

		for ( int32_t i = 4; i < length - 1 && n < 31; i++ )
			number [ n++ ] = text [ i ];

		number [ n ] = 0;

		const char* at = number;

		if ( !::isa::take_value ( at, value ) || *at )
			return false;

		out.kind = dkind::IMM;
		out.value = text [ 1 ] == 'l' ? ( value & 0x3FF ) : value;
		out.hashed = true;

		return true;

	}

	if ( text [ 0 ] != '[' && text [ length - 1 ] == ']' ) {

		int32_t open = 0;

		while ( open < length && text [ open ] != '[' )
			open++;

		int32_t base = open < length ? described_register ( cpu, text + open + 1, length - open - 2 ) : -1;

		if ( base >= 0 ) {

			char number [ 32 ];
			int32_t n = 0;
			int64_t value = 0;

			for ( int32_t i = 0; i < open && n < 31; i++ )
				number [ n++ ] = text [ i ];

			number [ n ] = 0;

			const char* at = number;

			if ( !::isa::take_value ( at, value ) || *at )
				return false;

			out.kind = dkind::MEM;
			out.reg = base;
			out.value = value;

			return true;

		}

	}

	if ( text [ 0 ] == '[' ) {

		int32_t close = 1;

		while ( close < length && text [ close ] != ']' )
			close++;

		int32_t from = 1;
		int32_t to = close;
		bool pre = from < to && text [ from ] == '+';
		bool post = to > from && ( text [ to - 1 ] == '+' || text [ to - 1 ] == '-' );
		bool down = post && text [ to - 1 ] == '-';

		if ( pre )
			from++;

		if ( post )
			to--;

		int32_t base = close < length && to > from ? described_register ( cpu, text + from, to - from ) : -1;

		if ( base < 0 && close == length - 1 && !pre && !post ) {

			char number [ 32 ];
			int32_t n = 0;
			int64_t value = 0;

			for ( int32_t i = 1; i < close && n < 31; i++ )
				number [ n++ ] = text [ i ];

			number [ n ] = 0;

			const char* at = number;

			if ( n && ::isa::take_value ( at, value ) && !*at ) {

				out.kind = dkind::MEM;
				out.reg = -1;
				out.value = value;

				return true;

			}

		}

		if ( base >= 0 && down && close == length - 1 ) {

			out.kind = dkind::MEM;
			out.reg = base;
			out.post = true;
			out.step = -1;

			return true;

		}

		if ( base >= 0 && ( close < length - 1 || pre || post ) ) {

			int64_t value = 0;

			if ( close < length - 1 ) {

				char number [ 32 ];
				int32_t n = 0;

				for ( int32_t i = close + 1; i < length && n < 31; i++ )
					number [ n++ ] = text [ i ];

				number [ n ] = 0;

				const char* at = number;

				if ( !::isa::take_value ( at, value ) || *at )
					return false;

			}

			out.kind = dkind::MEM;
			out.reg = base;
			out.pre = pre;
			out.post = post;

			if ( pre || post )
				out.step = value;
			else
				out.value = value;

			return true;

		}

	}

	if ( text [ 0 ] == '[' && text [ length - 1 ] == ']' ) {

		int32_t comma = 1;

		while ( comma < length - 1 && text [ comma ] != ',' )
			comma++;

		if ( comma < length - 1 ) {

			int32_t first_end = comma;

			while ( first_end > 1 && text [ first_end - 1 ] == ' ' )
				first_end--;

			int32_t second = comma + 1;

			while ( second < length - 1 && text [ second ] == ' ' )
				second++;

			int32_t base = described_register ( cpu, text + 1, first_end - 1 );
			int32_t index = described_register ( cpu, text + second, length - 1 - second );

			if ( base < 0 )
				return false;

			out.kind = dkind::MEM;
			out.reg = base;

			if ( index >= 0 ) {

				out.index = index;

				return true;

			}

			char number [ 32 ];
			int32_t n = 0;
			int64_t value = 0;

			for ( int32_t i = second; i < length - 1 && n < 31; i++ )
				number [ n++ ] = text [ i ];

			number [ n ] = 0;

			const char* at = number;

			if ( !::isa::take_value ( at, value ) || *at )
				return false;

			out.value = value;

			return true;

		}

		int32_t k = 1;

		while ( k < length - 1 && text [ k ] != '+' && text [ k ] != '-' && text [ k ] != ']' )
			k++;

		int32_t reg = described_register ( cpu, text + 1, k - 1 );

		if ( reg < 0 )
			return false;

		out.kind = dkind::MEM;
		out.reg = reg;

		if ( k < length - 1 && text [ k ] == '+' ) {

			int32_t second = described_register ( cpu, text + k + 1, length - k - 2 );

			if ( second >= 0 ) {

				out.index = second;

				return true;

			}

		}

		if ( k < length - 1 ) {

			bool negative = text [ k ] == '-';
			char number [ 32 ];
			int32_t n = 0;

			for ( int32_t i = k + 1; i < length - 1 && n < 31; i++ )
				number [ n++ ] = text [ i ];

			number [ n ] = 0;

			const char* at = number;
			int64_t value = 0;

			if ( !::isa::take_value ( at, value ) || *at )
				return false;

			out.value = negative ? -value : value;

		}

		return true;

	}

	if ( text [ length - 1 ] == ')' ) {

		int32_t open = length - 2;

		while ( open >= 0 && text [ open ] != '(' )
			open--;

		int32_t base = open >= 0 ? described_register ( cpu, text + open + 1, length - open - 2 ) : -1;
		int32_t index = -1;

		if ( base < 0 && open >= 0 ) {

			int32_t comma = open + 1;

			while ( comma < length - 1 && text [ comma ] != ',' )
				comma++;

			if ( comma < length - 1 ) {

				index = described_register ( cpu, text + open + 1, comma - open - 1 );
				base = described_register ( cpu, text + comma + 1, length - comma - 2 );

				if ( index < 0 )
					base = -1;

			}

		}

		if ( base >= 0 ) {

			char number [ 32 ];
			int32_t n = 0;
			int64_t value = 0;

			for ( int32_t i = 0; i < open && n < 31; i++ )
				number [ n++ ] = text [ i ];

			number [ n ] = 0;

			const char* at = number;

			if ( n && ( !::isa::take_value ( at, value ) || *at ) )
				return false;

			out.kind = dkind::MEM;
			out.reg = base;
			out.index = index;
			out.value = value;

			return true;

		}

	}

	int32_t reg = described_register ( cpu, text, length );

	if ( reg >= 0 ) {

		out.kind = dkind::REG;
		out.reg = reg;

		return true;

	}

	char number [ 32 ];
	int32_t n = 0;

	for ( int32_t i = 0; i < length && n < 31; i++ )
		number [ n++ ] = text [ i ];

	number [ n ] = 0;

	const char* at = number;
	int64_t value = 0;

	if ( n < length || !::isa::take_value ( at, value ) || *at ) {

		out.kind = dkind::OTHER;

		return true;

	}

	out.kind = dkind::IMM;
	out.value = value;
	out.hashed = text [ 0 ] == '#';

	return true;

}

bool decompiler::described_parse ( const dcpu& cpu, const ::isa::instruction& ins, dins& out ) {

	char text [ 160 ];
	int32_t total = ::isa::instruction_text ( ins, text, 160 );
	int32_t start = 0;

	out = dins ( );
	out.raw = ins;
	out.address = ins.address;
	out.length = ins.length;
	out.control = ins.control;
	out.direct = ins.direct;
	out.target = ins.target;
	out.rule = described_rule ( cpu, ins.name );

	if ( !out.rule ) {

		char bare [ ::isa::name_room ];
		int32_t n = 0;

		while ( ins.name [ n ] && ins.name [ n ] != ',' && n < ::isa::name_room - 1 ) {

			bare [ n ] = ins.name [ n ];
			n++;

		}

		bare [ n ] = 0;

		if ( ins.name [ n ] == ',' )
			out.rule = described_rule ( cpu, bare );

		if ( !out.rule && n > 2 && bare [ n - 2 ] == '.' && bare [ n - 1 ] == 'f' ) {

			bare [ n - 2 ] = 0;
			out.rule = described_rule ( cpu, bare );
			out.sets_flags = out.rule != nullptr;
			bare [ n - 2 ] = '.';

		}

		int32_t dot = n - 1;

		while ( !out.rule && dot > 0 && bare [ dot ] != '.' )
			dot--;

		if ( !out.rule && dot > 0 && ( ins.control == ::isa::flow::BRANCH || ins.control == ::isa::flow::JUMP || ins.control == ::isa::flow::CALL ) ) {

			bare [ dot ] = 0;
			out.rule = described_rule ( cpu, bare );

		}

	}

	while ( ins.name [ start ] && start < total )
		start++;

	while ( start < total && text [ start ] == ' ' )
		start++;

	if ( cpu.assignment_syntax ) {

		char key [ 48 ];
		char body [ 160 ];

		if ( described_assignment ( text, total, key, 48, body, 160 ) ) {

			out.rule = described_rule ( cpu, key );
			total = 0;

			while ( body [ total ] && total < 159 ) {

				text [ total ] = body [ total ];
				total++;

			}

			text [ total ] = 0;
			start = 0;

		}

	}

	int32_t depth = 0;
	int32_t piece = start;

	for ( int32_t i = start; i <= total; i++ ) {

		char c = i < total ? text [ i ] : ',';

		if ( c == '[' || c == '(' )
			depth++;
		else if ( c == ']' || c == ')' )
			depth--;

		if ( c != ',' || depth > 0 )
			continue;

		if ( i > piece ) {

			if ( out.count >= described_operand_room )
				return false;

			described_operand ( cpu, text + piece, i - piece, out.ops [ out.count ] );

			if ( out.ops [ out.count ].kind != dkind::NONE )
				out.count++;

		}

		piece = i + 1;

	}

	if ( cpu.operand_rules ) {

		char key [ ::isa::name_room + 16 ];
		int32_t n = 0;

		while ( ins.name [ n ] && n < ::isa::name_room - 1 ) {

			key [ n ] = ins.name [ n ];
			n++;

		}

		key [ n++ ] = ' ';

		for ( int32_t i = start; i < total && text [ i ] != ',' && text [ i ] != ' ' && n < ::isa::name_room + 15; i++ )
			key [ n++ ] = text [ i ];

		key [ n ] = 0;

		const drule* special = described_rule ( cpu, key );

		if ( special )
			out.rule = special;

	}

	const drule* rule = out.rule;

	if ( cpu.indexed_suffix && out.count >= 2 && out.ops [ out.count - 1 ].kind == dkind::REG && out.ops [ out.count - 1 ].reg != cpu.result && ( out.ops [ out.count - 2 ].kind == dkind::IMM || ( out.ops [ out.count - 2 ].kind == dkind::MEM && out.ops [ out.count - 2 ].reg < 0 ) ) && !out.ops [ out.count - 2 ].hashed ) {

		doperand& merged = out.ops [ out.count - 2 ];

		merged.kind = dkind::MEM;
		merged.reg = out.ops [ out.count - 1 ].reg;
		out.count--;

	}

	if ( cpu.file_registers && rule && rule->form != dform::TARGET && rule->form != dform::NONE && out.count >= 1 && out.ops [ 0 ].kind == dkind::IMM && ( !rule->implied || rule->implied [ 0 ] == '+' ) ) {

		out.ops [ 0 ].kind = dkind::MEM;
		out.ops [ 0 ].reg = -1;

		bool to_file = out.count == 2 && out.ops [ 1 ].kind == dkind::REG && out.ops [ 1 ].reg != cpu.result;
		bool to_w = out.count == 2 && out.ops [ 1 ].kind == dkind::REG && out.ops [ 1 ].reg == cpu.result;

		if ( to_file || to_w ) {

			doperand file = out.ops [ 0 ];
			doperand w;

			w.kind = dkind::REG;
			w.reg = cpu.result;

			if ( rule->form == dform::THREE && to_file )
				out.ops [ 1 ] = w;
			else if ( rule->form == dform::THREE ) {

				out.ops [ 0 ] = w;
				out.ops [ 1 ] = file;
				out.ops [ 2 ] = w;
				out.count = 3;

			} else if ( rule->form == dform::TWO && to_w ) {

				out.ops [ 0 ] = w;
				out.ops [ 1 ] = file;

			} else if ( to_file && ( rule->form == dform::UNARY || rule->form == dform::ZERO_BRANCH ) )
				out.count = 1;

		}

	}

	if ( rule && rule->implied && rule->implied [ 0 ] ) {

		bool after = rule->implied [ 0 ] == '+';
		const char* name = rule->implied + ( after ? 1 : 0 );
		int32_t slot = 0;

		while ( *name && out.count < described_operand_room ) {

			int32_t length = 0;

			while ( name [ length ] && name [ length ] != ',' )
				length++;

			int32_t reg = described_register ( cpu, name, length );

			if ( reg >= 0 ) {

				doperand made;

				made.kind = dkind::REG;
				made.reg = reg;

				if ( !after ) {

					for ( int32_t i = out.count; i > slot; i-- )
						out.ops [ i ] = out.ops [ i - 1 ];

					out.ops [ slot++ ] = made;

				} else
					out.ops [ out.count ] = made;

				out.count++;

			}

			name += length;

			if ( *name == ',' )
				name++;

		}

	}

	if ( rule && ( rule->cond == dcond::TEST || rule->cond == dcond::NOTEST ) && rule->amount == 1 && out.count >= 2 && out.ops [ 1 ].kind == dkind::IMM && out.ops [ 1 ].value >= 0 && out.ops [ 1 ].value < 64 )
		out.ops [ 1 ].value = 1ll << out.ops [ 1 ].value;

	if ( cpu.hash_immediates && rule && rule->form != dform::TARGET && rule->form != dform::FLAG_BRANCH ) {

		for ( int32_t i = 0; i < out.count; i++ ) {

			if ( out.ops [ i ].kind == dkind::IMM && !out.ops [ i ].hashed ) {

				out.ops [ i ].kind = dkind::MEM;
				out.ops [ i ].reg = -1;

			}

		}

	}

	if ( cpu.destination_last && rule && rule->form == dform::MEMORY_LOAD && out.count == 2 && out.ops [ 0 ].kind == dkind::MEM && out.ops [ 1 ].kind == dkind::REG ) {

		doperand first = out.ops [ 0 ];

		out.ops [ 0 ] = out.ops [ 1 ];
		out.ops [ 1 ] = first;

	}

	if ( cpu.destination_last && rule && rule->form == dform::THREE && out.count >= 3 ) {

		doperand last = out.ops [ out.count - 1 ];

		for ( int32_t i = out.count - 1; i > 0; i-- )
			out.ops [ i ] = out.ops [ i - 1 ];

		out.ops [ 0 ] = last;

	}

	if ( !cpu.destination_last && rule && rule->form == dform::THREE && rule->kind != dop::HIGH && out.count == 2 && out.ops [ 0 ].kind == dkind::REG && ( out.ops [ 1 ].kind == dkind::REG || out.ops [ 1 ].kind == dkind::IMM || out.ops [ 1 ].kind == dkind::MEM ) ) {

		out.ops [ 2 ] = out.ops [ 1 ];
		out.ops [ 1 ] = out.ops [ 0 ];
		out.count = 3;

	}

	if ( cpu.destination_last && rule && rule->form == dform::TWO && out.count == 2 ) {

		doperand first = out.ops [ 0 ];

		out.ops [ 0 ] = out.ops [ 1 ];
		out.ops [ 1 ] = first;

	}

	if ( rule && ( rule->form == dform::MEMORY_LOAD || rule->form == dform::MEMORY_STORE ) && out.count == 3 && out.ops [ 0 ].kind == dkind::REG && out.ops [ 1 ].kind == dkind::REG && ( out.ops [ 2 ].kind == dkind::IMM || out.ops [ 2 ].kind == dkind::REG ) ) {

		doperand memory;

		memory.kind = dkind::MEM;
		memory.reg = out.ops [ 1 ].reg;

		if ( out.ops [ 2 ].kind == dkind::IMM )
			memory.value = out.ops [ 2 ].value;
		else
			memory.index = out.ops [ 2 ].reg;

		if ( rule->form == dform::MEMORY_LOAD )
			out.ops [ 1 ] = memory;
		else {

			out.ops [ 1 ] = out.ops [ 0 ];
			out.ops [ 0 ] = memory;

		}

		out.count = 2;

	}

	if ( rule && rule->form == dform::MEMORY_STORE && out.count == 2 && out.ops [ 0 ].kind == dkind::IMM && out.ops [ 1 ].kind == dkind::REG ) {

		out.ops [ 0 ].kind = dkind::MEM;
		out.ops [ 0 ].reg = -1;

	}

	if ( rule && rule->form == dform::MEMORY_STORE && out.count == 2 && out.ops [ 0 ].kind != dkind::MEM && out.ops [ 1 ].kind == dkind::MEM ) {

		doperand value = out.ops [ 0 ];

		out.ops [ 0 ] = out.ops [ 1 ];
		out.ops [ 1 ] = value;

	}

	return true;

}