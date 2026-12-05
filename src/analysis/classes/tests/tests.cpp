#ifdef PLUMB_HARNESS

#include "analysis/classes/tests/tests.h"
#include "analysis/classes/itanium/itanium.h"
#include "analysis/classes/vtables/vtables.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t analysis::classes_self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"classes fail " ).add ( what ).add ( L"\n" );

	};

	wchar_t name [ 256 ];

	verify ( itanium_type_name ( "6Animal", name, 256 ) && base::same_text ( name, L"Animal" ), L"plain type name" );
	verify ( itanium_type_name ( "N3zoo6AnimalE", name, 256 ) && base::same_text ( name, L"zoo::Animal" ), L"nested type name" );
	verify ( itanium_type_name ( "N3zoo4CageIiEE", name, 256 ) && base::same_text ( name, L"zoo::Cage<int>" ), L"template type name" );
	verify ( !itanium_type_name ( "hello world", name, 256 ) && !itanium_type_name ( "Animal", name, 256 ), L"text that is not a type name" );

	const uint64_t animal [ 3 ] = { 0x1000, 0x1010, 0x1020 };
	const uint64_t dog [ 4 ] = { 0x2000, 0x1010, 0x2020, 0x2030 };
	const uint64_t stranger [ 3 ] = { 0x3000, 0x3010, 0x3020 };
	const uint64_t shape [ 3 ] = { 0x9000, 0x9000, 0x9000 };
	const uint64_t circle [ 3 ] = { 0x4000, 0x4010, 0x4020 };

	verify ( shared_slots ( animal, 3, dog, 4 ) == 1, L"shared slots count inherited methods" );
	verify ( base_of ( animal, 3, dog, 4 ) && !base_of ( dog, 4, animal, 3 ), L"a base shares slots and is no larger" );
	verify ( !base_of ( stranger, 3, dog, 4 ), L"unrelated vtables are not bases" );
	verify ( base_of ( shape, 3, circle, 3 ) && !base_of ( circle, 3, shape, 3 ), L"an all-pure base is a base" );
	verify ( !base_of ( animal, 3, animal, 3 ), L"a vtable is not its own base" );

	base::writer line;

	line.add ( notes.text ( ) ).add ( L"classes: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return failed;

}

#endif
