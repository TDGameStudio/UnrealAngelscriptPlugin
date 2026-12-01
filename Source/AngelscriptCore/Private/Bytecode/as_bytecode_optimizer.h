/*
   Maintained Unreal AngelScript fork — verifier-gated symbolic bytecode image optimizer (L1/L2).
*/
#pragma once

#include "as_bytecode_image.h"
#include "as_bytecode_verifier.h"

BEGIN_AS_NAMESPACE

struct ANGELSCRIPTCORE_API asSByteCodeOptimizeOptions
{
	bool bEnableControlFlow = true;
	bool bEnablePeephole = true;
	bool bVerifyAfterOptimize = true;
	int32 MaxPasses = 4;
};

struct ANGELSCRIPTCORE_API asSByteCodeOptimizeStats
{
	int32 FunctionsProcessed = 0;
	int32 InstructionsBefore = 0;
	int32 InstructionsAfter = 0;
	int32 JumpChainsFolded = 0;
	int32 FallthroughJumpsRemoved = 0;
	int32 UnreachableInstructionsRemoved = 0;
	int32 PeepholeInstructionsRemoved = 0;
	int32 ConstantBranchesFolded = 0;
};

class asCDefinitions;

class ANGELSCRIPTCORE_API asCByteCodeOptimizer
{
public:
	static asEByteCodeVerifyStatus Optimize(
		asCByteCodeImage& Image,
		const asSByteCodeOptimizeOptions& Options = asSByteCodeOptimizeOptions(),
		asSByteCodeOptimizeStats* OutStats = nullptr,
		asCDefinitions* Definitions = nullptr);
};

END_AS_NAMESPACE
