#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_bytecode_optimizer.h"
#include "as_bytecode_verifier.h"

namespace VMByteCodeOptimizerEdgeCasesTests_Private
{
	static asSByteCodeInstruction MakeInstr(asEBCInstr Op)
	{
		asSByteCodeInstruction Instr;
		Instr.Opcode = Op;
		return Instr;
	}

	static asSByteCodeInstruction MakeInstr1(asEBCInstr Op, asSByteCodeOperand A)
	{
		asSByteCodeInstruction Instr;
		Instr.Opcode = Op;
		Instr.Operands.Add(A);
		return Instr;
	}

	static asSByteCodeInstruction MakeInstr2(asEBCInstr Op, asSByteCodeOperand A, asSByteCodeOperand B)
	{
		asSByteCodeInstruction Instr;
		Instr.Opcode = Op;
		Instr.Operands.Add(A);
		Instr.Operands.Add(B);
		return Instr;
	}

	static asSStableKey MakeTestKey(uint8 Seed)
	{
		uint8 Bytes[asSStableKey::ByteCount];
		FMemory::Memset(Bytes, Seed, sizeof(Bytes));
		asSStableKey Key;
		asSStableKey::TryCreate(MakeArrayView(Bytes, sizeof(Bytes)), Key);
		return Key;
	}

	static TUniquePtr<asCByteCodeImage> MakeSingleFunctionImage(
		uint8 KeySeed,
		int32 StackFrameDwords,
		TArray<asSByteCodeInstruction> Instructions,
		TArray<asSByteCodeCleanupAction> Cleanups = {})
	{
		TUniquePtr<asCByteCodeImage> Image = MakeUnique<asCByteCodeImage>();
		asSByteCodeFunctionBody Body;
		const asSStableKey Key = MakeTestKey(KeySeed);
		Body.FunctionKey = Key;
		Body.SignatureKey = Key;
		Body.FrameSize = static_cast<asUINT>(StackFrameDwords);
		Body.ParameterSize = 0;
		Body.Frame.LocalDwords = static_cast<asUINT>(StackFrameDwords);
		Body.Frame.ParameterDwords = 0;
		Body.Instructions = MoveTemp(Instructions);
		Body.Cleanup = MoveTemp(Cleanups);
		Image->Functions.Add(MoveTemp(Body));
		return Image;
	}
}

namespace AngelscriptCoreTests_VM_VMByteCodeOptimizerEdgeCasesTests
{
	using namespace VMByteCodeOptimizerEdgeCasesTests_Private;

	TEST_CASE("AngelscriptCore.VM.ByteCodeOptimizer.SetV1JLowZAndJLowNZLowByteMasking", "[VM][ByteCodeOptimizer]")
	{
		// 0x100 has low byte == 0 -> JLowZ must fold to taken JMP (skipping dead branch)
		{
			TArray<asSByteCodeInstruction> Instrs;
			Instrs.Add(MakeInstr2(asBC_SetV1, ByteLocal(1), ByteImm32(0x100)));
			Instrs.Add(MakeInstr1(asBC_CpyVtoR4, ByteLocal(1)));
			Instrs.Add(MakeInstr1(asBC_JLowZ, ByteImm32(5)));
			Instrs.Add(MakeInstr1(asBC_PshC4, ByteImm32(999)));
			Instrs.Add(MakeInstr1(asBC_RET, ByteImm16(0)));
			Instrs.Add(MakeInstr1(asBC_PshC4, ByteImm32(42)));
			Instrs.Add(MakeInstr1(asBC_RET, ByteImm16(0)));

			TUniquePtr<asCByteCodeImage> Image = MakeSingleFunctionImage(1, 4, MoveTemp(Instrs));
			asSByteCodeOptimizeOptions Opts;
			Opts.bVerifyAfterOptimize = false;
			asSByteCodeOptimizeStats Stats;
			CHECK(asCByteCodeOptimizer::Optimize(*Image, Opts, &Stats) == asEByteCodeVerifyStatus::Succeeded);
			CHECK(Stats.ConstantBranchesFolded == 1);
			CHECK(Stats.UnreachableInstructionsRemoved >= 2);

			// Verify 999 was pruned and 42 survived
			bool bFound42 = false;
			bool bFound999 = false;
			for (const asSByteCodeInstruction& I : Image->Functions[0].Instructions)
			{
				if (I.Opcode == asBC_PshC4 && I.Operands.Num() == 1)
				{
					if (I.Operands[0].Immediate == 42)
					{
						bFound42 = true;
					}
					if (I.Operands[0].Immediate == 999)
					{
						bFound999 = true;
					}
				}
			}
			CHECK(bFound42);
			CHECK(!bFound999);
		}

		// 0x100 with JLowNZ -> low byte == 0, so JLowNZ is NOT taken and must be deleted
		{
			TArray<asSByteCodeInstruction> Instrs;
			Instrs.Add(MakeInstr2(asBC_SetV1, ByteLocal(1), ByteImm32(0x100)));
			Instrs.Add(MakeInstr1(asBC_CpyVtoR4, ByteLocal(1)));
			Instrs.Add(MakeInstr1(asBC_JLowNZ, ByteImm32(5)));
			Instrs.Add(MakeInstr1(asBC_PshC4, ByteImm32(77)));
			Instrs.Add(MakeInstr1(asBC_RET, ByteImm16(0)));
			Instrs.Add(MakeInstr1(asBC_PshC4, ByteImm32(888)));
			Instrs.Add(MakeInstr1(asBC_RET, ByteImm16(0)));

			TUniquePtr<asCByteCodeImage> Image = MakeSingleFunctionImage(2, 4, MoveTemp(Instrs));
			asSByteCodeOptimizeOptions Opts;
			Opts.bVerifyAfterOptimize = false;
			asSByteCodeOptimizeStats Stats;
			CHECK(asCByteCodeOptimizer::Optimize(*Image, Opts, &Stats) == asEByteCodeVerifyStatus::Succeeded);
			CHECK(Stats.ConstantBranchesFolded == 1);
			CHECK(Stats.UnreachableInstructionsRemoved >= 2);

			bool bFound77 = false;
			bool bFound888 = false;
			for (const asSByteCodeInstruction& I : Image->Functions[0].Instructions)
			{
				if (I.Opcode == asBC_PshC4 && I.Operands.Num() == 1)
				{
					if (I.Operands[0].Immediate == 77)
					{
						bFound77 = true;
					}
					if (I.Operands[0].Immediate == 888)
					{
						bFound888 = true;
					}
				}
			}
			CHECK(bFound77);
			CHECK(!bFound888);
		}
	}

	TEST_CASE("AngelscriptCore.VM.ByteCodeOptimizer.CleanupBarrierBlocksJumpFolding", "[VM][ByteCodeOptimizer]")
	{
		// Instruction 1 is a JMP with an attached cleanup action; optimizer must NOT fold through or delete it
		TArray<asSByteCodeInstruction> Instrs;
		Instrs.Add(MakeInstr1(asBC_JMP, ByteImm32(1)));
		Instrs.Add(MakeInstr1(asBC_JMP, ByteImm32(2)));
		Instrs.Add(MakeInstr1(asBC_RET, ByteImm16(0)));

		TArray<asSByteCodeCleanupAction> Cleanups;
		asSByteCodeCleanupAction Cleanup;
		Cleanup.InstructionIndex = 1;
		Cleanup.FrameOffset = 1;
		Cleanups.Add(Cleanup);

		TUniquePtr<asCByteCodeImage> Image = MakeSingleFunctionImage(3, 4, MoveTemp(Instrs), MoveTemp(Cleanups));
		asSByteCodeOptimizeOptions Opts;
		Opts.bVerifyAfterOptimize = false;
		asSByteCodeOptimizeStats Stats;
		CHECK(asCByteCodeOptimizer::Optimize(*Image, Opts, &Stats) == asEByteCodeVerifyStatus::Succeeded);

		// Instruction 0 is a fallthrough JMP to 1 without cleanup, so it may be removed,
		// but the cleanup-bearing JMP must remain and keep its cleanup action mapped cleanly.
		CHECK(Stats.JumpChainsFolded == 0);
		REQUIRE(Image->Functions[0].Cleanup.Num() == 1);
		const int32 CleanupIdx = static_cast<int32>(Image->Functions[0].Cleanup[0].InstructionIndex);
		REQUIRE(CleanupIdx >= 0);
		REQUIRE(CleanupIdx < Image->Functions[0].Instructions.Num());
		CHECK(Image->Functions[0].Instructions[CleanupIdx].Opcode == asBC_JMP);
	}

	TEST_CASE("AngelscriptCore.VM.ByteCodeOptimizer.InfiniteJumpCycleTerminatesCleanly", "[VM][ByteCodeOptimizer]")
	{
		// L0: JMP 1; L1: JMP 0 -> must terminate within Hops < N without hanging
		TArray<asSByteCodeInstruction> Instrs;
		Instrs.Add(MakeInstr1(asBC_JMP, ByteImm32(1)));
		Instrs.Add(MakeInstr1(asBC_JMP, ByteImm32(0)));

		TUniquePtr<asCByteCodeImage> Image = MakeSingleFunctionImage(4, 4, MoveTemp(Instrs));
		asSByteCodeOptimizeOptions Opts;
		Opts.bVerifyAfterOptimize = false;
		asSByteCodeOptimizeStats Stats;
		CHECK(asCByteCodeOptimizer::Optimize(*Image, Opts, &Stats) == asEByteCodeVerifyStatus::Succeeded);
		// L0 (JMP 1) is a fallthrough jump so L1.2 removes it and remaps L1 to a 1-instruction self-loop (JMP 0)
		CHECK(Image->Functions[0].Instructions.Num() == 1);
		CHECK(Image->Functions[0].Instructions[0].Opcode == asBC_JMP);
		CHECK(Image->Functions[0].Instructions[0].Operands[0].Immediate == 0);
	}

	TEST_CASE("AngelscriptCore.VM.ByteCodeOptimizer.SourceLocalVariableDebugRangesStayValid", "[VM][ByteCodeOptimizer]")
	{
		const FString Source = TEXT(
			"int ComputeWithScopes(int n) {\n"
			"    int acc = 0;\n"
			"    if (true) {\n"
			"        int tempA = n + 10;\n"
			"        acc += tempA;\n"
			"    } else {\n"
			"        int deadVar = n * 999;\n"
			"        acc += deadVar;\n"
			"    }\n"
			"    for (int i = 0; i < n; ++i) {\n"
			"        int step = i * 2;\n"
			"        acc += step;\n"
			"    }\n"
			"    return acc;\n"
			"}\n");

		FSourceExecutionInput Input(Source);
		Input.Options.bOptimizeByteCode = true;
		asCBuilder Builder(Input.Sources, Input.Options);
		REQUIRE(Builder.RunThrough());

		asCScriptFunction* Fn = FindSourceFunction(Builder, "ComputeWithScopes");
		REQUIRE(Fn != nullptr);
		const asCDefinitions* Defs = Builder.GetDefinitions();
		REQUIRE(Defs != nullptr);
		REQUIRE(Defs->PeekEmittedByteCode() != nullptr);
		CHECK(asCByteCodeVerifier::Verify(*Defs->PeekEmittedByteCode()) == asEByteCodeVerifyStatus::Succeeded);

		// Execute and verify exact result: n=5 -> tempA=15 + (0+2+4+6+8=20) = 35
		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, Builder, true) == asERegistrationResult::Succeeded);
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE(Context != nullptr);
		REQUIRE(Context->Prepare(Fn) == asSUCCESS);
		Context->SetArgDWord(0, 5);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(Context->GetReturnDWord()) == 35);
		Context->Release();
	}
}
