#include "ui/listing/real/real.h"
#include "analysis/real/lookup/lookup.h"
#include "loader/dos/segments/segments.h"
#include "base/strings/strings.h"

bool ui::real_listing ( const app& owner ) {

	return owner.db && owner.analysis_applied && owner.db->sixteen && !owner.db->maps.empty ( );

}

bool ui::real_linear ( const app& owner, const x86::instruction& ins, const x86::operand& item, uint64_t& out ) {

	if ( !real_listing ( owner ) || item.type != x86::kind::MEM || item.base != x86::NONE || item.index != x86::NONE )
		return false;

	return analysis::real_operand ( *owner.db, ins, item, false, out );

}

bool ui::real_offset_name ( const app& owner, uint64_t at, uint64_t raw, uint8_t size, wchar_t* out, int32_t room ) {

	if ( !real_listing ( owner ) || size != 2 || raw > 0xFFFF )
		return false;

	x86::instruction ins;

	if ( !owner.db->decode ( at, ins ) || ins.count < 1 )
		return false;

	bool loads = ins.name == x86::mnemonic::mov && ins.count == 2 && ins.operands [ 0 ].type == x86::kind::REG && ins.operands [ 1 ].type == x86::kind::IMM;
	bool pushes = ins.name == x86::mnemonic::push && ins.count == 1 && ins.operands [ 0 ].type == x86::kind::IMM;

	if ( !loads && !pushes )
		return false;

	if ( loads && ( ins.operands [ 0 ].reg < x86::AX || ins.operands [ 0 ].reg > x86::DI || ins.operands [ 0 ].reg == x86::SP || ins.operands [ 0 ].reg == x86::AX || ins.operands [ 0 ].reg == x86::CX ) )
		return false;

	const analysis::real_regs* regs = analysis::real_regs_at ( *owner.db, at );
	uint16_t segment = 0;

	if ( !regs || !analysis::real_segment_value ( *regs, x86::DS, segment ) )
		return false;

	uint64_t linear = static_cast < uint64_t > ( segment ) * 16 + raw;
	int32_t first = 0;
	int32_t count = 0;

	if ( owner.file.section_at ( linear ) <= 0 )
		return false;

	owner.db->refs_to ( linear, first, count );

	if ( !count && owner.string_at ( linear ) < 0 )
		return false;

	wchar_t name [ 160 ];

	if ( !owner.symbol_name ( linear, false, name, 160 ) )
		return false;

	base::writer text;

	text.add ( L"offset " ).add ( name );
	base::copy_text ( text.text ( ), out, room );

	return true;

}

bool ui::real_resolved_note ( const app& owner, const x86::instruction& ins, base::writer& note, uint64_t& target ) {

	if ( !real_listing ( owner ) )
		return false;

	uint64_t linear = 0;
	bool found = false;

	for ( int32_t i = 0; i < ins.count && !found; i++ ) {

		const x86::operand& item = ins.operands [ i ];

		if ( item.type != x86::kind::MEM || ( item.base == x86::NONE && item.index == x86::NONE ) )
			continue;

		found = analysis::real_operand ( *owner.db, ins, item, true, linear );

	}

	if ( !found && !ins.count ) {

		bool source = false;
		bool destination = false;
		const analysis::real_regs* regs = analysis::real_regs_at ( *owner.db, ins.address );

		if ( regs && analysis::real_string_ops ( ins, source, destination ) )
			found = analysis::real_string_address ( *regs, ins, !source, linear );

	}

	if ( !found || owner.file.section_at ( linear ) <= 0 )
		return false;

	wchar_t name [ 160 ];
	wchar_t split [ 16 ];

	note.add ( L"; " );

	if ( owner.symbol_name ( linear, false, name, 160 ) )
		note.add ( name );
	else if ( loader::real_text ( owner.file, linear, split, 16 ) > 0 )
		note.add ( split );
	else
		note.hex ( linear );

	target = linear;

	return true;

}

void ui::real_banner_range ( const loader::binary& file, uint64_t start, uint64_t span, base::writer& out ) {

	uint32_t segment = 0;
	uint32_t offset = 0;

	if ( !loader::real_split ( file, start, segment, offset ) ) {

		out.hex ( start, 5 ).add ( L" - " ).hex ( start + span, 5 );

		return;

	}

	out.hex ( segment, 4 ).add ( L":" ).hex ( offset, 4 ).add ( L" - " ).hex ( segment, 4 ).add ( L":" ).hex ( offset + span, 4 );

}
