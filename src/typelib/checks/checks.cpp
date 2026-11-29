#include "typelib/checks/checks.h"
#include "typelib/printer/printer.h"
#include "typelib/cases/cases.h"
#include "typelib/paths/paths.h"
#include "platform/files/files.h"

bool typelib::spell_record ( const store& db, int32_t type, const base::list < uint32_t >& alias, base::list < char >& out ) {

	const type_entry& entry = db.types [ static_cast < size_t > ( type ) ];

	out.clear ( );

	if ( entry.name ) {

		if ( db.tag ( entry.name ) != type )
			return false;

		append_text ( out, entry.kind == type_kind::UNIFIED ? "union " : "struct " );
		append_text ( out, db.name_of ( entry.name ) );

		return true;

	}

	if ( !alias [ static_cast < size_t > ( type ) ] )
		return false;

	append_text ( out, db.name_of ( alias [ static_cast < size_t > ( type ) ] ) );

	return true;

}

void typelib::emit_check_program ( const store& db, const char* prologue, base::list < char >& out ) {

	base::list < uint32_t > alias;

	alias.fill ( db.types.size ( ), 0 );

	for ( int32_t i = 0; i < db.types.count ( ); i++ ) {

		const type_entry& entry = db.types [ static_cast < size_t > ( i ) ];

		if ( entry.kind != type_kind::TYPEDEF || !entry.name )
			continue;

		int32_t target = entry.target;

		while ( target >= 0 && db.types [ static_cast < size_t > ( target ) ].kind == type_kind::QUALIFIED )
			target = db.types [ static_cast < size_t > ( target ) ].target;

		if ( target >= 0 && db.is_record ( target ) && db.strip ( target ) == target && !alias [ static_cast < size_t > ( target ) ] )
			alias [ static_cast < size_t > ( target ) ] = entry.name;

	}

	out.clear ( );
	append_text ( out, prologue );
	append_text ( out, "\n#include <stdio.h>\n#include <stddef.h>\n" );
	append_text ( out, "static int bad, total;\n" );
	append_text ( out, "static void check ( const char *what, unsigned long long got, unsigned long long want ) { total++; if ( got != want ) { bad++; printf ( \"MISMATCH %s compiler=%llu plumb=%llu\\n\", what, got, want ); } }\n" );
	append_text ( out, "#ifdef _MSC_VER\n#define ALIGN_OF(T) __alignof ( T )\n#else\n#define ALIGN_OF(T) __alignof__ ( T )\n#endif\n" );
	append_text ( out, "#define Z(T, s, a) do { check ( \"sizeof(\" #T \")\", sizeof ( T ), s ); check ( \"alignof(\" #T \")\", ALIGN_OF ( T ), a ); } while ( 0 )\n" );
	append_text ( out, "#define O(T, m, o) check ( \"offsetof(\" #T \", \" #m \")\", offsetof ( T, m ), o )\n" );

	int32_t parts = 0;
	int32_t in_part = 0;
	base::list < char > spelled;

	auto open_part = [ & ] ( ) {

		append_text ( out, "static void part" );
		append_number ( out, parts++ );
		append_text ( out, " ( void ) {\n" );
		in_part = 0;

	};

	open_part ( );

	auto fields = [ & ] ( auto& self, int32_t record, int64_t base, int32_t depth ) -> void {

		int32_t stripped = db.strip ( record );

		if ( stripped < 0 || depth > 16 )
			return;

		const type_entry& entry = db.types [ static_cast < size_t > ( stripped ) ];

		for ( int32_t i = 0; i < entry.count; i++ ) {

			const field_entry& item = db.fields [ static_cast < size_t > ( entry.first + i ) ];

			if ( !item.name ) {

				if ( db.is_record ( item.type ) )
					self ( self, item.type, base + item.offset, depth + 1 );

				continue;

			}

			if ( item.flags & FIELD_BITFIELD )
				continue;

			append_text ( out, "O(" );

			for ( char c : spelled )
				out.push ( c );

			append_text ( out, ", " );
			append_text ( out, db.name_of ( item.name ) );
			append_text ( out, ", " );
			append_number ( out, base + item.offset );
			append_text ( out, ");\n" );
			in_part++;

		}

	};

	for ( int32_t i = 0; i < db.types.count ( ); i++ ) {

		const type_entry& entry = db.types [ static_cast < size_t > ( i ) ];

		if ( ( entry.kind != type_kind::STRUCTURE && entry.kind != type_kind::UNIFIED ) || !( entry.flags & TYPE_COMPLETE ) )
			continue;

		if ( !spell_record ( db, i, alias, spelled ) )
			continue;

		if ( in_part > 1500 ) {

			append_text ( out, "}\n" );
			open_part ( );

		}

		append_text ( out, "Z(" );

		for ( char c : spelled )
			out.push ( c );

		append_text ( out, ", " );
		int32_t spelled_type = entry.name ? i : db.typedef_named ( alias [ static_cast < size_t > ( i ) ] );

		append_number ( out, db.size_of ( spelled_type ) );
		append_text ( out, ", " );
		append_number ( out, db.align_of ( spelled_type ) );
		append_text ( out, ");\n" );
		in_part += 2;
		fields ( fields, i, 0, 0 );

	}

	append_text ( out, "}\nint main ( void ) {\n" );

	for ( int32_t i = 0; i < parts; i++ ) {

		append_text ( out, "part" );
		append_number ( out, i );
		append_text ( out, " ( );\n" );

	}

	append_text ( out, "printf ( \"checked %d, mismatches %d\\n\", total, bad );\nreturn 0;\n}\n" );

}

bool typelib::write_check_program ( const store& db, const char* prologue, const wchar_t* path ) {

	base::list < char > text;

	emit_check_program ( db, prologue, text );

	return write_text_file ( path, text );

}

int32_t typelib::emit_case_programs ( const wchar_t* folder ) {

	base::list < uint8_t > done;
	int32_t written = 0;

	done.fill ( static_cast < size_t > ( layout_case_count ), 0 );

	auto same = [ ] ( const char* a, const char* b ) {

		while ( *a && *a == *b ) {

			a++;
			b++;

		}

		return *a == *b;

	};

	for ( int32_t i = 0; i < layout_case_count; i++ ) {

		const layout_case& head = layout_cases [ i ];

		if ( done [ static_cast < size_t > ( i ) ] || head.target == target_kind::LINUX_ARM64 )
			continue;

		base::list < char > text;
		int32_t checks = 0;

		append_text ( text, "#include <stdio.h>\n#include <stddef.h>\n#ifdef _MSC_VER\n#define ALIGN_OF(T) __alignof ( T )\n#pragma warning(disable:4200)\n#else\n#define ALIGN_OF(T) __alignof__ ( T )\n#endif\n" );
		append_text ( text, "static int bad;\nstatic void check ( const char *what, long long got, long long want ) { if ( got != want ) { bad++; printf ( \"MISMATCH %s compiler=%lld plumb=%lld\\n\", what, got, want ); } }\n#line 1\n" );

		if ( head.prelude [ 0 ] ) {

			append_text ( text, head.prelude );
			text.push ( '\n' );

		}

		append_text ( text, head.source );
		append_text ( text, "\nint main ( void ) {\n" );

		for ( int32_t k = i; k < layout_case_count; k++ ) {

			const layout_case& item = layout_cases [ k ];

			if ( item.target != head.target || !same ( item.prelude, head.prelude ) || !same ( item.source, head.source ) )
				continue;

			done [ static_cast < size_t > ( k ) ] = 1;

			const char* open = nullptr;

			if ( item.check == check_kind::SIZE )
				open = "sizeof ( ";
			else if ( item.check == check_kind::ALIGN )
				open = "ALIGN_OF ( ";
			else if ( item.check == check_kind::OFFSET )
				open = "offsetof ( ";
			else if ( item.check == check_kind::CONSTANT )
				open = "(long long) ( ";
			else
				continue;

			append_text ( text, "check ( \"" );
			append_text ( text, item.label );
			append_text ( text, "\", (long long) " );
			append_text ( text, open );
			append_text ( text, item.subject );

			if ( item.check == check_kind::OFFSET ) {

				append_text ( text, ", " );
				append_text ( text, item.member );

			}

			append_text ( text, " ), " );
			append_number ( text, item.expected );
			append_text ( text, "ll );\n" );
			checks++;

		}

		append_text ( text, "printf ( \"done %d\\n\", bad );\nreturn 0;\n}\n" );

		if ( !checks )
			continue;

		base::list < char > name;

		append_text ( name, "case-" );
		append_number ( name, i );
		name.push ( '-' );
		append_text ( name, target_names [ static_cast < int32_t > ( head.target ) ] );
		append_text ( name, ".c" );
		name.push ( 0 );

		base::list < wchar_t > wide;
		base::list < wchar_t > path;

		for ( char c : name )
			wide.push ( static_cast < wchar_t > ( c ) );

		join_wide ( folder, wide.data ( ), path );

		if ( write_text_file ( path.data ( ), text ) )
			written++;

	}

	return written;

}

bool typelib::write_text_file ( const wchar_t* path, const base::list < char >& text ) {

	int64_t handle = platform::open_write ( path );

	if ( handle == platform::no_file )
		return false;

	int64_t done = platform::write ( handle, text.data ( ), static_cast < uint64_t > ( text.count ( ) ) );
	bool ok = done == text.count ( ) && platform::flush ( handle );

	platform::close ( handle );

	return ok;

}
