#include "inspect/rules/rules.h"
#include "base/bytes/bytes.h"

const char* const inspect::default_rules =
	"rule embedded_pe : layout\n"
	"{\n"
	"    meta:\n"
	"        description = \"A second PE image inside the file\"\n"
	"    strings:\n"
	"        $stub = \"This program cannot be run in DOS mode\"\n"
	"    condition:\n"
	"        #stub > 1\n"
	"}\n"
	"\n"
	"rule anti_debug : behavior\n"
	"{\n"
	"    meta:\n"
	"        description = \"Debugger checks through well known APIs\"\n"
	"    strings:\n"
	"        $a = \"IsDebuggerPresent\"\n"
	"        $b = \"CheckRemoteDebuggerPresent\"\n"
	"        $c = \"NtQueryInformationProcess\"\n"
	"        $d = \"OutputDebugString\"\n"
	"    condition:\n"
	"        uint16(0) == 0x5A4D and 2 of them\n"
	"}\n"
	"\n"
	"rule aes_tables : crypto\n"
	"{\n"
	"    meta:\n"
	"        description = \"AES forward S-box\"\n"
	"    strings:\n"
	"        $sbox = { 63 7C 77 7B F2 6B 6F C5 30 01 67 2B FE D7 AB 76 }\n"
	"    condition:\n"
	"        $sbox\n"
	"}\n"
	"\n"
	"rule sha256_constants : crypto\n"
	"{\n"
	"    meta:\n"
	"        description = \"SHA-256 round constants\"\n"
	"    strings:\n"
	"        $k = { 98 2F 8A 42 91 44 37 71 CF FB C0 B5 A5 DB B5 E9 }\n"
	"        $h = { 67 E6 09 6A 85 AE 67 BB }\n"
	"    condition:\n"
	"        any of them\n"
	"}\n"
	"\n"
	"rule upx_packed : packer\n"
	"{\n"
	"    strings:\n"
	"        $magic = \"UPX!\"\n"
	"        $s0 = \"UPX0\"\n"
	"        $s1 = \"UPX1\"\n"
	"    condition:\n"
	"        $magic and ($s0 or $s1)\n"
	"}\n"
	"\n"
	"rule urls : strings\n"
	"{\n"
	"    strings:\n"
	"        $http = \"http://\" nocase\n"
	"        $https = \"https://\" nocase wide ascii\n"
	"    condition:\n"
	"        any of them\n"
	"}\n";

bool inspect::tokenize_rules ( const char* source, uint64_t length, base::list < rule_token >& out, base::writer& problem, int32_t& line ) {

	uint64_t i = 0;

	line = 1;

	auto is_word = [ ] ( char c ) {

		return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) || c == '_';

	};

	while ( i < length ) {

		char c = source [ i ];

		if ( c == '\n' ) {

			line++;
			i++;

			continue;

		}

		if ( c == ' ' || c == '\t' || c == '\r' ) {

			i++;

			continue;

		}

		if ( c == '/' && i + 1 < length && source [ i + 1 ] == '/' ) {

			while ( i < length && source [ i ] != '\n' )
				i++;

			continue;

		}

		if ( c == '/' && i + 1 < length && source [ i + 1 ] == '*' ) {

			i += 2;

			while ( i + 1 < length && !( source [ i ] == '*' && source [ i + 1 ] == '/' ) ) {

				line += source [ i ] == '\n' ? 1 : 0;
				i++;

			}

			i += 2;

			continue;

		}

		rule_token& token = out.emplace ( );

		token.line = line;

		if ( c == '"' ) {

			token.kind = token_kind::STRING;
			i++;

			while ( i < length && source [ i ] != '"' ) {

				char ch = source [ i++ ];

				if ( ch == '\n' ) {

					problem.add ( L"unterminated string" );

					return false;

				}

				if ( ch == '\\' && i < length ) {

					char e = source [ i++ ];

					if ( e == 'n' )
						ch = '\n';
					else if ( e == 't' )
						ch = '\t';
					else if ( e == 'x' && i + 1 < length ) {

						int32_t value = 0;

						for ( int32_t k = 0; k < 2; k++ ) {

							char h = source [ i++ ];

							value = value * 16 + ( h >= 'a' ? h - 'a' + 10 : ( h >= 'A' ? h - 'A' + 10 : h - '0' ) );

						}

						ch = static_cast < char > ( value );

					} else
						ch = e;

				}

				token.text.push ( ch );

			}

			if ( i >= length ) {

				problem.add ( L"unterminated string" );

				return false;

			}

			i++;

			continue;

		}

		if ( c == '{' && out.count ( ) >= 2 && out [ static_cast < size_t > ( out.count ( ) - 2 ) ].kind == token_kind::SYMBOL && out [ static_cast < size_t > ( out.count ( ) - 2 ) ].text.count ( ) == 1 && out [ static_cast < size_t > ( out.count ( ) - 2 ) ].text [ 0 ] == '=' ) {

			token.kind = token_kind::HEX;
			i++;

			while ( i < length && source [ i ] != '}' ) {

				line += source [ i ] == '\n' ? 1 : 0;
				token.text.push ( source [ i++ ] );

			}

			if ( i >= length ) {

				problem.add ( L"unterminated hex string" );

				return false;

			}

			i++;

			continue;

		}

		if ( c == '$' || c == '#' || c == '@' ) {

			token.kind = c == '$' ? token_kind::VARIABLE : ( c == '#' ? token_kind::COUNT : token_kind::OFFSET );
			i++;

			while ( i < length && ( is_word ( source [ i ] ) || source [ i ] == '*' ) )
				token.text.push ( source [ i++ ] );

			continue;

		}

		if ( c >= '0' && c <= '9' ) {

			token.kind = token_kind::NUMBER;

			if ( c == '0' && i + 1 < length && ( source [ i + 1 ] == 'x' || source [ i + 1 ] == 'X' ) ) {

				i += 2;

				while ( i < length ) {

					char h = source [ i ];
					int32_t digit = h >= '0' && h <= '9' ? h - '0' : ( h >= 'a' && h <= 'f' ? h - 'a' + 10 : ( h >= 'A' && h <= 'F' ? h - 'A' + 10 : -1 ) );

					if ( digit < 0 )
						break;

					token.number = token.number * 16 + static_cast < uint64_t > ( digit );
					i++;

				}

			} else {

				while ( i < length && source [ i ] >= '0' && source [ i ] <= '9' )
					token.number = token.number * 10 + static_cast < uint64_t > ( source [ i++ ] - '0' );

			}

			if ( i + 1 < length && source [ i + 1 ] == 'B' && ( source [ i ] == 'K' || source [ i ] == 'M' ) ) {

				token.number <<= source [ i ] == 'K' ? 10 : 20;
				i += 2;

			}

			continue;

		}

		if ( is_word ( c ) ) {

			token.kind = token_kind::WORD;

			while ( i < length && is_word ( source [ i ] ) )
				token.text.push ( source [ i++ ] );

			continue;

		}

		token.kind = token_kind::SYMBOL;
		token.text.push ( c );
		i++;

		if ( i < length ) {

			char n = source [ i ];

			if ( ( n == '=' && ( c == '=' || c == '!' || c == '<' || c == '>' ) ) || ( c == '.' && n == '.' ) ) {

				token.text.push ( n );
				i++;

			}

		}

	}

	out.emplace ( ).kind = token_kind::END;

	return true;

}

bool inspect::parse_hex ( const rule_token& token, rule_string& out ) {

	const base::list < char >& text = token.text;
	int32_t i = 0;
	int32_t length = text.count ( );

	auto digit = [ ] ( char h ) {

		return h >= '0' && h <= '9' ? h - '0' : ( h >= 'a' && h <= 'f' ? h - 'a' + 10 : ( h >= 'A' && h <= 'F' ? h - 'A' + 10 : -1 ) );

	};

	while ( i < length ) {

		char c = text [ static_cast < size_t > ( i ) ];

		if ( c == ' ' || c == '\t' || c == '\n' || c == '\r' ) {

			i++;

			continue;

		}

		if ( c == '[' ) {

			hex_part& part = out.parts.emplace ( );
			int32_t low = 0;
			int32_t high = 0;
			bool range = false;
			bool open = false;

			i++;

			while ( i < length && text [ static_cast < size_t > ( i ) ] >= '0' && text [ static_cast < size_t > ( i ) ] <= '9' )
				low = low * 10 + text [ static_cast < size_t > ( i++ ) ] - '0';

			if ( i < length && text [ static_cast < size_t > ( i ) ] == '-' ) {

				range = true;
				i++;
				open = i < length && text [ static_cast < size_t > ( i ) ] == ']';

				while ( i < length && text [ static_cast < size_t > ( i ) ] >= '0' && text [ static_cast < size_t > ( i ) ] <= '9' )
					high = high * 10 + text [ static_cast < size_t > ( i++ ) ] - '0';

			}

			if ( i >= length || text [ static_cast < size_t > ( i ) ] != ']' )
				return false;

			i++;
			part.jump = true;
			part.skip_low = low;
			part.skip_high = range ? ( open ? 4096 : high ) : low;

			if ( part.skip_high < part.skip_low )
				return false;

			continue;

		}

		if ( i + 1 >= length )
			return false;

		char a = c;
		char b = text [ static_cast < size_t > ( i + 1 ) ];
		hex_part& part = out.parts.emplace ( );
		int32_t high = a == '?' ? 0 : digit ( a );
		int32_t low = b == '?' ? 0 : digit ( b );

		if ( high < 0 || low < 0 )
			return false;

		part.value = ( high << 4 ) | low;
		part.mask = ( a == '?' ? 0 : 0xF0 ) | ( b == '?' ? 0 : 0x0F );
		i += 2;

	}

	return out.parts.count ( ) > 0 && !out.parts [ 0 ].jump;

}

int32_t inspect::find_string ( const rule& owner, const char* name, int32_t length ) {

	for ( int32_t i = 0; i < owner.strings.count ( ); i++ ) {

		const base::list < char >& other = owner.strings [ static_cast < size_t > ( i ) ].name;

		if ( other.count ( ) != length )
			continue;

		bool same = true;

		for ( int32_t k = 0; k < length && same; k++ )
			same = other [ static_cast < size_t > ( k ) ] == name [ k ];

		if ( same )
			return i;

	}

	return -1;

}

bool inspect::parse_rule ( rule_parser& p ) {

	auto peek = [ & ] ( ) -> const rule_token& {

		return p.tokens [ static_cast < size_t > ( p.at ) ];

	};

	auto is = [ & ] ( const char* word ) {

		const rule_token& t = peek ( );

		if ( t.kind != token_kind::WORD && t.kind != token_kind::SYMBOL )
			return false;

		int32_t k = 0;

		while ( word [ k ] && k < t.text.count ( ) && t.text [ static_cast < size_t > ( k ) ] == word [ k ] )
			k++;

		return !word [ k ] && k == t.text.count ( );

	};

	auto fail = [ & ] ( const wchar_t* message ) {

		if ( p.set->problem.empty ( ) ) {

			p.set->problem.set ( message );
			p.set->problem_line = peek ( ).line;

		}

		p.failed = true;

		return false;

	};

	while ( is ( "private" ) || is ( "global" ) )
		p.at++;

	if ( !is ( "rule" ) )
		return fail ( L"expected \"rule\"" );

	p.at++;

	if ( peek ( ).kind != token_kind::WORD )
		return fail ( L"expected a rule name" );

	rule& r = p.set->rules.emplace ( );

	p.current = &r;
	r.name = peek ( ).text;
	p.at++;

	if ( is ( ":" ) ) {

		p.at++;

		while ( peek ( ).kind == token_kind::WORD ) {

			base::writer tag;

			for ( char c : peek ( ).text )
				tag.add ( static_cast < wchar_t > ( c ) );

			r.tags.emplace ( ).set ( tag.text ( ) );
			p.at++;

		}

	}

	if ( !is ( "{" ) )
		return fail ( L"expected \"{\"" );

	p.at++;

	if ( is ( "meta" ) ) {

		p.at++;

		if ( !is ( ":" ) )
			return fail ( L"expected \":\" after meta" );

		p.at++;

		while ( peek ( ).kind == token_kind::WORD && !is ( "strings" ) && !is ( "condition" ) ) {

			base::writer entry;

			for ( char c : peek ( ).text )
				entry.add ( static_cast < wchar_t > ( c ) );

			p.at++;

			if ( !is ( "=" ) )
				return fail ( L"expected \"=\" in meta" );

			p.at++;
			entry.add ( L" = " );

			if ( peek ( ).kind == token_kind::STRING ) {

				for ( char c : peek ( ).text )
					entry.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( c ) ) );

			} else if ( peek ( ).kind == token_kind::NUMBER )
				entry.number ( static_cast < int64_t > ( peek ( ).number ) );
			else if ( peek ( ).kind == token_kind::WORD ) {

				for ( char c : peek ( ).text )
					entry.add ( static_cast < wchar_t > ( c ) );

			} else
				return fail ( L"bad meta value" );

			p.at++;
			r.meta.emplace ( ).set ( entry.text ( ) );

		}

	}

	if ( is ( "strings" ) ) {

		p.at++;

		if ( !is ( ":" ) )
			return fail ( L"expected \":\" after strings" );

		p.at++;

		while ( peek ( ).kind == token_kind::VARIABLE ) {

			rule_string& item = r.strings.emplace ( );

			item.name = peek ( ).text;

			if ( !item.name.count ( ) ) {

				item.name.push ( '_' );
				item.name.push ( static_cast < char > ( '0' + r.strings.count ( ) % 10 ) );

			}

			p.at++;

			if ( !is ( "=" ) )
				return fail ( L"expected \"=\" after string name" );

			p.at++;

			if ( peek ( ).kind == token_kind::STRING ) {

				for ( char c : peek ( ).text )
					item.bytes.push ( static_cast < uint8_t > ( c ) );

				if ( !item.bytes.count ( ) )
					return fail ( L"empty string" );

			} else if ( peek ( ).kind == token_kind::HEX ) {

				item.hex = true;

				if ( !parse_hex ( peek ( ), item ) )
					return fail ( L"bad hex string" );

			} else
				return fail ( L"expected a text or hex string" );

			p.at++;

			bool wide_seen = false;
			bool ascii_seen = false;

			while ( is ( "nocase" ) || is ( "wide" ) || is ( "ascii" ) || is ( "fullword" ) || is ( "private" ) ) {

				if ( is ( "nocase" ) )
					item.nocase = true;
				else if ( is ( "wide" ) )
					wide_seen = true;
				else if ( is ( "ascii" ) )
					ascii_seen = true;

				p.at++;

			}

			item.wide = wide_seen;
			item.ascii = ascii_seen || !wide_seen;

		}

	}

	if ( !is ( "condition" ) )
		return fail ( L"expected \"condition:\"" );

	p.at++;

	if ( !is ( ":" ) )
		return fail ( L"expected \":\" after condition" );

	p.at++;
	r.root = parse_or ( p );

	if ( p.failed || r.root < 0 )
		return fail ( L"bad condition" );

	if ( !is ( "}" ) )
		return fail ( L"expected \"}\" at the end of the rule" );

	p.at++;

	return true;

}

int32_t inspect::parse_or ( rule_parser& p ) {

	int32_t left = parse_and ( p );

	while ( left >= 0 ) {

		const rule_token& t = p.tokens [ static_cast < size_t > ( p.at ) ];

		if ( t.kind != token_kind::WORD || t.text.count ( ) != 2 || t.text [ 0 ] != 'o' || t.text [ 1 ] != 'r' )
			break;

		p.at++;

		int32_t right = parse_and ( p );

		if ( right < 0 )
			return -1;

		rule_node& node = p.current->nodes.emplace ( );

		node.kind = node_kind::OR;
		node.left = left;
		node.right = right;
		left = p.current->nodes.count ( ) - 1;

	}

	return left;

}

int32_t inspect::parse_and ( rule_parser& p ) {

	int32_t left = parse_not ( p );

	while ( left >= 0 ) {

		const rule_token& t = p.tokens [ static_cast < size_t > ( p.at ) ];

		if ( t.kind != token_kind::WORD || t.text.count ( ) != 3 || t.text [ 0 ] != 'a' || t.text [ 1 ] != 'n' || t.text [ 2 ] != 'd' )
			break;

		p.at++;

		int32_t right = parse_not ( p );

		if ( right < 0 )
			return -1;

		rule_node& node = p.current->nodes.emplace ( );

		node.kind = node_kind::AND;
		node.left = left;
		node.right = right;
		left = p.current->nodes.count ( ) - 1;

	}

	return left;

}

int32_t inspect::parse_not ( rule_parser& p ) {

	const rule_token& t = p.tokens [ static_cast < size_t > ( p.at ) ];

	if ( t.kind == token_kind::WORD && t.text.count ( ) == 3 && t.text [ 0 ] == 'n' && t.text [ 1 ] == 'o' && t.text [ 2 ] == 't' ) {

		p.at++;

		int32_t inner = parse_not ( p );

		if ( inner < 0 )
			return -1;

		rule_node& node = p.current->nodes.emplace ( );

		node.kind = node_kind::NOT;
		node.left = inner;

		return p.current->nodes.count ( ) - 1;

	}

	return parse_compare ( p );

}

int32_t inspect::parse_compare ( rule_parser& p ) {

	int32_t left = parse_sum ( p );

	if ( left < 0 )
		return -1;

	const rule_token& t = p.tokens [ static_cast < size_t > ( p.at ) ];

	if ( t.kind != token_kind::SYMBOL )
		return left;

	node_kind kind;
	char a = t.text [ 0 ];
	char b = t.text.count ( ) > 1 ? t.text [ 1 ] : 0;

	if ( a == '<' && !b )
		kind = node_kind::LESS;
	else if ( a == '<' && b == '=' )
		kind = node_kind::LESS_EQUAL;
	else if ( a == '>' && !b )
		kind = node_kind::GREATER;
	else if ( a == '>' && b == '=' )
		kind = node_kind::GREATER_EQUAL;
	else if ( a == '=' && b == '=' )
		kind = node_kind::EQUAL;
	else if ( a == '!' && b == '=' )
		kind = node_kind::NOT_EQUAL;
	else
		return left;

	p.at++;

	int32_t right = parse_sum ( p );

	if ( right < 0 )
		return -1;

	rule_node& node = p.current->nodes.emplace ( );

	node.kind = kind;
	node.left = left;
	node.right = right;

	return p.current->nodes.count ( ) - 1;

}

int32_t inspect::parse_sum ( rule_parser& p ) {

	int32_t left = parse_primary ( p );

	while ( left >= 0 ) {

		const rule_token& t = p.tokens [ static_cast < size_t > ( p.at ) ];

		if ( t.kind != token_kind::SYMBOL || t.text.count ( ) != 1 || ( t.text [ 0 ] != '+' && t.text [ 0 ] != '-' ) )
			break;

		bool add = t.text [ 0 ] == '+';

		p.at++;

		int32_t right = parse_primary ( p );

		if ( right < 0 )
			return -1;

		rule_node& node = p.current->nodes.emplace ( );

		node.kind = add ? node_kind::ADD : node_kind::SUBTRACT;
		node.left = left;
		node.right = right;
		left = p.current->nodes.count ( ) - 1;

	}

	return left;

}

int32_t inspect::parse_primary ( rule_parser& p ) {

	rule& r = *p.current;
	const rule_token& t = p.tokens [ static_cast < size_t > ( p.at ) ];

	auto word_is = [ ] ( const rule_token& token, const char* word ) {

		if ( token.kind != token_kind::WORD && token.kind != token_kind::SYMBOL )
			return false;

		int32_t k = 0;

		while ( word [ k ] && k < token.text.count ( ) && token.text [ static_cast < size_t > ( k ) ] == word [ k ] )
			k++;

		return !word [ k ] && k == token.text.count ( );

	};

	auto fresh = [ & ] ( node_kind kind ) -> int32_t {

		r.nodes.emplace ( ).kind = kind;

		return r.nodes.count ( ) - 1;

	};

	auto string_index = [ & ] ( const rule_token& token ) {

		return find_string ( r, token.text.data ( ), token.text.count ( ) );

	};

	auto parse_of = [ & ] ( int32_t count_node ) -> int32_t {

		if ( !word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], "of" ) ) {

			p.failed = true;

			return -1;

		}

		p.at++;

		int32_t node = fresh ( node_kind::OF );

		r.nodes [ static_cast < size_t > ( node ) ].left = count_node;

		if ( word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], "them" ) ) {

			p.at++;

			for ( int32_t i = 0; i < r.strings.count ( ); i++ )
				r.nodes [ static_cast < size_t > ( node ) ].strings.push ( i );

			return node;

		}

		if ( !word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], "(" ) ) {

			p.failed = true;

			return -1;

		}

		p.at++;

		while ( p.tokens [ static_cast < size_t > ( p.at ) ].kind == token_kind::VARIABLE ) {

			const rule_token& v = p.tokens [ static_cast < size_t > ( p.at ) ];
			int32_t length = v.text.count ( );
			bool star = length && v.text [ static_cast < size_t > ( length - 1 ) ] == '*';

			for ( int32_t i = 0; i < r.strings.count ( ); i++ ) {

				const base::list < char >& name = r.strings [ static_cast < size_t > ( i ) ].name;
				int32_t want = star ? length - 1 : length;
				bool same = star ? name.count ( ) >= want : name.count ( ) == want;

				for ( int32_t k = 0; k < want && same; k++ )
					same = name [ static_cast < size_t > ( k ) ] == v.text [ static_cast < size_t > ( k ) ];

				if ( same )
					r.nodes [ static_cast < size_t > ( node ) ].strings.push ( i );

			}

			p.at++;

			if ( word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], "," ) )
				p.at++;

		}

		if ( !word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], ")" ) || !r.nodes [ static_cast < size_t > ( node ) ].strings.count ( ) ) {

			p.failed = true;

			return -1;

		}

		p.at++;

		return node;

	};

	if ( t.kind == token_kind::NUMBER ) {

		p.at++;

		int32_t node = fresh ( node_kind::NUMBER );

		r.nodes [ static_cast < size_t > ( node ) ].number = static_cast < int64_t > ( t.number );

		if ( word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], "of" ) )
			return parse_of ( node );

		return node;

	}

	if ( word_is ( t, "any" ) || word_is ( t, "all" ) ) {

		bool all = word_is ( t, "all" );

		p.at++;

		int32_t node = fresh ( node_kind::NUMBER );

		r.nodes [ static_cast < size_t > ( node ) ].number = all ? -2 : 1;

		return parse_of ( node );

	}

	if ( word_is ( t, "-" ) ) {

		p.at++;

		int32_t zero = fresh ( node_kind::NUMBER );
		int32_t inner = parse_primary ( p );

		if ( inner < 0 )
			return -1;

		int32_t node = fresh ( node_kind::SUBTRACT );

		r.nodes [ static_cast < size_t > ( node ) ].left = zero;
		r.nodes [ static_cast < size_t > ( node ) ].right = inner;

		return node;

	}

	if ( word_is ( t, "true" ) || word_is ( t, "false" ) ) {

		p.at++;

		int32_t node = fresh ( node_kind::NUMBER );

		r.nodes [ static_cast < size_t > ( node ) ].number = word_is ( t, "true" ) ? 1 : 0;

		return node;

	}

	if ( word_is ( t, "filesize" ) ) {

		p.at++;

		return fresh ( node_kind::FILESIZE );

	}

	if ( word_is ( t, "entrypoint" ) ) {

		p.at++;

		return fresh ( node_kind::ENTRYPOINT );

	}

	if ( t.kind == token_kind::WORD && t.text.count ( ) >= 4 && ( t.text [ 0 ] == 'u' || t.text [ 0 ] == 'i' ) ) {

		int32_t k = t.text [ 0 ] == 'u' ? 4 : 3;
		bool prefix = t.text [ 0 ] == 'u' ? ( t.text [ 1 ] == 'i' && t.text [ 2 ] == 'n' && t.text [ 3 ] == 't' ) : ( t.text [ 1 ] == 'n' && t.text [ 2 ] == 't' );
		int32_t bits = 0;

		while ( prefix && k < t.text.count ( ) && t.text [ static_cast < size_t > ( k ) ] >= '0' && t.text [ static_cast < size_t > ( k ) ] <= '9' )
			bits = bits * 10 + t.text [ static_cast < size_t > ( k++ ) ] - '0';

		bool big = k + 1 < t.text.count ( ) + 1 && k + 2 == t.text.count ( ) && t.text [ static_cast < size_t > ( k ) ] == 'b' && t.text [ static_cast < size_t > ( k + 1 ) ] == 'e';

		if ( prefix && ( bits == 8 || bits == 16 || bits == 32 ) && ( k == t.text.count ( ) || big ) ) {

			p.at++;

			if ( !word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], "(" ) ) {

				p.failed = true;

				return -1;

			}

			p.at++;

			int32_t inner = parse_or ( p );

			if ( inner < 0 || !word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], ")" ) ) {

				p.failed = true;

				return -1;

			}

			p.at++;

			int32_t node = fresh ( node_kind::READ_INT );

			r.nodes [ static_cast < size_t > ( node ) ].left = inner;
			r.nodes [ static_cast < size_t > ( node ) ].width = bits / 8;
			r.nodes [ static_cast < size_t > ( node ) ].big = big;
			r.nodes [ static_cast < size_t > ( node ) ].is_signed = t.text [ 0 ] == 'i';

			return node;

		}

	}

	if ( t.kind == token_kind::VARIABLE ) {

		int32_t index = string_index ( t );

		if ( index < 0 ) {

			p.failed = true;

			return -1;

		}

		p.at++;

		const rule_token& next = p.tokens [ static_cast < size_t > ( p.at ) ];

		if ( word_is ( next, "at" ) ) {

			p.at++;

			int32_t where = parse_sum ( p );

			if ( where < 0 )
				return -1;

			int32_t node = fresh ( node_kind::AT );

			r.nodes [ static_cast < size_t > ( node ) ].string = index;
			r.nodes [ static_cast < size_t > ( node ) ].left = where;

			return node;

		}

		if ( word_is ( next, "in" ) ) {

			p.at++;

			if ( !word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], "(" ) ) {

				p.failed = true;

				return -1;

			}

			p.at++;

			int32_t low = parse_sum ( p );

			if ( low < 0 || !word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], ".." ) ) {

				p.failed = true;

				return -1;

			}

			p.at++;

			int32_t high = parse_sum ( p );

			if ( high < 0 || !word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], ")" ) ) {

				p.failed = true;

				return -1;

			}

			p.at++;

			int32_t node = fresh ( node_kind::IN_RANGE );

			r.nodes [ static_cast < size_t > ( node ) ].string = index;
			r.nodes [ static_cast < size_t > ( node ) ].left = low;
			r.nodes [ static_cast < size_t > ( node ) ].right = high;

			return node;

		}

		int32_t node = fresh ( node_kind::FOUND );

		r.nodes [ static_cast < size_t > ( node ) ].string = index;

		return node;

	}

	if ( t.kind == token_kind::COUNT || t.kind == token_kind::OFFSET ) {

		int32_t index = string_index ( t );

		if ( index < 0 ) {

			p.failed = true;

			return -1;

		}

		p.at++;

		int32_t node = fresh ( t.kind == token_kind::COUNT ? node_kind::COUNT : node_kind::FIRST_OFFSET );

		r.nodes [ static_cast < size_t > ( node ) ].string = index;

		return node;

	}

	if ( word_is ( t, "(" ) ) {

		p.at++;

		int32_t inner = parse_or ( p );

		if ( inner < 0 || !word_is ( p.tokens [ static_cast < size_t > ( p.at ) ], ")" ) ) {

			p.failed = true;

			return -1;

		}

		p.at++;

		return inner;

	}

	p.failed = true;

	return -1;

}

bool inspect::compile_rules ( const char* source, uint64_t length, rule_set& out ) {

	base::writer problem;
	rule_parser p;
	int32_t line = 0;

	out.rules.clear ( );
	out.problem.set ( L"" );
	out.problem_line = 0;

	if ( !tokenize_rules ( source, length, p.tokens, problem, line ) ) {

		out.problem.set ( problem.text ( ) );
		out.problem_line = line;

		return false;

	}

	p.set = &out;

	while ( p.tokens [ static_cast < size_t > ( p.at ) ].kind != token_kind::END ) {

		if ( !parse_rule ( p ) ) {

			if ( out.problem.empty ( ) ) {

				out.problem.set ( L"syntax error" );
				out.problem_line = p.tokens [ static_cast < size_t > ( p.at ) ].line;

			}

			return false;

		}

	}

	return true;

}

void inspect::search_string ( rule_string& item, const byte_view& view ) {

	item.hits.clear ( );

	uint64_t size = view.size < 0x4000000 ? view.size : 0x4000000;
	const uint8_t* data = view.data;
	const int32_t limit = 1000;

	if ( item.hex ) {

		const base::list < hex_part >& parts = item.parts;
		int32_t count = parts.count ( );

		auto match_from = [ & ] ( auto& self, uint64_t at, int32_t index ) -> bool {

			while ( index < count ) {

				const hex_part& part = parts [ static_cast < size_t > ( index ) ];

				if ( part.jump ) {

					for ( int32_t skip = part.skip_low; skip <= part.skip_high; skip++ ) {

						if ( at + static_cast < uint64_t > ( skip ) > size )
							return false;

						if ( self ( self, at + static_cast < uint64_t > ( skip ), index + 1 ) )
							return true;

					}

					return false;

				}

				if ( at >= size || ( data [ at ] & part.mask ) != part.value )
					return false;

				at++;
				index++;

			}

			return true;

		};

		const hex_part& first = parts [ 0 ];

		for ( uint64_t at = 0; at < size && item.hits.count ( ) < limit; at++ ) {

			if ( ( data [ at ] & first.mask ) != first.value )
				continue;

			if ( match_from ( match_from, at, 0 ) )
				item.hits.push ( at );

		}

		return;

	}

	uint64_t length = static_cast < uint64_t > ( item.bytes.count ( ) );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		bool wide = pass == 1;

		if ( ( wide && !item.wide ) || ( !wide && !item.ascii ) )
			continue;

		uint64_t span = wide ? length * 2 : length;

		if ( span > size )
			continue;

		for ( uint64_t at = 0; at + span <= size && item.hits.count ( ) < limit; at++ ) {

			bool same = true;

			for ( uint64_t k = 0; k < length && same; k++ ) {

				uint8_t have = data [ at + ( wide ? k * 2 : k ) ];
				uint8_t want = item.bytes [ static_cast < size_t > ( k ) ];

				if ( item.nocase ) {

					have = base::fold_byte ( have );
					want = base::fold_byte ( want );

				}

				same = have == want && ( !wide || data [ at + k * 2 + 1 ] == 0 );

			}

			if ( same )
				item.hits.push ( at );

		}

	}

}

int64_t inspect::evaluate_node ( const rule& owner, int32_t index, const byte_view& view, uint64_t entry, bool& ok ) {

	if ( index < 0 || index >= owner.nodes.count ( ) ) {

		ok = false;

		return 0;

	}

	const rule_node& node = owner.nodes [ static_cast < size_t > ( index ) ];

	auto value = [ & ] ( int32_t child ) {

		return evaluate_node ( owner, child, view, entry, ok );

	};

	auto hits = [ & ] ( ) -> const base::list < uint64_t >& {

		return owner.strings [ static_cast < size_t > ( node.string ) ].hits;

	};

	switch ( node.kind ) {

		case node_kind::NUMBER: return node.number;
		case node_kind::AND: return value ( node.left ) && value ( node.right ) ? 1 : 0;
		case node_kind::OR: return value ( node.left ) || value ( node.right ) ? 1 : 0;
		case node_kind::NOT: return value ( node.left ) ? 0 : 1;
		case node_kind::LESS: return value ( node.left ) < value ( node.right ) ? 1 : 0;
		case node_kind::LESS_EQUAL: return value ( node.left ) <= value ( node.right ) ? 1 : 0;
		case node_kind::GREATER: return value ( node.left ) > value ( node.right ) ? 1 : 0;
		case node_kind::GREATER_EQUAL: return value ( node.left ) >= value ( node.right ) ? 1 : 0;
		case node_kind::EQUAL: return value ( node.left ) == value ( node.right ) ? 1 : 0;
		case node_kind::NOT_EQUAL: return value ( node.left ) != value ( node.right ) ? 1 : 0;
		case node_kind::ADD: return value ( node.left ) + value ( node.right );
		case node_kind::SUBTRACT: return value ( node.left ) - value ( node.right );
		case node_kind::FOUND: return hits ( ).count ( ) ? 1 : 0;
		case node_kind::COUNT: return hits ( ).count ( );
		case node_kind::FIRST_OFFSET: return hits ( ).count ( ) ? static_cast < int64_t > ( hits ( ) [ 0 ] ) : -1;
		case node_kind::FILESIZE: return static_cast < int64_t > ( view.size );
		case node_kind::ENTRYPOINT: return static_cast < int64_t > ( entry );

		case node_kind::AT: {

			int64_t where = value ( node.left );

			for ( uint64_t hit : hits ( ) ) {

				if ( static_cast < int64_t > ( hit ) == where )
					return 1;

			}

			return 0;

		}

		case node_kind::IN_RANGE: {

			int64_t low = value ( node.left );
			int64_t high = value ( node.right );

			for ( uint64_t hit : hits ( ) ) {

				if ( static_cast < int64_t > ( hit ) >= low && static_cast < int64_t > ( hit ) <= high )
					return 1;

			}

			return 0;

		}

		case node_kind::READ_INT: {

			int64_t where = value ( node.left );

			if ( where < 0 || !in_range ( view, static_cast < uint64_t > ( where ), static_cast < uint64_t > ( node.width ) ) )
				return 0;

			uint64_t at = static_cast < uint64_t > ( where );
			int64_t result = node.width == 1 ? u8 ( view, at ) : ( node.width == 2 ? u16 ( view, at, node.big ) : u32 ( view, at, node.big ) );

			if ( node.is_signed ) {

				int32_t bits = node.width * 8;

				if ( result & ( 1ll << ( bits - 1 ) ) )
					result -= 1ll << bits;

			}

			return result;

		}

		case node_kind::OF: {

			int64_t want = value ( node.left );
			int64_t found = 0;

			for ( int32_t item : node.strings )
				found += owner.strings [ static_cast < size_t > ( item ) ].hits.count ( ) ? 1 : 0;

			if ( want == -2 )
				return found == node.strings.count ( ) ? 1 : 0;

			return found >= want ? 1 : 0;

		}

		default:

			ok = false;

			return 0;

	}

}

int32_t inspect::match_rules ( rule_set& set, const byte_view& view, uint64_t entry ) {

	int32_t matched = 0;

	for ( rule& r : set.rules ) {

		for ( rule_string& item : r.strings )
			search_string ( item, view );

		bool ok = true;

		r.matched = evaluate_node ( r, r.root, view, entry, ok ) != 0 && ok;
		matched += r.matched ? 1 : 0;

	}

	return matched;

}

void inspect::rules_report ( const rule_set& set, info_report& out ) {

	if ( !set.problem.empty ( ) ) {

		base::writer text;

		text.add ( L"Line " ).number ( set.problem_line ).add ( L": " ).add ( set.problem.get ( ) );
		add_text ( out, text.text ( ) );

		return;

	}

	int32_t matched = 0;

	for ( const rule& r : set.rules )
		matched += r.matched ? 1 : 0;

	{

		base::writer summary;

		summary.number ( matched ).add ( L" of " ).number ( set.rules.count ( ) ).add ( set.rules.count ( ) == 1 ? L" rule matched" : L" rules matched" );
		add_text ( out, summary.text ( ) );

	}

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( const rule& r : set.rules ) {

			if ( r.matched != ( pass == 0 ) )
				continue;

			base::writer title;

			for ( char c : r.name )
				title.add ( static_cast < wchar_t > ( c ) );

			title.add ( r.matched ? L"  matched" : L"  no match" );

			for ( const base::text& tag : r.tags )
				title.add ( L"  #" ).add ( tag.get ( ) );

			add_heading ( out, title.text ( ) );

			for ( const base::text& entry : r.meta ) {

				base::writer key;
				const wchar_t* text = entry.get ( );
				int32_t split = 0;

				while ( text [ split ] && !( text [ split ] == L' ' && text [ split + 1 ] == L'=' ) )
					split++;

				for ( int32_t k = 0; k < split; k++ )
					key.add ( text [ k ] );

				add_field ( out, key.text ( ), L"", text [ split ] ? text + split + 3 : L"" );

			}

			for ( const rule_string& item : r.strings ) {

				base::writer name;
				base::writer value;
				base::writer meaning;

				name.add ( L'$' );

				for ( char c : item.name )
					name.add ( static_cast < wchar_t > ( c ) );

				value.number ( item.hits.count ( ) ).add ( item.hits.count ( ) >= 1000 ? L"+ hits" : ( item.hits.count ( ) == 1 ? L" hit" : L" hits" ) );

				for ( int32_t k = 0; k < item.hits.count ( ) && k < 6; k++ )
					meaning.add ( k ? L"  " : L"at " ).hex ( item.hits [ static_cast < size_t > ( k ) ], 0 );

				if ( item.hits.count ( ) > 6 )
					meaning.add ( L"  ..." );

				info_row& row = add_field ( out, name.text ( ), value.text ( ), meaning.text ( ) );

				if ( item.hits.count ( ) ) {

					row.offset = item.hits [ 0 ];
					row.located = true;

				}

			}

		}

	}

}
