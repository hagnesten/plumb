#include "typelib/preprocess/preprocess.h"
#include "typelib/paths/paths.h"
#include "typelib/numbers/numbers.h"
#include "base/utility/utility.h"
#include "platform/files/files.h"

const char* const typelib::directive_names [ static_cast < int32_t > ( directive_word::COUNT ) ] = {
	"", "define", "undef", "include", "include_next", "import", "if", "ifdef", "ifndef", "elif", "elifdef", "elifndef",
	"else", "endif", "pragma", "error", "warning", "line", "ident", "sccs", "assert", "unassert"
};

typelib::preprocessor::preprocessor ( pool& names_ref, report& problems_ref ) : names ( names_ref ), problems ( problems_ref ) {

	prepare ( );

}

typelib::preprocessor::~preprocessor ( ) {

	for ( expansion_frame* item : expansions )
		delete item;

	for ( expansion_frame* item : spare )
		delete item;

}

void typelib::preprocessor::prepare ( ) {

	for ( int32_t i = 0; i < static_cast < int32_t > ( mark::COUNT ); i++ )
		mark_ids [ i ] = names.intern ( mark_texts [ i ] );

	for ( int32_t i = 1; i < static_cast < int32_t > ( directive_word::COUNT ); i++ ) {

		uint32_t id = names.intern ( directive_names [ i ] );

		while ( directive_of.count ( ) <= static_cast < int32_t > ( id ) )
			directive_of.push ( 0 );

		directive_of [ id ] = static_cast < uint8_t > ( i );

	}

	id_defined = names.intern ( "defined" );
	id_va_args = names.intern ( "__VA_ARGS__" );
	id_va_opt = names.intern ( "__VA_OPT__" );
	id_pragma_operator = names.intern ( "_Pragma" );
	id_ms_pragma = names.intern ( "__pragma" );
	id_once = names.intern ( "once" );
	id_pack = names.intern ( "pack" );
	id_push = names.intern ( "push" );
	id_pop = names.intern ( "pop" );
	id_push_macro = names.intern ( "push_macro" );
	id_pop_macro = names.intern ( "pop_macro" );
	id_has_include = names.intern ( "__has_include" );
	id_has_include_next = names.intern ( "__has_include_next" );
	id_true = names.intern ( "true" );
	id_false = names.intern ( "false" );
	id_zero = names.intern ( "0" );
	id_one = names.intern ( "1" );

	const char* probes [ ] = { "__has_attribute", "__has_builtin", "__has_feature", "__has_extension", "__has_cpp_attribute", "__has_c_attribute", "__has_declspec_attribute", "__has_warning", "__is_identifier", "__has_embed" };

	for ( const char* probe : probes )
		zero_probes.push ( names.intern ( probe ) );

	const char* builtin_names [ ] = { "__FILE__", "__LINE__", "__COUNTER__", "__DATE__", "__TIME__" };

	for ( int32_t i = 0; i < 5; i++ ) {

		int32_t m = make_macro ( names.intern ( builtin_names [ i ] ) );

		macros [ static_cast < size_t > ( m ) ].builtin = static_cast < builtin_macro > ( i + 1 );

	}

}

void typelib::preprocessor::set_target ( target_kind kind ) {

	target = kind;

}

void typelib::preprocessor::add_include ( const wchar_t* folder ) {

	include_dirs.emplace ( ).set ( folder );

}

void typelib::preprocessor::define ( const char* text ) {

	const char* head = "#define ";

	for ( ; *head; head++ )
		extra_defines.push ( *head );

	bool value = false;

	for ( ; *text; text++ ) {

		if ( *text == '=' && !value ) {

			extra_defines.push ( ' ' );
			value = true;

			continue;

		}

		extra_defines.push ( *text );

	}

	if ( !value ) {

		extra_defines.push ( ' ' );
		extra_defines.push ( '1' );

	}

	extra_defines.push ( '\n' );

}

bool typelib::preprocessor::is_defined ( const char* name ) const {

	int32_t id = names.find ( name );

	return id >= 0 && find_macro ( static_cast < uint32_t > ( id ) ) >= 0;

}

bool typelib::preprocessor::start_run ( base::list < token >& out ) {

	output = &out;

	if ( started )
		return true;

	started = true;

	base::list < char > text;

	predefined_text ( target, text );

	for ( char c : extra_defines )
		text.push ( c );

	int32_t index = add_source ( L"<built-in>", text.data ( ), text.count ( ) );

	enter_file ( index, -1 );
	pump ( );

	return true;

}

void typelib::preprocessor::finish_run ( ) {

	while ( !expansions.empty ( ) )
		pop_expansion ( );

	output = nullptr;

}

bool typelib::preprocessor::run_file ( const wchar_t* path, base::list < token >& out ) {

	start_run ( out );

	int32_t index = -1;

	if ( !load_file ( path, index ) ) {

		base::list < char > narrow_path;

		narrow ( path, narrow_path );
		problems.add ( -1, 0, "cannot open ", narrow_path.data ( ) );
		finish_run ( );

		return false;

	}

	enter_file ( index, -1 );
	pump ( );
	finish_run ( );

	return true;

}

bool typelib::preprocessor::run_text ( const char* text, int32_t length, const wchar_t* label, base::list < token >& out ) {

	start_run ( out );

	int32_t index = add_source ( label, text, length );

	enter_file ( index, -1 );
	pump ( );
	finish_run ( );

	return true;

}

void typelib::preprocessor::pump ( ) {

	token item;

	while ( next_expanded ( item ) ) {

		if ( output )
			output->push ( item );

	}

}

int32_t typelib::preprocessor::add_source ( const wchar_t* path, const char* data, int32_t size ) {

	int32_t index = files.count ( );
	source_file& file = files.emplace ( );
	int32_t at = 0;

	file.path.set ( path );
	folder_of ( path, file.folder );

	if ( size >= 3 && static_cast < uint8_t > ( data [ 0 ] ) == 0xEF && static_cast < uint8_t > ( data [ 1 ] ) == 0xBB && static_cast < uint8_t > ( data [ 2 ] ) == 0xBF )
		at = 3;

	file.data.reserve ( static_cast < size_t > ( size - at + 2 ) );

	int32_t lines = 0;

	while ( at < size ) {

		char c = data [ at ];

		if ( c == '\\' && at + 1 < size && data [ at + 1 ] == '\n' ) {

			file.splices.push ( file.data.count ( ) );
			at += 2;
			lines++;

			continue;

		}

		if ( c == '\\' && at + 2 < size && data [ at + 1 ] == '\r' && data [ at + 2 ] == '\n' ) {

			file.splices.push ( file.data.count ( ) );
			at += 3;
			lines++;

			continue;

		}

		if ( c == '\n' )
			lines++;

		file.data.push ( c );
		at++;

	}

	file.data.push ( '\n' );
	file.lines = lines + 1;
	problems.files.emplace ( ).set ( path );

	return index;

}

bool typelib::preprocessor::load_file ( const wchar_t* path, int32_t& index ) {

	base::list < char > key;

	path_key ( path, key );

	uint32_t id = names.intern ( key.data ( ), key.count ( ) );

	if ( static_cast < int32_t > ( id ) < file_by_key.count ( ) && file_by_key [ id ] >= 0 ) {

		index = file_by_key [ id ];

		return true;

	}

	if ( platform::is_folder ( path ) )
		return false;

	int64_t handle = platform::open_read ( path );

	if ( handle == platform::no_file )
		return false;

	int64_t size = platform::file_size ( handle );

	if ( size < 0 || size > 64 * 1024 * 1024 ) {

		platform::close ( handle );

		return false;

	}

	base::list < char > raw;

	raw.resize ( static_cast < size_t > ( size ) + 1 );

	int64_t done = size > 0 ? platform::read ( handle, raw.data ( ), static_cast < uint64_t > ( size ) ) : 0;

	platform::close ( handle );

	if ( done < 0 )
		done = 0;

	index = add_source ( path, raw.data ( ), static_cast < int32_t > ( done ) );

	while ( file_by_key.count ( ) <= static_cast < int32_t > ( id ) )
		file_by_key.push ( -1 );

	file_by_key [ id ] = index;
	files_read++;
	lines_read += files [ static_cast < size_t > ( index ) ].lines;

	return true;

}

void typelib::preprocessor::enter_file ( int32_t index, int32_t search ) {

	include_frame& frame = frames.emplace ( );
	source_file& file = files [ static_cast < size_t > ( index ) ];

	frame.file = index;
	frame.search = search;
	frame.conditions = conditions.count ( );
	file.entered = true;
	frame.scan.start ( file.data.data ( ), file.data.count ( ), file.splices.data ( ), file.splices.count ( ), static_cast < uint16_t > ( index > 65535 ? 65535 : index ), &names, mark_ids );

}

void typelib::preprocessor::leave_file ( ) {

	include_frame& frame = frames.back ( );

	while ( conditions.count ( ) > frame.conditions ) {

		const condition_state& open = conditions.back ( );

		problems.add ( open.file, open.line, "unterminated conditional directive" );
		conditions.pop ( );

	}

	if ( frame.guard_state == 2 && frame.guard_name )
		files [ static_cast < size_t > ( frame.file ) ].guard = frame.guard_name;

	frames.pop ( );

}

bool typelib::preprocessor::pull_file ( token& out ) {

	include_frame& frame = frames.back ( );

	if ( frame.has_held ) {

		out = frame.held;
		frame.has_held = false;

	} else
		frame.scan.next ( out );

	return out.kind != token_kind::END;

}

bool typelib::preprocessor::active ( ) const {

	return conditions.empty ( ) || conditions.back ( ).active;

}

bool typelib::preprocessor::next_raw ( token& out ) {

	while ( true ) {

		if ( !expansions.empty ( ) ) {

			expansion_frame* top = expansions.back ( );

			if ( top->at < top->tokens.count ( ) ) {

				out = top->tokens [ static_cast < size_t > ( top->at++ ) ];

				return true;

			}

			if ( top->fence ) {

				out = token ( );

				return false;

			}

			pop_expansion ( );

			continue;

		}

		if ( frames.empty ( ) ) {

			out = token ( );

			return false;

		}

		if ( !pull_file ( out ) ) {

			if ( stop_at_file_end ) {

				include_frame& frame = frames.back ( );

				frame.held = out;
				frame.has_held = true;

				return false;

			}

			leave_file ( );

			continue;

		}

		if ( out.kind == token_kind::PUNCT && out.punct == mark::HASH && ( out.flags & AT_LINE_START ) ) {

			directive ( out );

			continue;

		}

		if ( !active ( ) )
			continue;

		include_frame& frame = frames.back ( );

		if ( frame.guard_state != 1 )
			frame.guard_state = 3;

		return true;

	}

}

bool typelib::preprocessor::peek_raw ( token& out ) {

	for ( int32_t i = expansions.count ( ) - 1; i >= 0; i-- ) {

		expansion_frame* item = expansions [ static_cast < size_t > ( i ) ];

		if ( item->at < item->tokens.count ( ) ) {

			out = item->tokens [ static_cast < size_t > ( item->at ) ];

			return true;

		}

		if ( item->fence ) {

			out = token ( );

			return false;

		}

	}

	if ( frames.empty ( ) ) {

		out = token ( );

		return false;

	}

	include_frame& frame = frames.back ( );

	if ( !frame.has_held ) {

		frame.scan.next ( frame.held );
		frame.has_held = true;

	}

	out = frame.held;

	return out.kind != token_kind::END;

}

void typelib::preprocessor::read_line ( base::list < token >& out ) {

	include_frame& frame = frames.back ( );

	while ( true ) {

		token item;

		if ( frame.has_held ) {

			item = frame.held;
			frame.has_held = false;

		} else
			frame.scan.next ( item );

		if ( item.kind == token_kind::END || ( item.flags & AT_LINE_START ) ) {

			frame.held = item;
			frame.has_held = true;

			return;

		}

		out.push ( item );

	}

}

void typelib::preprocessor::complain ( const token& site, const char* first, const char* second, const char* third ) {

	problems.add ( site.file, site.line, first, second, third );

}

bool typelib::preprocessor::zero_probe ( uint32_t id ) const {

	for ( uint32_t probe : zero_probes ) {

		if ( probe == id )
			return true;

	}

	return false;

}

bool typelib::preprocessor::known_name ( uint32_t id ) const {

	if ( find_macro ( id ) >= 0 || id == id_has_include || id == id_has_include_next )
		return true;

	return !target_details ( target ).msvc && zero_probe ( id );

}

void typelib::preprocessor::guard_note ( directive_word word, const base::list < token >& line ) {

	include_frame& frame = frames.back ( );

	if ( frame.guard_state == 0 ) {

		uint32_t name = 0;
		int32_t n = line.count ( );

		if ( word == directive_word::IFNDEF && n == 2 && line [ 1 ].kind == token_kind::NAME )
			name = line [ 1 ].text;

		if ( word == directive_word::IF && n >= 4 && line [ 1 ].punct == mark::BANG && line [ 2 ].kind == token_kind::NAME && line [ 2 ].text == id_defined ) {

			if ( n == 4 && line [ 3 ].kind == token_kind::NAME )
				name = line [ 3 ].text;
			else if ( n == 6 && line [ 3 ].punct == mark::OPEN_PAREN && line [ 4 ].kind == token_kind::NAME && line [ 5 ].punct == mark::CLOSE_PAREN )
				name = line [ 4 ].text;

		}

		if ( name ) {

			frame.guard_state = 1;
			frame.guard_name = name;
			frame.guard_depth = conditions.count ( ) + 1;

			return;

		}

		frame.guard_state = 3;

		return;

	}

	if ( frame.guard_state == 2 ) {

		frame.guard_state = 3;

		return;

	}

	if ( frame.guard_state == 1 && conditions.count ( ) == frame.guard_depth ) {

		if ( word == directive_word::ELSE || word == directive_word::ELIF || word == directive_word::ELIFDEF || word == directive_word::ELIFNDEF )
			frame.guard_state = 3;
		else if ( word == directive_word::ENDIF )
			frame.guard_state = 2;

	}

}

void typelib::preprocessor::directive ( const token& hash ) {

	base::list < token > line;

	read_line ( line );

	if ( line.empty ( ) )
		return;

	directive_word word = directive_word::NONE;
	const token& head = line [ 0 ];

	if ( head.kind == token_kind::NAME && static_cast < int32_t > ( head.text ) < directive_of.count ( ) )
		word = static_cast < directive_word > ( directive_of [ head.text ] );

	bool conditional = word == directive_word::IF || word == directive_word::IFDEF || word == directive_word::IFNDEF || word == directive_word::ELIF || word == directive_word::ELIFDEF || word == directive_word::ELIFNDEF || word == directive_word::ELSE || word == directive_word::ENDIF;

	if ( !conditional && !active ( ) )
		return;

	guard_note ( word, line );

	switch ( word ) {

		case directive_word::DEFINE:
			do_define ( line );
			break;

		case directive_word::UNDEF:
			do_undef ( line );
			break;

		case directive_word::INCLUDE:
			do_include ( line, false, false );
			break;

		case directive_word::INCLUDE_NEXT:
			do_include ( line, true, false );
			break;

		case directive_word::IMPORT:
			do_include ( line, false, true );
			break;

		case directive_word::IF:
		case directive_word::IFDEF:
		case directive_word::IFNDEF:
			do_if ( word, line, hash );
			break;

		case directive_word::ELIF:
		case directive_word::ELIFDEF:
		case directive_word::ELIFNDEF:
		case directive_word::ELSE:
			do_else ( word, line, hash );
			break;

		case directive_word::ENDIF:
			do_endif ( hash );
			break;

		case directive_word::PRAGMA:
			do_pragma ( line, 1, hash );
			break;

		case directive_word::ERROR_WORD: {

			base::list < char > text;

			for ( int32_t i = 1; i < line.count ( ) && text.count ( ) < 150; i++ ) {

				if ( i > 1 )
					text.push ( ' ' );

				for ( const char* at = names.text ( line [ static_cast < size_t > ( i ) ].text ); *at; at++ )
					text.push ( *at );

			}

			text.push ( 0 );
			complain ( hash, "#error ", text.data ( ) );
			break;

		}

		case directive_word::WARNING_WORD:
		case directive_word::LINE_WORD:
		case directive_word::IDENT:
		case directive_word::SCCS:
		case directive_word::ASSERT:
		case directive_word::UNASSERT:
			break;

		default:

			if ( head.kind != token_kind::NUMBER )
				complain ( hash, "unknown directive #", names.text ( head.text ) );

			break;

	}

}

void typelib::preprocessor::do_define ( const base::list < token >& line ) {

	int32_t n = line.count ( );

	if ( n < 2 || line [ 1 ].kind != token_kind::NAME ) {

		complain ( line [ 0 ], "macro name missing after #define" );

		return;

	}

	uint32_t name = line [ 1 ].text;

	if ( name == id_defined ) {

		complain ( line [ 0 ], "\"defined\" cannot be a macro name" );

		return;

	}

	int32_t m = make_macro ( name );
	macro_def& def = macros [ static_cast < size_t > ( m ) ];

	def.defined = true;
	def.function = false;
	def.variadic = false;
	def.builtin = builtin_macro::NONE;
	def.params.clear ( );
	def.body.clear ( );

	int32_t i = 2;

	if ( i < n && line [ i ].punct == mark::OPEN_PAREN && line [ i ].kind == token_kind::PUNCT && !( line [ i ].flags & AFTER_SPACE ) ) {

		def.function = true;
		i++;

		bool closed = false;

		while ( i < n ) {

			const token& item = line [ static_cast < size_t > ( i ) ];

			if ( item.kind == token_kind::PUNCT && item.punct == mark::CLOSE_PAREN ) {

				i++;
				closed = true;

				break;

			}

			if ( item.kind == token_kind::PUNCT && item.punct == mark::COMMA ) {

				i++;

				continue;

			}

			if ( item.kind == token_kind::PUNCT && item.punct == mark::ELLIPSIS ) {

				def.variadic = true;
				def.params.push ( id_va_args );
				i++;

				continue;

			}

			if ( item.kind == token_kind::NAME ) {

				def.params.push ( item.text );
				i++;

				if ( i < n && line [ i ].kind == token_kind::PUNCT && line [ i ].punct == mark::ELLIPSIS ) {

					def.variadic = true;
					i++;

				}

				continue;

			}

			break;

		}

		if ( !closed ) {

			complain ( line [ 0 ], "bad parameter list for macro ", names.text ( name ) );
			def.defined = false;

			return;

		}

	}

	for ( ; i < n; i++ ) {

		token item = line [ static_cast < size_t > ( i ) ];

		item.flags &= static_cast < uint8_t > ( ~AT_LINE_START );
		item.arg = 0;

		if ( def.function && item.kind == token_kind::NAME ) {

			for ( int32_t p = 0; p < def.params.count ( ) && p < 254; p++ ) {

				if ( def.params [ static_cast < size_t > ( p ) ] == item.text ) {

					item.arg = static_cast < uint8_t > ( p + 1 );

					break;

				}

			}

		}

		def.body.push ( item );

	}

	if ( !def.body.empty ( ) )
		def.body [ 0 ].flags &= static_cast < uint8_t > ( ~AFTER_SPACE );

}

void typelib::preprocessor::do_undef ( const base::list < token >& line ) {

	if ( line.count ( ) < 2 || line [ 1 ].kind != token_kind::NAME ) {

		complain ( line [ 0 ], "macro name missing after #undef" );

		return;

	}

	int32_t m = find_macro ( line [ 1 ].text );

	if ( m >= 0 && macros [ static_cast < size_t > ( m ) ].builtin == builtin_macro::NONE )
		macros [ static_cast < size_t > ( m ) ].defined = false;

}

bool typelib::preprocessor::include_name ( const base::list < token >& line, int32_t from, base::list < char >& name, bool& quoted ) {

	name.clear ( );

	int32_t n = line.count ( );

	if ( from >= n )
		return false;

	const token& first = line [ static_cast < size_t > ( from ) ];

	if ( first.kind == token_kind::STRING ) {

		const char* text = names.text ( first.text );
		int32_t length = names.length ( first.text );

		if ( length < 2 || text [ 0 ] != '"' )
			return false;

		for ( int32_t i = 1; i < length - 1; i++ )
			name.push ( text [ i ] );

		name.push ( 0 );
		quoted = true;

		return true;

	}

	if ( first.kind == token_kind::PUNCT && first.punct == mark::LESS ) {

		for ( int32_t k = from + 1; k < n; k++ ) {

			const token& item = line [ static_cast < size_t > ( k ) ];

			if ( item.kind == token_kind::PUNCT && item.punct == mark::GREATER ) {

				name.push ( 0 );
				quoted = false;

				return true;

			}

			if ( k > from + 1 && ( item.flags & AFTER_SPACE ) )
				name.push ( ' ' );

			for ( const char* at = names.text ( item.text ); *at; at++ )
				name.push ( *at );

		}

	}

	return false;

}

bool typelib::preprocessor::resolve_include ( const char* name, int32_t length, bool quoted, bool next, base::list < wchar_t >& path, int32_t& search ) {

	base::list < wchar_t > candidate;

	if ( length <= 0 )
		return false;

	if ( name [ 0 ] == '/' || name [ 0 ] == '\\' || ( length > 1 && name [ 1 ] == ':' ) ) {

		widen ( name, length, candidate );

		if ( platform::exists ( candidate.data ( ) ) && !platform::is_folder ( candidate.data ( ) ) ) {

			path = candidate;
			search = -1;

			return true;

		}

		return false;

	}

	int32_t first = 0;
	int32_t current_search = frames.empty ( ) ? -1 : frames.back ( ).search;

	if ( next )
		first = current_search + 1;
	else if ( quoted && !frames.empty ( ) ) {

		join_path ( files [ static_cast < size_t > ( frames.back ( ).file ) ].folder.get ( ), name, length, candidate );

		if ( platform::exists ( candidate.data ( ) ) && !platform::is_folder ( candidate.data ( ) ) ) {

			path = candidate;
			search = current_search;

			return true;

		}

	}

	for ( int32_t i = first; i < include_dirs.count ( ); i++ ) {

		join_path ( include_dirs [ static_cast < size_t > ( i ) ].get ( ), name, length, candidate );

		if ( platform::exists ( candidate.data ( ) ) && !platform::is_folder ( candidate.data ( ) ) ) {

			path = candidate;
			search = i;

			return true;

		}

	}

	return false;

}

void typelib::preprocessor::do_include ( const base::list < token >& line, bool next, bool once ) {

	base::list < char > name;
	bool quoted = false;

	if ( !include_name ( line, 1, name, quoted ) ) {

		base::list < token > expanded;

		expand_list ( line, 1, line.count ( ), expanded );

		if ( !include_name ( expanded, 0, name, quoted ) ) {

			complain ( line [ 0 ], "#include expects \"file\" or <file>" );

			return;

		}

	}

	base::list < wchar_t > path;
	int32_t search = -1;

	if ( !resolve_include ( name.data ( ), name.count ( ) - 1, quoted, next, path, search ) ) {

		complain ( line [ 0 ], "cannot find include file ", name.data ( ) );

		return;

	}

	int32_t index = -1;

	if ( !load_file ( path.data ( ), index ) ) {

		complain ( line [ 0 ], "cannot read include file ", name.data ( ) );

		return;

	}

	source_file& file = files [ static_cast < size_t > ( index ) ];

	if ( file.once && file.entered )
		return;

	if ( once )
		file.once = true;

	if ( file.guard && find_macro ( file.guard ) >= 0 )
		return;

	if ( frames.count ( ) >= include_limit ) {

		complain ( line [ 0 ], "#include nested too deeply" );

		return;

	}

	enter_file ( index, search );

}

void typelib::preprocessor::do_if ( directive_word word, const base::list < token >& line, const token& hash ) {

	condition_state state;

	state.file = hash.file;
	state.line = hash.line;
	state.outer = active ( );

	if ( !state.outer ) {

		state.active = false;
		state.taken = true;

	} else {

		bool value = false;

		if ( word == directive_word::IFDEF || word == directive_word::IFNDEF ) {

			if ( line.count ( ) < 2 || line [ 1 ].kind != token_kind::NAME )
				complain ( hash, "#ifdef needs a macro name" );
			else
				value = known_name ( line [ 1 ].text );

			if ( word == directive_word::IFNDEF )
				value = !value;

		} else
			value = evaluate_condition ( line, 1, hash );

		state.active = value;
		state.taken = value;

	}

	conditions.push ( state );

}

void typelib::preprocessor::do_else ( directive_word word, const base::list < token >& line, const token& hash ) {

	if ( conditions.count ( ) <= frames.back ( ).conditions ) {

		complain ( hash, "#", directive_names [ static_cast < int32_t > ( word ) ], " without #if" );

		return;

	}

	if ( conditions.back ( ).seen_else )
		complain ( hash, "#", directive_names [ static_cast < int32_t > ( word ) ], " after #else" );

	if ( word == directive_word::ELSE ) {

		condition_state& state = conditions.back ( );

		state.seen_else = true;
		state.active = state.outer && !state.taken;
		state.taken = true;

		return;

	}

	if ( !conditions.back ( ).outer || conditions.back ( ).taken ) {

		conditions.back ( ).active = false;

		return;

	}

	bool value = false;

	if ( word == directive_word::ELIFDEF || word == directive_word::ELIFNDEF ) {

		if ( line.count ( ) >= 2 && line [ 1 ].kind == token_kind::NAME )
			value = known_name ( line [ 1 ].text );

		if ( word == directive_word::ELIFNDEF )
			value = !value;

	} else {

		conditions.back ( ).active = false;
		value = evaluate_condition ( line, 1, hash );

	}

	condition_state& state = conditions.back ( );

	state.active = value;
	state.taken = value;

}

void typelib::preprocessor::do_endif ( const token& hash ) {

	if ( conditions.count ( ) <= frames.back ( ).conditions ) {

		complain ( hash, "#endif without #if" );

		return;

	}

	conditions.pop ( );

}

void typelib::preprocessor::emit_pack ( const token& site ) {

	if ( !output )
		return;

	token item;

	item.kind = token_kind::PACK;
	item.text = static_cast < uint32_t > ( pack_value );
	item.file = site.file;
	item.line = site.line;
	output->push ( item );

}

void typelib::preprocessor::do_pack ( const base::list < token >& line, int32_t from ) {

	int32_t n = line.count ( );

	if ( from >= n || line [ from ].kind != token_kind::PUNCT || line [ from ].punct != mark::OPEN_PAREN )
		return;

	bool push = false;
	bool pop = false;
	bool show = false;
	uint32_t label = 0;
	int32_t value = -1;
	uint32_t id_show = names.intern ( "show" );

	for ( int32_t i = from + 1; i < n; i++ ) {

		const token& item = line [ static_cast < size_t > ( i ) ];

		if ( item.kind == token_kind::PUNCT && item.punct == mark::CLOSE_PAREN )
			break;

		if ( item.kind == token_kind::NAME ) {

			if ( item.text == id_push )
				push = true;
			else if ( item.text == id_pop )
				pop = true;
			else if ( item.text == id_show )
				show = true;
			else
				label = item.text;

		} else if ( item.kind == token_kind::NUMBER ) {

			literal_value number = parse_number ( names.text ( item.text ), names.length ( item.text ) );

			if ( number.ok && !number.floating && number.value <= 64 )
				value = static_cast < int32_t > ( number.value );

		}

	}

	if ( show )
		return;

	if ( push ) {

		pack_entry entry;

		entry.value = pack_value;
		entry.label = label;
		packs.push ( entry );

		if ( value >= 0 )
			pack_value = value;

	} else if ( pop ) {

		if ( label ) {

			while ( !packs.empty ( ) ) {

				pack_entry entry = packs.back ( );

				packs.pop ( );

				if ( entry.label == label ) {

					pack_value = entry.value;

					break;

				}

			}

		} else if ( !packs.empty ( ) ) {

			pack_value = packs.back ( ).value;
			packs.pop ( );

		}

		if ( value >= 0 )
			pack_value = value;

	} else
		pack_value = value >= 0 ? value : 0;

	emit_pack ( line [ from ] );

}

void typelib::preprocessor::do_macro_stack ( const base::list < token >& line, int32_t from, bool push ) {

	int32_t n = line.count ( );

	if ( from + 2 >= n || line [ from ].punct != mark::OPEN_PAREN || line [ from + 1 ].kind != token_kind::STRING )
		return;

	base::list < char > text;

	decode_string ( names.text ( line [ from + 1 ].text ), names.length ( line [ from + 1 ].text ), text );

	uint32_t id = names.intern ( text.data ( ), text.count ( ) );

	if ( push ) {

		saved_macro& entry = saved.emplace ( );
		int32_t m = find_macro ( id );

		entry.name = id;
		entry.had = m >= 0;

		if ( m >= 0 )
			entry.value = macros [ static_cast < size_t > ( m ) ];

		return;

	}

	for ( int32_t i = saved.count ( ) - 1; i >= 0; i-- ) {

		if ( saved [ static_cast < size_t > ( i ) ].name != id )
			continue;

		int32_t m = make_macro ( id );
		macro_def& def = macros [ static_cast < size_t > ( m ) ];
		int32_t disabled = def.disabled;

		if ( saved [ static_cast < size_t > ( i ) ].had ) {

			def = saved [ static_cast < size_t > ( i ) ].value;
			def.defined = true;

		} else
			def.defined = false;

		def.disabled = disabled;
		saved.remove_at ( static_cast < size_t > ( i ) );

		return;

	}

}

void typelib::preprocessor::do_pragma ( const base::list < token >& line, int32_t from, const token& site ) {

	if ( from >= line.count ( ) )
		return;

	const token& head = line [ static_cast < size_t > ( from ) ];

	if ( head.kind != token_kind::NAME )
		return;

	if ( head.text == id_once ) {

		if ( !frames.empty ( ) )
			files [ static_cast < size_t > ( frames.back ( ).file ) ].once = true;

	} else if ( head.text == id_pack )
		do_pack ( line, from + 1 );
	else if ( head.text == id_push_macro )
		do_macro_stack ( line, from + 1, true );
	else if ( head.text == id_pop_macro )
		do_macro_stack ( line, from + 1, false );

}
