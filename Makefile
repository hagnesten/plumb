CXX ?= clang++
LD ?= ld.lld
ARCH ?= x86_64
TARGET ?= $(ARCH)-linux-gnu
OUT ?= build/linux
FLAGS = --target=$(TARGET) -std=c++20 -O2 -ffreestanding -fno-exceptions -fno-rtti -fshort-wchar -fno-stack-protector -fno-threadsafe-statics -fno-math-errno -ffast-math -fno-pic -mno-red-zone -Wno-unused-parameter -Wno-missing-braces -Isrc

SOURCES = \
	src/analysis/arm64/arm64.cpp \
	src/analysis/database/database.cpp \
	src/analysis/discovery/discovery.cpp \
	src/analysis/emulation/emulation.cpp \
	src/analysis/graph/graph.cpp \
	src/analysis/rtti/rtti.cpp \
	src/analysis/runtime_names/runtime_names.cpp \
	src/analysis/signatures/signatures.cpp \
	src/arm64/decoder/decoder.cpp \
	src/arm64/instruction/instruction.cpp \
	src/arm64/printer/printer.cpp \
	src/arm64/tests/tests.cpp \
	src/base/clock/clock.cpp \
	src/base/files/files.cpp \
	src/base/json/json.cpp \
	src/base/math/math.cpp \
	src/base/random/random.cpp \
	src/base/utf8/utf8.cpp \
	src/base/writer/writer.cpp \
	src/debugger/ptrace/calls/calls.cpp \
	src/debugger/ptrace/events/events.cpp \
	src/debugger/ptrace/session/session.cpp \
	src/debugger/ptrace/state/state.cpp \
	src/debugger/ptrace/traps/traps.cpp \
	src/debugger/traps/conditions/conditions.cpp \
	src/decompiler/abi/abi.cpp \
	src/decompiler/apis/apis.cpp \
	src/decompiler/builder/builder.cpp \
	src/decompiler/cache/cache.cpp \
	src/decompiler/decompile/decompile.cpp \
	src/decompiler/emit/access/access.cpp \
	src/decompiler/emit/arrays/arrays.cpp \
	src/decompiler/emit/booleans/booleans.cpp \
	src/decompiler/emit/braces/braces.cpp \
	src/decompiler/emit/branches/branches.cpp \
	src/decompiler/emit/callnames/callnames.cpp \
	src/decompiler/emit/calltypes/calltypes.cpp \
	src/decompiler/emit/emitter/emitter.cpp \
	src/decompiler/emit/expressions/expressions.cpp \
	src/decompiler/emit/flags/flags.cpp \
	src/decompiler/emit/flow/flow.cpp \
	src/decompiler/emit/increments/increments.cpp \
	src/decompiler/emit/layout/layout.cpp \
	src/decompiler/emit/loops/loops.cpp \
	src/decompiler/emit/naming/naming.cpp \
	src/decompiler/emit/narrowing/narrowing.cpp \
	src/decompiler/emit/numbers/numbers.cpp \
	src/decompiler/emit/pointers/pointers.cpp \
	src/decompiler/emit/program/program.cpp \
	src/decompiler/emit/regions/regions.cpp \
	src/decompiler/emit/sink/sink.cpp \
	src/decompiler/emit/statements/statements.cpp \
	src/decompiler/emit/vartypes/vartypes.cpp \
	src/decompiler/emit/vectors/vectors.cpp \
	src/decompiler/lift/api_types/api_types.cpp \
	src/decompiler/lift/availability/availability.cpp \
	src/decompiler/lift/compares/compares.cpp \
	src/decompiler/lift/constants/constants.cpp \
	src/decompiler/lift/counters/counters.cpp \
	src/decompiler/lift/divisions/divisions.cpp \
	src/decompiler/lift/effects/effects.cpp \
	src/decompiler/lift/expressions/expressions.cpp \
	src/decompiler/lift/facts/facts.cpp \
	src/decompiler/lift/flags/flags.cpp \
	src/decompiler/lift/fold_constants/fold_constants.cpp \
	src/decompiler/lift/global_reloads/global_reloads.cpp \
	src/decompiler/lift/guards/guards.cpp \
	src/decompiler/lift/inline_temps/inline_temps.cpp \
	src/decompiler/lift/intrinsics/intrinsics.cpp \
	src/decompiler/lift/lifter/lifter.cpp \
	src/decompiler/lift/machine/machine.cpp \
	src/decompiler/lift/merge_conditions/merge_conditions.cpp \
	src/decompiler/lift/propagate/propagate.cpp \
	src/decompiler/lift/prune/prune.cpp \
	src/decompiler/lift/pure_reloads/pure_reloads.cpp \
	src/decompiler/lift/register_constants/register_constants.cpp \
	src/decompiler/lift/returns/returns.cpp \
	src/decompiler/lift/signs/signs.cpp \
	src/decompiler/lift/sink_tests/sink_tests.cpp \
	src/decompiler/lift/stack/stack.cpp \
	src/decompiler/lift/switches/switches.cpp \
	src/decompiler/lift/syscalls/syscalls.cpp \
	src/decompiler/lift/variadic/variadic.cpp \
	src/decompiler/lift/webs/webs.cpp \
	src/decompiler/lift/yields/yields.cpp \
	src/decompiler/lift/zero_edges/zero_edges.cpp \
	src/decompiler/literals/literals.cpp \
	src/decompiler/prototypes/prototypes.cpp \
	src/decompiler/winstructs/winstructs.cpp \
	src/host/headless/capture.cpp \
	src/host/self_test/self_test.cpp \
	src/host/screenshots/screenshots.cpp \
	src/host/x11/display/display.cpp \
	src/host/x11/launch/launch.cpp \
	src/loader/binary/binary.cpp \
	src/loader/elf/elf.cpp \
	src/loader/macho/macho.cpp \
	src/loader/symbols/symbols.cpp \
	src/main.cpp \
	src/platform/clock/clock.cpp \
	src/platform/desktop/desktop.cpp \
	src/platform/files/files.cpp \
	src/platform/memory/memory.cpp \
	src/platform/process/process.cpp \
	src/platform/syscalls/syscalls.cpp \
	src/platform/threads/threads.cpp \
	src/render/canvas/canvas.cpp \
	src/render/png/png.cpp \
	src/python/big/big.cpp \
	src/python/builtins/builtins.cpp \
	src/python/calls/calls.cpp \
	src/python/dict/dict.cpp \
	src/python/evaluate/evaluate.cpp \
	src/python/execute/execute.cpp \
	src/python/floats/floats.cpp \
	src/python/format/format.cpp \
	src/python/interpreter/interpreter.cpp \
	src/python/jit/arena/arena.cpp \
	src/python/jit/compiler/compiler.cpp \
	src/python/jit/encoder/encoder.cpp \
	src/python/jit/helpers/helpers.cpp \
	src/python/lexer/lexer.cpp \
	src/python/methods/methods.cpp \
	src/python/modules/modules.cpp \
	src/python/operators/operators.cpp \
	src/python/parser/parser.cpp \
	src/python/resolver/resolver.cpp \
	src/python/tests/tests.cpp \
	src/python/tree/tree.cpp \
	src/python/values/values.cpp \
	src/python/words/words.cpp \
	src/render/raster/raster.cpp \
	src/render/software/software.cpp \
	src/render/symbols/symbols.cpp \
	src/render/typeface/typeface.cpp \
	src/runtime/memory/memory.cpp \
	src/runtime/rounding/rounding.cpp \
	src/runtime/startup/startup.cpp \
	src/script/builtins/builtins.cpp \
	src/script/engine/engine.cpp \
	src/script/jit/jit.cpp \
	src/script/lexer/lexer.cpp \
	src/script/parser/parser.cpp \
	src/script/resolver/resolver.cpp \
	src/ui/core/app/app.cpp \
	src/ui/core/commands/commands.cpp \
	src/ui/core/input/input.cpp \
	src/ui/core/session/session.cpp \
	src/ui/core/settings/settings.cpp \
	src/ui/listing/arm64/arm64.cpp \
	src/ui/listing/listing/listing.cpp \
	src/ui/listing/rows/rows.cpp \
	src/ui/listing/widgets/widgets.cpp \
	src/ui/panels/browser/browser.cpp \
	src/ui/panels/inspector/inspector.cpp \
	src/ui/panels/output/output.cpp \
	src/ui/scripting/code/code.cpp \
	src/ui/scripting/control/control.cpp \
	src/ui/scripting/core/core.cpp \
	src/ui/scripting/data/data.cpp \
	src/ui/scripting/python/python.cpp \
	src/ui/scripting/run/run.cpp \
	src/ui/scripting/structs/structs.cpp \
	src/ui/scripting/tools/tools.cpp \
	src/ui/shell/dialogs/colors/colors.cpp \
	src/ui/shell/dialogs/dialogs/dialogs.cpp \
	src/ui/shell/dialogs/history/history.cpp \
	src/ui/shell/dialogs/palette/palette.cpp \
	src/ui/shell/dialogs/preferences/preferences.cpp \
	src/ui/shell/frame/docking/docking.cpp \
	src/ui/shell/frame/start/start.cpp \
	src/ui/shell/frame/status/status.cpp \
	src/ui/shell/frame/title/title.cpp \
	src/ui/shell/overlays/peek/peek.cpp \
	src/ui/tools/analysis/classes/classes.cpp \
	src/ui/tools/analysis/coverage/coverage.cpp \
	src/ui/tools/analysis/interop/interop.cpp \
	src/ui/tools/analysis/report/report.cpp \
	src/ui/tools/analysis/structs/structs.cpp \
	src/ui/tools/editing/emulator/emulator.cpp \
	src/ui/tools/editing/patching/patching.cpp \
	src/ui/tools/mcp/mcp.cpp \
	src/ui/tools/prompts/prompts.cpp \
	src/ui/tools/search/compare/compare.cpp \
	src/ui/tools/search/library/library.cpp \
	src/ui/tools/search/query/query.cpp \
	src/ui/tools/search/scanner/scanner.cpp \
	src/ui/views/calls/calls.cpp \
	src/ui/views/disassembly/disassembly.cpp \
	src/ui/views/graph/graph.cpp \
	src/ui/views/headers/headers.cpp \
	src/ui/views/hex/hex.cpp \
	src/ui/views/memory/memory.cpp \
	src/ui/views/pseudocode/pseudocode.cpp \
	src/ui/views/tabs/tabs.cpp \
	src/x86/assembler/assembler.cpp \
	src/x86/decoder/decoder.cpp \
	src/x86/forms/forms.cpp \
	src/x86/instruction/instruction.cpp \
	src/x86/mnemonics/mnemonics.cpp \
	src/x86/opcodes/opcodes.cpp \
	src/x86/printer/printer.cpp \
	src/x86/registers/registers.cpp

OBJECTS = $(SOURCES:%.cpp=$(OUT)/%.o)

$(OUT)/plumb: $(OBJECTS)
	$(LD) -static -nostdlib -e _start --gc-sections -z noexecstack -o $@ $(OBJECTS)

$(OUT)/src/python/%.o: FLAGS += -fno-finite-math-only

$(OUT)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(FLAGS) -c $< -o $@

clean:
	rm -rf $(OUT)

.PHONY: clean
