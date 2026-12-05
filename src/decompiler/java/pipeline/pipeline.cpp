#include "decompiler/java/pipeline/pipeline.h"
#include "decompiler/java/flow/flow.h"
#include "decompiler/java/webs/webs.h"
#include "decompiler/java/simplify/simplify.h"
#include "decompiler/java/regions/regions.h"
#include "decompiler/java/typing/typing.h"
#include "decompiler/java/structure/structure.h"
#include "decompiler/java/refine/refine.h"
#include "decompiler/java/statements/statements.h"

bool decompiler::java::run_method ( method_state& state ) {

	if ( state.failed || state.blocks.empty ( ) )
		return false;

	group_regions ( state );
	build_variables ( state );
	simplify_flow ( state );
	process_finally ( state );
	count_variables ( state );
	simplify_flow ( state );
	build_edges ( state );
	compute_dominators ( state );
	build_scopes ( state );
	compute_post_dominators ( state );
	find_loops ( state );
	retype ( state );
	name_variables ( state );

	if ( !build_structure ( state ) )
		return false;

	refine ( state );

	if ( !state.nesting )
		separate_lambda_names ( state );

	return !state.failed;

}

void decompiler::java::print_method_body ( const method_state& state, text_sink& sink ) {

	print_list ( state, sink, state.body );

}

void decompiler::java::method_counts ( const method_state& state, result& out ) {

	out.instructions += state.instruction_count;
	out.blocks += live_blocks ( state );
	out.gotos += state.gotos;

	for ( const variable_info& item : state.variables )
		out.locals += !item.parameter && !item.self && !item.temporary ? 1 : 0;

}