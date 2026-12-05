#include "procinfo/model/model.h"

void procinfo::protect_text ( uint32_t protect, base::writer& out ) {

	uint32_t low = protect & 0xFF;
	const wchar_t* text = L"---";

	switch ( low ) {

		case 0x01: text = L"---"; break;
		case 0x02: text = L"R--"; break;
		case 0x04: text = L"RW-"; break;
		case 0x08: text = L"RC-"; break;
		case 0x10: text = L"--X"; break;
		case 0x20: text = L"R-X"; break;
		case 0x40: text = L"RWX"; break;
		case 0x80: text = L"RCX"; break;
		default: break;

	}

	out.add ( text );

	if ( protect & 0x100 )
		out.add ( L" guard" );

	if ( protect & 0x200 )
		out.add ( L" nocache" );

	if ( protect & 0x400 )
		out.add ( L" wc" );

}

const wchar_t* procinfo::thread_state_name ( uint32_t state, uint32_t reason ) {

	switch ( state ) {

		case 0: return L"Initialized";
		case 1: return L"Ready";
		case 2: return L"Running";
		case 3: return L"Standby";
		case 4: return L"Terminated";
		case 6: return L"Transition";
		case 7: return L"Deferred ready";
		case 5: break;
		default: return L"Unknown";

	}

	switch ( reason ) {

		case 4:
		case 11: return L"Waiting: delay";
		case 5:
		case 12: return L"Suspended";
		case 6:
		case 13: return L"Waiting: user";
		case 15: return L"Waiting: queue";
		case 0:
		case 7: return L"Waiting: executive";
		case 16: return L"Waiting: LPC";
		case 17: return L"Waiting: LPC reply";
		case 31: return L"Waiting: alert";
		default: return L"Waiting";

	}

}

const wchar_t* procinfo::leaf_name ( const wchar_t* path ) {

	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; at && *at; at++ ) {

		if ( *at == L'\\' || *at == L'/' )
			leaf = at + 1;

	}

	return leaf ? leaf : L"";

}

void procinfo::annotate_regions ( base::list < region_row >& regions, const base::list < thread_row >& threads, const base::list < heap_row >& heaps, const base::list < module_row >& modules ) {

	for ( const thread_row& item : threads ) {

		if ( !item.stack_base )
			continue;

		uint64_t allocation = 0;

		for ( const region_row& area : regions ) {

			if ( item.stack_base - 1 >= area.base && item.stack_base - 1 < area.base + area.size )
				allocation = area.allocation ? area.allocation : area.base;

		}

		if ( !allocation )
			continue;

		base::writer label;

		label.add ( L"Stack of thread " ).number ( item.id );

		for ( region_row& area : regions ) {

			if ( area.owner.empty ( ) && area.allocation == allocation )
				area.owner.set ( label.text ( ) );

		}

	}

	for ( region_row& area : regions ) {

		if ( !area.owner.empty ( ) )
			continue;

		uint64_t end = area.base + area.size;

		for ( const module_row& item : modules ) {

			if ( area.base >= item.base && area.base < item.base + item.size ) {

				area.owner.set ( item.name.get ( ) );

				break;

			}

		}

		if ( !area.owner.empty ( ) )
			continue;

		for ( const thread_row& item : threads ) {

			if ( item.teb && item.teb >= area.base && item.teb < end ) {

				base::writer label;

				label.add ( L"TEB of thread " ).number ( item.id );
				area.owner.set ( label.text ( ) );

				break;

			}

		}

		if ( !area.owner.empty ( ) )
			continue;

		for ( const heap_row& item : heaps ) {

			if ( area.allocation == item.base || area.base == item.base ) {

				area.owner.set ( item.flags.empty ( ) ? L"Heap" : item.flags.get ( ) );

				break;

			}

		}

	}

}

void procinfo::heap_sizes ( base::list < heap_row >& heaps, const base::list < region_row >& regions ) {

	for ( heap_row& item : heaps ) {

		item.size = 0;
		item.regions = 0;

		for ( const region_row& area : regions ) {

			if ( area.allocation == item.base || area.base == item.base ) {

				item.size += area.size;
				item.regions++;

			}

		}

	}

}
