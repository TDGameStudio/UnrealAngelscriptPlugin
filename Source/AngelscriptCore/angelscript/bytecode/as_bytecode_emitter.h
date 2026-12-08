/* Maintained Unreal AngelScript fork — bounded canonical AST to symbolic bytecode. */
#pragma once

#include "as_builder.h"
#include "as_bytecode_emission.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_stable_key.h"

BEGIN_AS_NAMESPACE

class asCByteCodeImage;
class asCCompilationSession;
class asCDefinitions;

struct asSByteCodeEmissionOptions
{
	asUINT PointerByteSize = sizeof(void*);
	// Local operands are signed 16-bit offsets; allocate only the measured frame.
	// Callers can still impose a smaller frame budget for bounded compilation.
	asUINT MaxFrameDWords = MAX_int16;
	asUINT MaxInstructions = 65535;
	asUINT MaxStrings = 4096;
	asUINT MaxFunctions = 4096;
	bool bFloatIsFloat64 = true;
	bool bIncludeJITInstructions = false;
};

class ANGELSCRIPTCORE_API asCByteCodeEmitter
{
public:
	static asSByteCodeEmissionResult Emit(
		const asCCompilationSession* Session,
		const asCDefinitions* FrozenDefinitions,
		const asSByteCodeEmissionOptions& Options);
	static asSByteCodeEmissionResult Emit(asCBuilder& Builder);
	static asSByteCodeEmissionResult Emit(asCBuilder& Builder, asCScriptFunction& Function);
};

ANGELSCRIPTCORE_API asSByteCodeEmissionResult asEmitByteCodeImage(
	const asCCompilationSession* Session,
	const asCDefinitions* FrozenDefinitions,
	const asSByteCodeEmissionOptions& Options,
	TUniquePtr<asCByteCodeImage>& OutImage);

END_AS_NAMESPACE
