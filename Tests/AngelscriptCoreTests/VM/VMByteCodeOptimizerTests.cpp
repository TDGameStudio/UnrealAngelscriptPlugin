/*
   Unit, differential execution, verifier-invariant, and performance tests
   for asCByteCodeOptimizer (L1 control-flow + L2 peephole passes).
*/

#include "TestHarness.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_bytecode_optimizer.h"
#include "as_bytecode_verifier.h"
#include "HAL/PlatformTime.h"

namespace VMByteCodeOptimizerTestsPrivate
{
	struct FDifferentialResult
	{
		int32 UnoptimizedReturn = 0;
		int32 OptimizedReturn = 0;
		int32 UnoptimizedInstructions = 0;
		int32 OptimizedInstructions = 0;
		bool bUnoptimizedSucceeded = false;
		bool bOptimizedSucceeded = false;
	};

	static int32 CountImageInstructions(const asCBuilder& Builder)
	{
		const asCDefinitions* Defs = Builder.GetDefinitions();
		if (Defs == nullptr || Defs->PeekEmittedByteCode() == nullptr)
		{
			return 0;
		}
		int32 Total = 0;
		for (const asSByteCodeFunctionBody& Body : Defs->PeekEmittedByteCode()->GetFunctions())
		{
			Total += Body.Instructions.Num();
		}
		return Total;
	}

	static bool CompileAndRunInt(
		const FString& Source,
		const char* FuncName,
		bool bOptimize,
		int32 ArgCount,
		int32 Arg0,
		int32& OutReturn,
		int32& OutInstructionCount)
	{
		FSourceExecutionInput Input(Source);
		Input.Options.bOptimizeByteCode = bOptimize;

		asCBuilder Builder(Input.Sources, Input.Options);
		if (!Builder.RunThrough())
		{
			const auto* Stg = Builder.GetStageResult(asEBuilderStage::ByteCodeEmitted);
			WARN("RunThrough failed (bOptimize=" << bOptimize << "): " << (Stg ? TCHAR_TO_UTF8(*Stg->Error) : "unknown"));
			return false;
		}
		OutInstructionCount = CountImageInstructions(Builder);

		asCScriptFunction* Function = FindSourceFunction(Builder, FuncName);
		if (Function == nullptr)
		{
			WARN("FindSourceFunction failed: " << FuncName);
			return false;
		}

		FNativeEngineOwner Engine;
		struct FMsgCapture
		{
			FString Text;
			static void OnMsg(const asSMessageInfo* Msg, void* Param)
			{
				if (Msg && Param)
				{
					static_cast<FMsgCapture*>(Param)->Text += UTF8_TO_TCHAR(Msg->message);
					static_cast<FMsgCapture*>(Param)->Text += TEXT("\n");
				}
			}
		} Capture;
		Engine.Ptr->SetMessageCallback(asFUNCTION(FMsgCapture::OnMsg), &Capture, asCALL_CDECL);
		const asERegistrationResult Reg = RegisterCompiledDefinitions(*Engine.Ptr, Builder, true);
		if (Reg != asERegistrationResult::Succeeded)
		{
			WARN("RegisterCompiledDefinitions failed (bOptimize=" << bOptimize << "): " << static_cast<int32>(Reg) << "\n" << TCHAR_TO_UTF8(*Capture.Text));
			return false;
		}

		asIScriptContext* Context = Engine.Ptr->CreateContext();
		if (Context == nullptr)
		{
			return false;
		}
		const int Prep = Context->Prepare(Function);
		const bool bPrepared = (Prep == 0);
		if (bPrepared && ArgCount >= 1)
		{
			Context->SetArgDWord(0, static_cast<asDWORD>(Arg0));
		}
		const int Exec = bPrepared ? Context->Execute() : -1;
		const bool bExecuted = bPrepared && (Exec == asEXECUTION_FINISHED);
		if (!bExecuted)
		{
			WARN("Execute failed (bOptimize=" << bOptimize << "): Prep=" << Prep << " Exec=" << Exec);
		}
		if (bExecuted)
		{
			OutReturn = static_cast<int32>(Context->GetReturnDWord());
		}
		Context->Release();
		return bExecuted;
	}

	static FDifferentialResult RunDifferentialInt(
		const FString& Source,
		const char* FuncName,
		int32 ArgCount = 0,
		int32 Arg0 = 0)
	{
		FDifferentialResult Out;
		Out.bUnoptimizedSucceeded = CompileAndRunInt(
			Source, FuncName, false, ArgCount, Arg0, Out.UnoptimizedReturn, Out.UnoptimizedInstructions);
		Out.bOptimizedSucceeded = CompileAndRunInt(
			Source, FuncName, true, ArgCount, Arg0, Out.OptimizedReturn, Out.OptimizedInstructions);
		return Out;
	}

	static asSByteCodeInstruction MakeInst(asEBCInstr Op)
	{
		asSByteCodeInstruction Inst;
		Inst.Opcode = Op;
		return Inst;
	}

	static asSByteCodeInstruction MakeInst1(asEBCInstr Op, asSByteCodeOperand A)
	{
		asSByteCodeInstruction Inst;
		Inst.Opcode = Op;
		Inst.Operands.Add(A);
		return Inst;
	}

	static asSByteCodeInstruction MakeInst2(asEBCInstr Op, asSByteCodeOperand A, asSByteCodeOperand B)
	{
		asSByteCodeInstruction Inst;
		Inst.Opcode = Op;
		Inst.Operands.Add(A);
		Inst.Operands.Add(B);
		return Inst;
	}
}

TEST_CASE("AngelscriptCore.VM.ByteCodeOptimizer.L1JumpChainFallthroughAndUnreachablePruning", "[VM][ByteCodeOptimizer]")
{
	asCByteCodeImage Image;
	Image.Strings.Add(TEXT("L1Test.as"));

	asSByteCodeFunctionBody& Body = Image.Functions.AddDefaulted_GetRef();
	uint8 KeyBytes[asSStableKey::ByteCount] = { 1 };
	REQUIRE(asSStableKey::TryCreate(MakeArrayView(KeyBytes), Body.FunctionKey));
	Body.FrameSize = 4;
	Body.Frame.LocalDwords = 4;
	Body.Frame.ResultDwords = 0;

	// 0: JMP 1          (fallthrough jump -> removed)
	// 1: JMP 2          (jump chain 1 -> 2 -> 4)
	// 2: JMP 4          (unreachable after folding -> removed)
	// 3: SetV4 1, 999   (unreachable dead instruction -> removed)
	// 4: RET 0          (live return)
	// 5: SetV4 1, 888   (unreachable after RET -> removed)
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst1(asBC_JMP, ByteImm32(1)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst1(asBC_JMP, ByteImm32(2)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst1(asBC_JMP, ByteImm32(4)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst2(asBC_SetV4, ByteLocal(1), ByteImm32(999)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst1(asBC_RET, ByteImm16(0)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst2(asBC_SetV4, ByteLocal(1), ByteImm32(888)));

	Body.Source.Add({ 0, 1, 1, 0 });
	Body.Source.Add({ 4, 5, 1, 0 });
	Body.Source.Add({ 5, 6, 1, 0 });

	asSByteCodeOptimizeStats Stats;
	const asEByteCodeVerifyStatus Status = asCByteCodeOptimizer::Optimize(Image, asSByteCodeOptimizeOptions(), &Stats);
	CHECK(Status == asEByteCodeVerifyStatus::Succeeded);
	CHECK(Stats.InstructionsBefore == 6);
	CHECK(Stats.InstructionsAfter == 1);
	CHECK(Body.Instructions.Num() == 1);
	CHECK(Body.Instructions[0].Opcode == asBC_RET);
	CHECK(Stats.JumpChainsFolded >= 1);
	CHECK(Stats.UnreachableInstructionsRemoved >= 2);
	for (const asSByteCodeSourceRecord& Rec : Body.Source)
	{
		CHECK(Rec.InstructionIndex < static_cast<asUINT>(Body.Instructions.Num()));
	}
}

TEST_CASE("AngelscriptCore.VM.ByteCodeOptimizer.L2RedundantPushPopAndConstantBranchFolding", "[VM][ByteCodeOptimizer]")
{
	asCByteCodeImage Image;
	asSByteCodeFunctionBody& Body = Image.Functions.AddDefaulted_GetRef();
	uint8 KeyBytes[asSStableKey::ByteCount] = { 2 };
	REQUIRE(asSStableKey::TryCreate(MakeArrayView(KeyBytes), Body.FunctionKey));
	Body.FrameSize = 4;
	Body.Frame.LocalDwords = 4;
	Body.Frame.ResultDwords = 0;

	// 0: PshNull        \ redundant push+pop pair -> both removed
	// 1: PopPtr         /
	// 2: SetV4 1, 0
	// 3: CpyVtoR4 1
	// 4: JZ 6           (constant 0 -> always taken -> JMP 6; instr 5 pruned)
	// 5: SetV4 1, 777   (dead fallthrough)
	// 6: SetV4 1, 1
	// 7: CpyVtoR4 1
	// 8: JZ 10          (constant 1 -> never taken -> JZ removed; instr 10 pruned)
	// 9: RET 0
	// 10: SetV4 1, 888  (dead branch target)
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst(asBC_PshNull));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst(asBC_PopPtr));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst2(asBC_SetV4, ByteLocal(1), ByteImm32(0)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst1(asBC_CpyVtoR4, ByteLocal(1)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst1(asBC_JZ, ByteImm32(6)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst2(asBC_SetV4, ByteLocal(1), ByteImm32(777)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst2(asBC_SetV4, ByteLocal(1), ByteImm32(1)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst1(asBC_CpyVtoR4, ByteLocal(1)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst1(asBC_JZ, ByteImm32(10)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst1(asBC_RET, ByteImm16(0)));
	Body.Instructions.Add(VMByteCodeOptimizerTestsPrivate::MakeInst2(asBC_SetV4, ByteLocal(1), ByteImm32(888)));

	asSByteCodeOptimizeStats Stats;
	const asEByteCodeVerifyStatus Status = asCByteCodeOptimizer::Optimize(Image, asSByteCodeOptimizeOptions(), &Stats);
	CHECK(Status == asEByteCodeVerifyStatus::Succeeded);
	CHECK(Stats.PeepholeInstructionsRemoved == 2);
	CHECK(Stats.ConstantBranchesFolded == 2);
	CHECK(Stats.UnreachableInstructionsRemoved >= 2);
	CHECK(Stats.InstructionsAfter < Stats.InstructionsBefore);
	CHECK(Body.Instructions.Last().Opcode == asBC_RET);
}

TEST_CASE("AngelscriptCore.VM.ByteCodeOptimizer.DifferentialExecutionControlFlowDeadCodeAndSwitches", "[VM][ByteCodeOptimizer]")
{
	// 1. Constant branches + unreachable code after return
	{
		const FString Source = TEXT(
			"int Run()\n"
			"{\n"
			"    int Acc = 10;\n"
			"    if (false)\n"
			"    {\n"
			"        Acc += 999;\n"
			"        Acc *= 3;\n"
			"    }\n"
			"    if (true)\n"
			"    {\n"
			"        Acc += 32;\n"
			"    }\n"
			"    return Acc;\n"
			"    int Dead = Acc + 100;\n"
			"    return Dead;\n"
			"}\n");

		const VMByteCodeOptimizerTestsPrivate::FDifferentialResult Diff =
			VMByteCodeOptimizerTestsPrivate::RunDifferentialInt(Source, "Run");
		REQUIRE(Diff.bUnoptimizedSucceeded);
		REQUIRE(Diff.bOptimizedSucceeded);
		CHECK(Diff.OptimizedReturn == Diff.UnoptimizedReturn);
		CHECK(Diff.OptimizedReturn == 42);
		CHECK(Diff.OptimizedInstructions < Diff.UnoptimizedInstructions);
	}

	// 2. Loops with break/continue + nested branches
	{
		const FString Source = TEXT(
			"int Sum(int Limit)\n"
			"{\n"
			"    int Total = 0;\n"
			"    for (int I = 0; I < Limit; ++I)\n"
			"    {\n"
			"        if (I == 3) continue;\n"
			"        if (I == 8) break;\n"
			"        Total += I;\n"
			"    }\n"
			"    return Total;\n"
			"}\n");

		const VMByteCodeOptimizerTestsPrivate::FDifferentialResult Diff =
			VMByteCodeOptimizerTestsPrivate::RunDifferentialInt(Source, "Sum", 1, 12);
		REQUIRE(Diff.bUnoptimizedSucceeded);
		REQUIRE(Diff.bOptimizedSucceeded);
		CHECK(Diff.OptimizedReturn == Diff.UnoptimizedReturn);
		CHECK(Diff.OptimizedReturn == 25);
		CHECK(Diff.OptimizedInstructions <= Diff.UnoptimizedInstructions);
	}

	// 3. Switch with JMPP jump table + fallthrough + default
	{
		const FString Source = TEXT(
			"int Dispatch(int Key)\n"
			"{\n"
			"    int Out = 0;\n"
			"    switch (Key)\n"
			"    {\n"
			"    case 0: Out += 10; fallthrough;\n"
			"    case 1: Out += 20; break;\n"
			"    case 2: Out = 55; break;\n"
			"    case 3: Out = 77; break;\n"
			"    default: Out = -1; break;\n"
			"    }\n"
			"    return Out;\n"
			"}\n");

		for (int32 Key : { 0, 1, 2, 3, 99 })
		{
			const VMByteCodeOptimizerTestsPrivate::FDifferentialResult Diff =
				VMByteCodeOptimizerTestsPrivate::RunDifferentialInt(Source, "Dispatch", 1, Key);
			REQUIRE(Diff.bUnoptimizedSucceeded);
			REQUIRE(Diff.bOptimizedSucceeded);
			CHECK(Diff.OptimizedReturn == Diff.UnoptimizedReturn);
			CHECK(Diff.OptimizedInstructions <= Diff.UnoptimizedInstructions);
		}
	}
}

TEST_CASE("AngelscriptCore.VM.ByteCodeOptimizer.PreservesObjectLifetimesAndCleanupBoundaries", "[VM][ByteCodeOptimizer]")
{
	const FString Source = TEXT(
		"class Counter\n"
		"{\n"
		"    int Value = 0;\n"
		"    Counter(int V) { Value = V; }\n"
		"    int Get() const { return Value; }\n"
		"}\n"
		"int Run(int Mode)\n"
		"{\n"
		"    Counter A(10);\n"
		"    if (Mode == 0)\n"
		"    {\n"
		"        Counter B(5);\n"
		"        return A.Get() + B.Get();\n"
		"    }\n"
		"    if (false)\n"
		"    {\n"
		"        Counter DeadObj(999);\n"
		"        return DeadObj.Get();\n"
		"    }\n"
		"    Counter C(32);\n"
		"    return A.Get() + C.Get();\n"
		"}\n");

	for (int32 Mode : { 0, 1 })
	{
		const VMByteCodeOptimizerTestsPrivate::FDifferentialResult Diff =
			VMByteCodeOptimizerTestsPrivate::RunDifferentialInt(Source, "Run", 1, Mode);
		REQUIRE(Diff.bUnoptimizedSucceeded);
		REQUIRE(Diff.bOptimizedSucceeded);
		CHECK(Diff.OptimizedReturn == Diff.UnoptimizedReturn);
		CHECK(Diff.OptimizedReturn == (Mode == 0 ? 15 : 42));
		CHECK(Diff.OptimizedInstructions < Diff.UnoptimizedInstructions);
	}
}

TEST_CASE("AngelscriptCore.VM.ByteCodeOptimizer.CompilePerformanceOverheadGuard", "[VM][ByteCodeOptimizer][Perf]")
{
	FString LargeSource;
	LargeSource.Reserve(32 * 1024);
	for (int32 Idx = 0; Idx < 30; ++Idx)
	{
		LargeSource += FString::Printf(TEXT(
			"int Compute_%d(int X)\n"
			"{\n"
			"    int Acc = X;\n"
			"    if (false) { Acc += 12345; }\n"
			"    if (true) { Acc += %d; }\n"
			"    for (int I = 0; I < 4; ++I) { Acc += I; }\n"
			"    return Acc;\n"
			"    int Dead = Acc * 2;\n"
			"    return Dead;\n"
			"}\n"), Idx, Idx);
	}

	constexpr int32 Iterations = 4;
	double UnoptTotal = 0.0;
	double OptTotal = 0.0;
	int32 UnoptCount = 0;
	int32 OptCount = 0;

	for (int32 Iter = 0; Iter < Iterations; ++Iter)
	{
		{
			FSourceExecutionInput Input(LargeSource);
			Input.Options.bOptimizeByteCode = false;
			const double T0 = FPlatformTime::Seconds();
			asCBuilder Builder(Input.Sources, Input.Options);
			REQUIRE(Builder.RunThrough());
			UnoptTotal += (FPlatformTime::Seconds() - T0);
			UnoptCount = VMByteCodeOptimizerTestsPrivate::CountImageInstructions(Builder);
		}
		{
			FSourceExecutionInput Input(LargeSource);
			Input.Options.bOptimizeByteCode = true;
			const double T0 = FPlatformTime::Seconds();
			asCBuilder Builder(Input.Sources, Input.Options);
			REQUIRE(Builder.RunThrough());
			OptTotal += (FPlatformTime::Seconds() - T0);
			OptCount = VMByteCodeOptimizerTestsPrivate::CountImageInstructions(Builder);
		}
	}

	const double MeanUnoptMs = (UnoptTotal / Iterations) * 1000.0;
	const double MeanOptMs = (OptTotal / Iterations) * 1000.0;
	const double OverheadMs = FMath::Max(0.0, MeanOptMs - MeanUnoptMs);

	INFO("ByteCodeOptimizer Perf: UnoptMs=" << MeanUnoptMs
		<< " ms (" << UnoptCount << " instrs), OptMs=" << MeanOptMs
		<< " ms (" << OptCount << " instrs), OverheadMs=" << OverheadMs << " ms");

	CHECK(OptCount < UnoptCount);
	CHECK(OverheadMs < 25.0);
}
