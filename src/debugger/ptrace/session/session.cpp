#include "debugger/ptrace/session/session.h"

#if defined ( __linux__ )

#include "debugger/ptrace/calls/calls.h"
#include "debugger/ptrace/events/events.h"
#include "debugger/ptrace/state/state.h"
#include "debugger/remote/session/session.h"
#include "debugger/remote/target/target.h"
#include "platform/files/files.h"
#include "platform/threads/threads.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const wchar_t* const debugger::names64 [ ] = { L"RAX", L"RCX", L"RDX", L"RBX", L"RSP", L"RBP", L"RSI", L"RDI", L"R8", L"R9", L"R10", L"R11", L"R12", L"R13", L"R14", L"R15", L"RIP", L"RFLAGS" };

const wchar_t* const debugger::names32 [ ] = { L"EAX", L"ECX", L"EDX", L"EBX", L"ESP", L"EBP", L"ESI", L"EDI", L"", L"", L"", L"", L"", L"", L"", L"", L"EIP", L"EFLAGS" };

const wchar_t* debugger::register_name ( int32_t index, bool wide ) {

	if ( index < 0 || index >= 18 )
		return L"";

	return wide ? names64 [ index ] : names32 [ index ];

}

int32_t debugger::processes ( base::list < process_entry >& out ) {

	base::list < platform::folder_entry > entries;

	out.clear ( );

	if ( !platform::list_folder ( L"/proc", entries ) )
		return 0;

	for ( const platform::folder_entry& entry : entries ) {

		uint32_t id = 0;
		const wchar_t* p = entry.name.get ( );

		for ( ; *p >= L'0' && *p <= L'9'; p++ )
			id = id * 10 + static_cast < uint32_t > ( *p - L'0' );

		if ( !id || *p )
			continue;

		char name [ 260 ] = { };
		int32_t got = trace::read_proc ( static_cast < int32_t > ( id ), "comm", name, 260 );

		if ( got <= 0 )
			continue;

		process_entry& item = out.emplace ( );

		item.id = id;

		for ( int32_t i = 0; i < got && i < 259 && name [ i ] && name [ i ] != '\n'; i++ )
			item.name [ i ] = static_cast < wchar_t > ( static_cast < uint8_t > ( name [ i ] ) );

		if ( out.count ( ) >= 4096 )
			break;

	}

	return out.count ( );

}

bool debugger::launch ( uint32_t id, const wchar_t* path, const wchar_t* arguments, const wchar_t* module, uint64_t entry_rva, bool wide ) {

	if ( remote::active ( ) )
		return false;

	remote::release ( );

	if ( active ( ) )
		return false;

	if ( trace::bridge.worker ) {

		platform::join_threads ( &trace::bridge.worker, 1 );
		trace::bridge.worker = nullptr;

	}

	trace::inferior_state& target = trace::inferior;

	base::copy_text ( path ? path : L"", target.path, 600 );
	base::copy_text ( arguments ? arguments : L"", target.arguments, 1000 );
	base::copy_text ( module ? module : L"", target.module, 260 );
	target.attach_id = static_cast < int32_t > ( id );
	target.entry = target.module [ 0 ] ? 0 : entry_rva;
	target.wide = wide;
	target.process = 0;
	target.alive = false;
	target.paused = false;
	target.entry_reached = id != 0;
	target.stepping_out = false;
	target.killing = false;
	target.image_base = 0;
	target.focus = 0;
	target.synced_serial = -1;
	target.hardware_synced = -1;
	target.cover_synced = -1;
	target.synced_base = 0;
	target.hardware_base = 0;
	target.threads.clear ( );
	target.children.clear ( );
	target.points.clear ( );
	target.cover.clear ( );

	for ( hardware_point& item : target.hardware )
		item = hardware_point ( );

	trace::bridge.pending = 0;
	trace::bridge.run_target = 0;

	trace::bridge.guard.enter ( );

	uint32_t serial = trace::bridge.published.serial;

	trace::bridge.published = snapshot ( );
	trace::bridge.published.serial = serial + 1;
	trace::bridge.loaded.clear ( );
	trace::bridge.changes.clear ( );

#if defined ( __x86_64__ )
	trace::bridge.published.state = status::RUNNING;
#else
	trace::bridge.published.state = status::FAILED;
	base::copy_text ( L"Debugging on ARM64 Linux isn't available yet", trace::bridge.published.note, 200 );
#endif

	trace::bridge.guard.leave ( );

#if defined ( __x86_64__ )
	trace::bridge.worker = platform::start_thread ( trace::worker_main, nullptr );

	return trace::bridge.worker != nullptr;
#else
	return false;
#endif

}

bool debugger::start ( const wchar_t* path, const wchar_t* arguments, const wchar_t* module, uint64_t entry_rva, bool wide ) {

	return launch ( 0, path, arguments, module, entry_rva, wide );

}

bool debugger::attach ( uint32_t process_id, const wchar_t* module, uint64_t entry_rva, bool wide ) {

	return process_id && launch ( process_id, L"", L"", module, entry_rva, wide );

}

void debugger::send ( order value ) {

	if ( remote::engaged ( ) ) {

		remote::send ( value );

		return;

	}

	__atomic_store_n ( &trace::bridge.pending, static_cast < int32_t > ( value ), __ATOMIC_RELEASE );

}

void debugger::run_to ( uint64_t rva ) {

	if ( remote::engaged ( ) ) {

		remote::run_to ( rva );

		return;

	}

	snapshot now = read ( );

	trace::bridge.run_target = now.image_base ? now.image_base + rva : 0;
	send ( order::RUN_TO );

}

debugger::snapshot debugger::read ( ) {

	if ( remote::engaged ( ) )
		return remote::read ( );

	trace::bridge.guard.enter_shared ( );

	snapshot value = trace::bridge.published;

	trace::bridge.guard.leave_shared ( );

	return value;

}

bool debugger::active ( ) {

	snapshot value = read ( );

	return value.state == status::RUNNING || value.state == status::PAUSED;

}

void debugger::log_text ( const wchar_t* text ) {

	trace::log_line ( text );

}

bool debugger::features_supported ( ) {

#if defined ( __x86_64__ )
	return !remote::engaged ( );
#else
	return false;
#endif

}

bool debugger::write_register ( int32_t index, uint64_t value ) {

	if ( remote::engaged ( ) )
		return remote::write_register ( index, value );

	if ( !active ( ) || index < 0 || index >= 18 )
		return false;

	trace::register_change change;

	change.index = index;
	change.value = value;

	return trace::queue_change ( change );

}

bool debugger::write_vector ( int32_t index, const uint8_t* bytes, int32_t size ) {

	if ( remote::engaged ( ) || !active ( ) || !bytes || size <= 0 || size > 32 )
		return false;

	trace::register_change change;

	change.index = index;
	change.vector = true;
	change.size = size;
	__builtin_memcpy ( change.bytes, bytes, static_cast < size_t > ( size ) );

	return trace::queue_change ( change );

}

void debugger::set_point_specs ( const point_spec* specs, int32_t count ) {

}

bool debugger::take_log ( wchar_t* out, int32_t room ) {

	if ( remote::take_log ( out, room ) )
		return true;

	bool found = false;

	trace::bridge.guard.enter ( );

	if ( !trace::bridge.messages.empty ( ) ) {

		base::copy_text ( trace::bridge.messages [ 0 ].get ( ), out, room );
		trace::bridge.messages.remove_at ( 0 );
		found = true;

	}

	trace::bridge.guard.leave ( );

	if ( !found && room > 0 )
		out [ 0 ] = 0;

	return found;

}

int32_t debugger::regions ( base::list < memory_region >& out ) {

	if ( remote::engaged ( ) )
		return remote::regions ( out );

	out.clear ( );

	int32_t process = trace::inferior.process;

	if ( !process )
		return 0;

	base::list < char > text;

	text.resize ( 1 << 20 );

	if ( trace::read_proc ( process, "maps", text.data ( ), text.count ( ) ) <= 0 )
		return 0;

	const char* at = text.data ( );

	while ( *at ) {

		uint64_t start = 0;
		uint64_t end = 0;

		while ( ( *at >= '0' && *at <= '9' ) || ( *at >= 'a' && *at <= 'f' ) )
			start = start * 16 + static_cast < uint64_t > ( *at <= '9' ? *at - '0' : *at - 'a' + 10 ), at++;

		if ( *at == '-' )
			at++;

		while ( ( *at >= '0' && *at <= '9' ) || ( *at >= 'a' && *at <= 'f' ) )
			end = end * 16 + static_cast < uint64_t > ( *at <= '9' ? *at - '0' : *at - 'a' + 10 ), at++;

		while ( *at == ' ' )
			at++;

		bool readable = at [ 0 ] == 'r';
		bool writable = at [ 0 ] && at [ 1 ] == 'w';
		bool executable = at [ 0 ] && at [ 1 ] && at [ 2 ] == 'x';
		bool image = false;
		int32_t spaces = 0;
		wchar_t label [ 40 ] = { };
		const char* leaf = nullptr;

		while ( *at && *at != '\n' ) {

			if ( *at == ' ' && at [ 1 ] != ' ' )
				spaces++;

			if ( spaces >= 4 && *at == '/' ) {

				image = true;
				leaf = at + 1;

			}

			if ( spaces >= 4 && *at == '[' && !label [ 0 ] ) {

				int32_t length = 0;

				for ( const char* c = at + 1; *c && *c != ']' && *c != '\n' && length < 39; c++ )
					label [ length++ ] = static_cast < wchar_t > ( *c == ':' ? L' ' : *c );

				label [ length ] = 0;

			}

			at++;

		}

		if ( !label [ 0 ] && leaf ) {

			int32_t length = 0;

			for ( const char* c = leaf; c < at && *c != ' ' && length < 39; c++ )
				label [ length++ ] = static_cast < wchar_t > ( *c );

			label [ length ] = 0;

		} else if ( !label [ 0 ] )
			base::copy_text ( L"anonymous", label, 40 );

		if ( *at == '\n' )
			at++;

		if ( !readable || end <= start )
			continue;

		memory_region& item = out.emplace ( );

		item.base = start;
		item.size = end - start;
		item.writable = writable;
		item.executable = executable;
		item.image = image;
		base::copy_text ( label, item.name, 40 );

	}

	return out.count ( );

}

int32_t debugger::modules ( base::list < module_info >& out ) {

	if ( remote::engaged ( ) )
		return remote::modules ( out );

	out.clear ( );

	trace::bridge.guard.enter_shared ( );

	for ( const module_info& item : trace::bridge.loaded )
		out.push ( item );

	trace::bridge.guard.leave_shared ( );

	return out.count ( );

}

#endif