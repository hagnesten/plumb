#include "analysis/interrupts/interrupts.h"
#include "x86/decoder/decoder.h"
#include "base/utility/utility.h"

const analysis::interrupt_service analysis::interrupt_services [ ] = {
	{ 0x05, false, L"BIOS" },
	{ 0x10, false, L"Video" },
	{ 0x11, false, L"BIOS" },
	{ 0x12, false, L"BIOS" },
	{ 0x13, false, L"Disk" },
	{ 0x14, false, L"Serial" },
	{ 0x15, false, L"System" },
	{ 0x16, false, L"Keyboard" },
	{ 0x17, false, L"Printer" },
	{ 0x18, false, L"BIOS" },
	{ 0x19, false, L"BIOS" },
	{ 0x1A, false, L"Clock" },
	{ 0x20, false, L"DOS" },
	{ 0x21, false, L"DOS" },
	{ 0x25, false, L"DOS" },
	{ 0x26, false, L"DOS" },
	{ 0x27, false, L"DOS" },
	{ 0x28, false, L"DOS" },
	{ 0x29, false, L"DOS" },
	{ 0x2F, true, L"Multiplex" },
	{ 0x31, true, L"DPMI" },
	{ 0x33, true, L"Mouse" },
	{ 0x67, false, L"EMS" },
};

const int32_t analysis::interrupt_service_count = static_cast < int32_t > ( sizeof ( interrupt_services ) / sizeof ( interrupt_services [ 0 ] ) );

const analysis::interrupt_name analysis::interrupt_names [ ] = {
	{ 0x05, interrupt_whole, L"print screen" },
	{ 0x11, interrupt_whole, L"get equipment list" },
	{ 0x12, interrupt_whole, L"get conventional memory size" },
	{ 0x18, interrupt_whole, L"boot failure or ROM BASIC" },
	{ 0x19, interrupt_whole, L"bootstrap loader" },
	{ 0x20, interrupt_whole, L"terminate program" },
	{ 0x25, interrupt_whole, L"absolute disk read" },
	{ 0x26, interrupt_whole, L"absolute disk write" },
	{ 0x27, interrupt_whole, L"terminate and stay resident" },
	{ 0x28, interrupt_whole, L"idle" },
	{ 0x29, interrupt_whole, L"fast console output" },
	{ 0x10, 0x00, L"set video mode" },
	{ 0x10, 0x01, L"set cursor shape" },
	{ 0x10, 0x02, L"set cursor position" },
	{ 0x10, 0x03, L"get cursor position and shape" },
	{ 0x10, 0x04, L"read light pen" },
	{ 0x10, 0x05, L"select display page" },
	{ 0x10, 0x06, L"scroll window up" },
	{ 0x10, 0x07, L"scroll window down" },
	{ 0x10, 0x08, L"read character and attribute" },
	{ 0x10, 0x09, L"write character and attribute" },
	{ 0x10, 0x0A, L"write character" },
	{ 0x10, 0x0B, L"set palette or border" },
	{ 0x10, 0x0C, L"write pixel" },
	{ 0x10, 0x0D, L"read pixel" },
	{ 0x10, 0x0E, L"teletype output" },
	{ 0x10, 0x0F, L"get video mode" },
	{ 0x10, 0x10, L"palette registers" },
	{ 0x10, 0x11, L"character generator" },
	{ 0x10, 0x12, L"alternate select" },
	{ 0x10, 0x13, L"write string" },
	{ 0x10, 0x1A, L"display combination code" },
	{ 0x10, 0x1B, L"get functionality information" },
	{ 0x10, 0x1C, L"save or restore video state" },
	{ 0x10, 0x4F, L"VESA BIOS extension" },
	{ 0x13, 0x00, L"reset disk system" },
	{ 0x13, 0x01, L"get status of last operation" },
	{ 0x13, 0x02, L"read sectors" },
	{ 0x13, 0x03, L"write sectors" },
	{ 0x13, 0x04, L"verify sectors" },
	{ 0x13, 0x05, L"format track" },
	{ 0x13, 0x08, L"get drive parameters" },
	{ 0x13, 0x09, L"initialize drive parameters" },
	{ 0x13, 0x0C, L"seek to cylinder" },
	{ 0x13, 0x0D, L"alternate disk reset" },
	{ 0x13, 0x10, L"test drive ready" },
	{ 0x13, 0x11, L"recalibrate drive" },
	{ 0x13, 0x15, L"get disk type" },
	{ 0x13, 0x16, L"detect disk change" },
	{ 0x13, 0x17, L"set disk type for format" },
	{ 0x13, 0x18, L"set media type for format" },
	{ 0x13, 0x41, L"check extensions present" },
	{ 0x13, 0x42, L"extended read sectors" },
	{ 0x13, 0x43, L"extended write sectors" },
	{ 0x13, 0x44, L"extended verify sectors" },
	{ 0x13, 0x45, L"lock or unlock drive" },
	{ 0x13, 0x46, L"eject media" },
	{ 0x13, 0x47, L"extended seek" },
	{ 0x13, 0x48, L"get extended drive parameters" },
	{ 0x13, 0x4B, L"terminate disk emulation" },
	{ 0x14, 0x00, L"initialize port" },
	{ 0x14, 0x01, L"send character" },
	{ 0x14, 0x02, L"receive character" },
	{ 0x14, 0x03, L"get port status" },
	{ 0x15, 0x24, L"A20 gate control" },
	{ 0x15, 0x41, L"wait on external event" },
	{ 0x15, 0x4F, L"keyboard intercept" },
	{ 0x15, 0x53, L"APM function" },
	{ 0x15, 0x86, L"wait" },
	{ 0x15, 0x87, L"copy extended memory" },
	{ 0x15, 0x88, L"get extended memory size" },
	{ 0x15, 0x89, L"switch to protected mode" },
	{ 0x15, 0xC0, L"get system configuration" },
	{ 0x15, 0xC2, L"pointing device function" },
	{ 0x15, 0xE8, L"query memory map or size" },
	{ 0x16, 0x00, L"read key" },
	{ 0x16, 0x01, L"check for key" },
	{ 0x16, 0x02, L"get shift flags" },
	{ 0x16, 0x03, L"set typematic rate" },
	{ 0x16, 0x05, L"store key in buffer" },
	{ 0x16, 0x10, L"read extended key" },
	{ 0x16, 0x11, L"check for extended key" },
	{ 0x16, 0x12, L"get extended shift flags" },
	{ 0x17, 0x00, L"print character" },
	{ 0x17, 0x01, L"initialize printer" },
	{ 0x17, 0x02, L"get printer status" },
	{ 0x1A, 0x00, L"get system time" },
	{ 0x1A, 0x01, L"set system time" },
	{ 0x1A, 0x02, L"read real-time clock time" },
	{ 0x1A, 0x03, L"set real-time clock time" },
	{ 0x1A, 0x04, L"read real-time clock date" },
	{ 0x1A, 0x05, L"set real-time clock date" },
	{ 0x1A, 0x06, L"set real-time clock alarm" },
	{ 0x1A, 0x07, L"reset real-time clock alarm" },
	{ 0x1A, 0xB1, L"PCI BIOS function" },
	{ 0x1A, 0xBB, L"TPM function" },
	{ 0x21, 0x00, L"terminate program" },
	{ 0x21, 0x01, L"read character with echo" },
	{ 0x21, 0x02, L"write character" },
	{ 0x21, 0x03, L"read auxiliary input" },
	{ 0x21, 0x04, L"write auxiliary output" },
	{ 0x21, 0x05, L"write printer output" },
	{ 0x21, 0x06, L"direct console input or output" },
	{ 0x21, 0x07, L"direct character input" },
	{ 0x21, 0x08, L"character input without echo" },
	{ 0x21, 0x09, L"write string" },
	{ 0x21, 0x0A, L"buffered keyboard input" },
	{ 0x21, 0x0B, L"check input status" },
	{ 0x21, 0x0C, L"flush buffer and read" },
	{ 0x21, 0x0D, L"disk reset" },
	{ 0x21, 0x0E, L"select drive" },
	{ 0x21, 0x0F, L"open file with FCB" },
	{ 0x21, 0x10, L"close file with FCB" },
	{ 0x21, 0x11, L"find first file with FCB" },
	{ 0x21, 0x12, L"find next file with FCB" },
	{ 0x21, 0x13, L"delete file with FCB" },
	{ 0x21, 0x14, L"sequential read with FCB" },
	{ 0x21, 0x15, L"sequential write with FCB" },
	{ 0x21, 0x16, L"create file with FCB" },
	{ 0x21, 0x17, L"rename file with FCB" },
	{ 0x21, 0x19, L"get current drive" },
	{ 0x21, 0x1A, L"set disk transfer address" },
	{ 0x21, 0x1B, L"get default drive data" },
	{ 0x21, 0x1C, L"get drive data" },
	{ 0x21, 0x1F, L"get default drive parameter block" },
	{ 0x21, 0x21, L"random read with FCB" },
	{ 0x21, 0x22, L"random write with FCB" },
	{ 0x21, 0x23, L"get file size with FCB" },
	{ 0x21, 0x24, L"set random record number" },
	{ 0x21, 0x25, L"set interrupt vector" },
	{ 0x21, 0x26, L"create program segment prefix" },
	{ 0x21, 0x27, L"random block read with FCB" },
	{ 0x21, 0x28, L"random block write with FCB" },
	{ 0x21, 0x29, L"parse filename" },
	{ 0x21, 0x2A, L"get date" },
	{ 0x21, 0x2B, L"set date" },
	{ 0x21, 0x2C, L"get time" },
	{ 0x21, 0x2D, L"set time" },
	{ 0x21, 0x2E, L"set verify flag" },
	{ 0x21, 0x2F, L"get disk transfer address" },
	{ 0x21, 0x30, L"get DOS version" },
	{ 0x21, 0x31, L"terminate and stay resident" },
	{ 0x21, 0x32, L"get drive parameter block" },
	{ 0x21, 0x33, L"get or set Ctrl-Break checking" },
	{ 0x21, 0x34, L"get InDOS flag address" },
	{ 0x21, 0x35, L"get interrupt vector" },
	{ 0x21, 0x36, L"get free disk space" },
	{ 0x21, 0x37, L"get or set switch character" },
	{ 0x21, 0x38, L"get or set country information" },
	{ 0x21, 0x39, L"create directory" },
	{ 0x21, 0x3A, L"remove directory" },
	{ 0x21, 0x3B, L"set current directory" },
	{ 0x21, 0x3C, L"create file" },
	{ 0x21, 0x3D, L"open file" },
	{ 0x21, 0x3E, L"close file" },
	{ 0x21, 0x3F, L"read file or device" },
	{ 0x21, 0x40, L"write file or device" },
	{ 0x21, 0x41, L"delete file" },
	{ 0x21, 0x42, L"move file pointer" },
	{ 0x21, 0x43, L"get or set file attributes" },
	{ 0x21, 0x44, L"device I/O control" },
	{ 0x21, 0x45, L"duplicate handle" },
	{ 0x21, 0x46, L"force duplicate handle" },
	{ 0x21, 0x47, L"get current directory" },
	{ 0x21, 0x48, L"allocate memory" },
	{ 0x21, 0x49, L"free memory" },
	{ 0x21, 0x4A, L"resize memory block" },
	{ 0x21, 0x4B, L"load or execute program" },
	{ 0x21, 0x4C, L"terminate with return code" },
	{ 0x21, 0x4D, L"get return code" },
	{ 0x21, 0x4E, L"find first file" },
	{ 0x21, 0x4F, L"find next file" },
	{ 0x21, 0x50, L"set PSP address" },
	{ 0x21, 0x51, L"get PSP address" },
	{ 0x21, 0x52, L"get list of lists" },
	{ 0x21, 0x54, L"get verify flag" },
	{ 0x21, 0x56, L"rename file" },
	{ 0x21, 0x57, L"get or set file date and time" },
	{ 0x21, 0x58, L"get or set allocation strategy" },
	{ 0x21, 0x59, L"get extended error" },
	{ 0x21, 0x5A, L"create temporary file" },
	{ 0x21, 0x5B, L"create new file" },
	{ 0x21, 0x5C, L"lock or unlock file region" },
	{ 0x21, 0x5D, L"server function call" },
	{ 0x21, 0x5E, L"network machine name or printer setup" },
	{ 0x21, 0x5F, L"network redirection" },
	{ 0x21, 0x60, L"canonicalize path" },
	{ 0x21, 0x62, L"get PSP address" },
	{ 0x21, 0x63, L"get lead byte table" },
	{ 0x21, 0x65, L"get extended country information" },
	{ 0x21, 0x66, L"get or set code page" },
	{ 0x21, 0x67, L"set handle count" },
	{ 0x21, 0x68, L"commit file" },
	{ 0x21, 0x69, L"get or set disk serial number" },
	{ 0x21, 0x6C, L"extended open or create" },
	{ 0x21, 0x71, L"long filename function" },
	{ 0x2F, 0x0500, L"critical error handler installation check" },
	{ 0x2F, 0x1100, L"network redirector installation check" },
	{ 0x2F, 0x1600, L"Windows enhanced mode installation check" },
	{ 0x2F, 0x1605, L"Windows startup broadcast" },
	{ 0x2F, 0x1606, L"Windows exit broadcast" },
	{ 0x2F, 0x1680, L"release virtual machine time slice" },
	{ 0x2F, 0x1683, L"get current virtual machine ID" },
	{ 0x2F, 0x1687, L"get DPMI mode switch entry point" },
	{ 0x2F, 0x168F, L"close-aware application" },
	{ 0x2F, 0x1A00, L"ANSI.SYS installation check" },
	{ 0x2F, 0x4300, L"XMS installation check" },
	{ 0x2F, 0x4310, L"get XMS driver address" },
	{ 0x2F, 0x4A01, L"query free high memory area" },
	{ 0x2F, 0x4A02, L"allocate high memory area" },
	{ 0x2F, 0xAE00, L"installable command check" },
	{ 0x2F, 0xB700, L"APPEND installation check" },
	{ 0x31, 0x0000, L"allocate LDT descriptors" },
	{ 0x31, 0x0001, L"free LDT descriptor" },
	{ 0x31, 0x0002, L"segment to descriptor" },
	{ 0x31, 0x0003, L"get selector increment" },
	{ 0x31, 0x0006, L"get segment base address" },
	{ 0x31, 0x0007, L"set segment base address" },
	{ 0x31, 0x0008, L"set segment limit" },
	{ 0x31, 0x0009, L"set descriptor access rights" },
	{ 0x31, 0x000A, L"create alias descriptor" },
	{ 0x31, 0x000B, L"get descriptor" },
	{ 0x31, 0x000C, L"set descriptor" },
	{ 0x31, 0x0100, L"allocate DOS memory block" },
	{ 0x31, 0x0101, L"free DOS memory block" },
	{ 0x31, 0x0102, L"resize DOS memory block" },
	{ 0x31, 0x0200, L"get real-mode interrupt vector" },
	{ 0x31, 0x0201, L"set real-mode interrupt vector" },
	{ 0x31, 0x0202, L"get exception handler" },
	{ 0x31, 0x0203, L"set exception handler" },
	{ 0x31, 0x0204, L"get protected-mode interrupt vector" },
	{ 0x31, 0x0205, L"set protected-mode interrupt vector" },
	{ 0x31, 0x0300, L"simulate real-mode interrupt" },
	{ 0x31, 0x0301, L"call real-mode far procedure" },
	{ 0x31, 0x0302, L"call real-mode interrupt procedure" },
	{ 0x31, 0x0303, L"allocate real-mode callback" },
	{ 0x31, 0x0400, L"get DPMI version" },
	{ 0x31, 0x0500, L"get free memory information" },
	{ 0x31, 0x0501, L"allocate memory block" },
	{ 0x31, 0x0502, L"free memory block" },
	{ 0x31, 0x0503, L"resize memory block" },
	{ 0x31, 0x0600, L"lock linear region" },
	{ 0x31, 0x0800, L"map physical address" },
	{ 0x33, 0x0000, L"reset driver" },
	{ 0x33, 0x0001, L"show cursor" },
	{ 0x33, 0x0002, L"hide cursor" },
	{ 0x33, 0x0003, L"get position and buttons" },
	{ 0x33, 0x0004, L"set cursor position" },
	{ 0x33, 0x0007, L"set horizontal range" },
	{ 0x33, 0x0008, L"set vertical range" },
	{ 0x33, 0x000C, L"set event handler" },
	{ 0x33, 0x0014, L"swap event handler" },
	{ 0x33, 0x0024, L"get driver version" },
	{ 0x67, 0x40, L"get status" },
	{ 0x67, 0x41, L"get page frame address" },
	{ 0x67, 0x42, L"get page counts" },
	{ 0x67, 0x43, L"allocate pages" },
	{ 0x67, 0x44, L"map page" },
	{ 0x67, 0x45, L"release pages" },
	{ 0x67, 0x46, L"get version" },
};

const int32_t analysis::interrupt_name_count = static_cast < int32_t > ( sizeof ( interrupt_names ) / sizeof ( interrupt_names [ 0 ] ) );

const analysis::interrupt_service* analysis::interrupt_owner ( uint8_t vector ) {

	for ( int32_t i = 0; i < interrupt_service_count; i++ ) {

		if ( interrupt_services [ i ].vector == vector )
			return &interrupt_services [ i ];

	}

	return nullptr;

}

const wchar_t* analysis::interrupt_text ( uint8_t vector, int32_t function ) {

	const wchar_t* whole = nullptr;

	for ( int32_t i = 0; i < interrupt_name_count; i++ ) {

		const interrupt_name& item = interrupt_names [ i ];

		if ( item.vector != vector )
			continue;

		if ( item.function == interrupt_whole )
			whole = item.text;
		else if ( function >= 0 && item.function == function )
			return item.text;

	}

	return whole;

}

bool analysis::interrupt_vector ( const x86::instruction& ins, uint8_t& vector ) {

	if ( ins.name != x86::mnemonic::int_ || !ins.count || ins.operands [ 0 ].type != x86::kind::IMM )
		return false;

	vector = static_cast < uint8_t > ( ins.operands [ 0 ].value );

	return true;

}

int32_t analysis::interrupt_function ( const x86::instruction* items, int32_t count, uint8_t vector ) {

	const interrupt_service* owner = interrupt_owner ( vector );
	bool by_ax = owner && owner->by_ax;
	int32_t high = -1;
	int32_t low = by_ax ? -1 : -3;

	for ( int32_t i = count - 1; i >= 0 && ( high == -1 || low == -1 ); i-- ) {

		const x86::instruction& ins = items [ i ];

		if ( ins.control != x86::flow::NONE || ins.name == x86::mnemonic::int_ || ins.name == x86::mnemonic::int3 )
			break;

		bool writes_high = false;
		bool writes_low = false;
		bool constant = false;
		int64_t value = 0;

		if ( ins.count && ins.operands [ 0 ].type == x86::kind::REG && ( ins.operands [ 0 ].access & x86::WRITE ) ) {

			uint8_t reg = ins.operands [ 0 ].reg;

			writes_high = reg == x86::AH || reg == x86::AX || reg == x86::EAX || reg == x86::RAX;
			writes_low = reg == x86::AL || reg == x86::AX || reg == x86::EAX || reg == x86::RAX;

			if ( ( writes_high || writes_low ) && ins.count == 2 ) {

				const x86::operand& source = ins.operands [ 1 ];

				if ( ins.name == x86::mnemonic::mov && source.type == x86::kind::IMM ) {

					constant = true;
					value = source.value;

				} else if ( ( ins.name == x86::mnemonic::xor_ || ins.name == x86::mnemonic::sub ) && source.type == x86::kind::REG && source.reg == reg )
					constant = true;

			}

			if ( reg == x86::AH )
				value <<= 8;

		}

		if ( ins.name == x86::mnemonic::xchg ) {

			for ( int32_t k = 0; k < ins.count; k++ ) {

				if ( ins.operands [ k ].type == x86::kind::REG && x86::same_family ( ins.operands [ k ].reg, x86::AX ) ) {

					writes_high = true;
					writes_low = true;
					constant = false;

				}

			}

		}

		switch ( ins.name ) {

			case x86::mnemonic::lodsb:
			case x86::mnemonic::lodsw:
			case x86::mnemonic::lodsd:
			case x86::mnemonic::xlatb:
			case x86::mnemonic::salc:
			case x86::mnemonic::cbw:
			case x86::mnemonic::cwde:
			case x86::mnemonic::lahf:
			case x86::mnemonic::aam:
			case x86::mnemonic::aad:
			case x86::mnemonic::daa:
			case x86::mnemonic::das:
			case x86::mnemonic::aaa:
			case x86::mnemonic::aas:
			case x86::mnemonic::mul:
			case x86::mnemonic::div:
			case x86::mnemonic::idiv:
			case x86::mnemonic::popa:
			case x86::mnemonic::popad:
				writes_high = true;
				writes_low = true;
				constant = false;
				break;

			case x86::mnemonic::imul:

				if ( ins.count == 1 ) {

					writes_high = true;
					writes_low = true;
					constant = false;

				}

				break;

			default:
				break;

		}

		if ( writes_high && high == -1 )
			high = constant ? static_cast < int32_t > ( ( value >> 8 ) & 0xFF ) : -2;

		if ( writes_low && low == -1 )
			low = constant ? static_cast < int32_t > ( value & 0xFF ) : -2;

	}

	if ( high < 0 )
		return -1;

	if ( !by_ax )
		return high;

	if ( low < 0 )
		return -1;

	return ( high << 8 ) | low;

}

bool analysis::interrupt_returns ( uint8_t vector, int32_t function ) {

	switch ( vector ) {

		case 0x18:
		case 0x19:
		case 0x20:
		case 0x27:
			return false;

		case 0x21:
			return function != 0x00 && function != 0x31 && function != 0x4C;

		default:
			return true;

	}

}

bool analysis::interrupt_comment ( uint8_t vector, int32_t function, base::writer& out ) {

	const interrupt_service* owner = interrupt_owner ( vector );

	if ( !owner )
		return false;

	const wchar_t* text = interrupt_text ( vector, function );

	out.add ( owner->text ).add ( L": " );

	if ( text )
		out.add ( text );
	else if ( function >= 0 )
		out.add ( owner->by_ax ? L"AX=" : L"AH=" ).hex ( static_cast < uint64_t > ( function ), owner->by_ax ? 4 : 2 ).add ( L"h" );
	else
		out.add ( L"function not known" );

	return true;

}

int32_t analysis::interrupt_history ( const database& db, uint64_t address, x86::instruction* items, int32_t room ) {

	x86::instruction reversed [ 16 ];
	int32_t count = 0;
	uint64_t at = address;

	room = base::min ( room, 16 );

	while ( count < room && !db.is_label ( at ) ) {

		uint64_t before = db.instruction_at ( at - 1 );

		if ( before >= at || at - before > 15 || !db.is_start ( before ) )
			break;

		x86::instruction ins;

		if ( !db.decode ( before, ins ) || ins.next ( ) != at )
			break;

		reversed [ count++ ] = ins;
		at = before;

	}

	for ( int32_t i = 0; i < count; i++ )
		items [ i ] = reversed [ count - 1 - i ];

	return count;

}

const uint8_t analysis::interrupt_code [ ] = {
	0xB4, 0x09, 0xCD, 0x21,
	0xB8, 0x00, 0x4C, 0xCD, 0x21,
	0xB4, 0x4C, 0x90, 0xCD, 0x21,
	0xB4, 0x4C, 0x89, 0xC8, 0xCD, 0x21,
	0xB8, 0x00, 0x16, 0xCD, 0x2F,
	0xB4, 0x00, 0xCD, 0x16,
	0x32, 0xE4, 0xCD, 0x1A,
	0xCD, 0x20,
	0xB4, 0x02, 0xCD, 0x13,
	0xB4, 0x0E, 0xCD, 0x10,
	0xB4, 0x99, 0xCD, 0x21,
	0xCD, 0x19,
	0xB8, 0x03, 0x00, 0xCD, 0x33,
	0xB4, 0x4C, 0xAC, 0xCD, 0x21,
	0xB8, 0x01, 0x03, 0xB4, 0x02, 0xCD, 0x13,
};

const analysis::interrupt_case analysis::interrupt_cases [ ] = {
	{ interrupt_code + 0, 4, L"DOS: write string", true },
	{ interrupt_code + 4, 5, L"DOS: terminate with return code", false },
	{ interrupt_code + 9, 5, L"DOS: terminate with return code", false },
	{ interrupt_code + 14, 6, L"DOS: function not known", true },
	{ interrupt_code + 20, 5, L"Multiplex: Windows enhanced mode installation check", true },
	{ interrupt_code + 25, 4, L"Keyboard: read key", true },
	{ interrupt_code + 29, 4, L"Clock: get system time", true },
	{ interrupt_code + 33, 2, L"DOS: terminate program", false },
	{ interrupt_code + 35, 4, L"Disk: read sectors", true },
	{ interrupt_code + 39, 4, L"Video: teletype output", true },
	{ interrupt_code + 43, 4, L"DOS: AH=99h", true },
	{ interrupt_code + 47, 2, L"BIOS: bootstrap loader", false },
	{ interrupt_code + 49, 5, L"Mouse: get position and buttons", true },
	{ interrupt_code + 54, 5, L"DOS: function not known", true },
	{ interrupt_code + 59, 7, L"Disk: read sectors", true },
};

const int32_t analysis::interrupt_case_count = static_cast < int32_t > ( sizeof ( interrupt_cases ) / sizeof ( interrupt_cases [ 0 ] ) );

bool analysis::interrupt_check ( const interrupt_case& item ) {

	x86::instruction items [ 8 ];
	int32_t count = 0;
	int32_t at = 0;

	while ( at < item.count && count < 8 ) {

		if ( !x86::decode ( item.bytes + at, static_cast < size_t > ( item.count - at ), 0x100 + static_cast < uint64_t > ( at ), x86::mode::M16, items [ count ] ) )
			return false;

		at += items [ count ].length;
		count++;

	}

	uint8_t vector = 0;

	if ( !count || !interrupt_vector ( items [ count - 1 ], vector ) )
		return false;

	int32_t function = interrupt_function ( items, count - 1, vector );
	base::writer text;

	if ( !interrupt_comment ( vector, function, text ) || interrupt_returns ( vector, function ) != item.returns )
		return false;

	const wchar_t* got = text.text ( );
	int32_t i = 0;

	while ( got [ i ] && got [ i ] == item.text [ i ] )
		i++;

	return got [ i ] == item.text [ i ];

}

int32_t analysis::interrupt_self_test ( wchar_t* report, int32_t room ) {

	int32_t failures = 0;
	int32_t used = 0;
	base::writer line;

	x86::prepare ( );

	for ( int32_t i = 0; i < interrupt_case_count; i++ ) {

		if ( interrupt_check ( interrupt_cases [ i ] ) )
			continue;

		failures++;
		line.add ( L"FAIL interrupt case " ).number ( i ).add ( L" want " ).add ( interrupt_cases [ i ].text ).add ( L"\n" );

	}

	line.add ( L"interrupts: " ).number ( interrupt_case_count - failures ).add ( L" passed, " ).number ( failures ).add ( L" failed" );

	for ( const wchar_t* at = line.text ( ); *at && used < room - 1; at++ )
		report [ used++ ] = *at;

	if ( room > 0 )
		report [ used ] = 0;

	return failures;

}

bool analysis::interrupt_note ( const database& db, const x86::instruction& ins, base::writer& out ) {

	uint8_t vector = 0;

	if ( !db.sixteen || !interrupt_vector ( ins, vector ) || !interrupt_owner ( vector ) )
		return false;

	x86::instruction items [ 8 ];
	int32_t count = interrupt_history ( db, ins.address, items, 8 );

	return interrupt_comment ( vector, interrupt_function ( items, count, vector ), out );

}
