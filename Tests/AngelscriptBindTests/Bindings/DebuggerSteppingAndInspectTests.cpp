#include "Bindings/DebuggerTestClientHelper.h"

#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Framework/Source/AngelscriptTestSourceParseResult.h"
#include "Misc/Guid.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_AS_DEBUGSERVER && WITH_ANGELSCRIPT_TESTS

namespace DebuggerSteppingAndInspectTestsPrivate
{
	using namespace AngelscriptDebuggerTest;

	static FString MakeUniquePackage(const TCHAR* Prefix)
	{
		return FString::Printf(TEXT("/Script/Angelscript%s_%s"),
			Prefix,
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	}

	static AngelscriptTest::FAngelscriptTestCode& EnsureCatalogActivated()
	{
		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}
		return Catalog;
	}

	static FAngelscriptEngineStartupRequest MakeInMemoryRequest(
		const FString& VirtualPath,
		TConstArrayView<uint8> Bytes,
		int32 Port,
		const TCHAR* PackagePrefix)
	{
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.ScriptPackageName = MakeUniquePackage(PackagePrefix);
		Req.bEnableModuleCache = false;
		Req.DebugServerPort = Port;

		FAngelscriptInMemorySource Src;
		Src.VirtualPath = VirtualPath;
		Src.SourceBytes.Append(Bytes.GetData(), Bytes.Num());
		Req.InMemorySources.Add(MoveTemp(Src));
		return Req;
	}

	static const FAngelscriptVariable* FindVar(const FAngelscriptVariables& Vars, const TCHAR* Name)
	{
		for (const FAngelscriptVariable& V : Vars.Variables)
		{
			if (V.Name == Name)
			{
				return &V;
			}
		}
		return nullptr;
	}

	static bool RequestCallStackSync(FLoopbackDebugClient& Client, FAngelscriptCallStack& OutStack)
	{
		if (!Client.SendEmpty(EDebugMessageType::RequestCallStack))
		{
			return false;
		}
		FAngelscriptDebugMessageEnvelope Env;
		if (!Client.WaitForMessageType(EDebugMessageType::CallStack, Env, 3.0))
		{
			return false;
		}
		return FLoopbackDebugClient::Deserialize(Env, OutStack);
	}

	static bool RequestVariablesSync(FLoopbackDebugClient& Client, const FString& Path, FAngelscriptVariables& OutVars)
	{
		if (!Client.SendRequestVariables(Path))
		{
			return false;
		}
		FAngelscriptDebugMessageEnvelope Env;
		if (!Client.WaitForMessageType(EDebugMessageType::Variables, Env, 3.0))
		{
			return false;
		}
		return FLoopbackDebugClient::Deserialize(Env, OutVars);
	}

	static bool RequestEvaluateSync(FLoopbackDebugClient& Client, const FString& Path, FAngelscriptVariable& OutVar, int32 Frame = 0)
	{
		if (!Client.SendRequestEvaluate(Path, Frame))
		{
			return false;
		}
		FAngelscriptDebugMessageEnvelope Env;
		if (!Client.WaitForMessageType(EDebugMessageType::Evaluate, Env, 3.0))
		{
			return false;
		}
		return FLoopbackDebugClient::Deserialize(Env, OutVar);
	}
}

TEST_CASE("AngelscriptBind.Debugger.SteppingCfgStepOverStepInStepOutAndCallStack", "[Debugger][Stepping]")
{
	using namespace DebuggerSteppingAndInspectTestsPrivate;

	AngelscriptTest::FAngelscriptTestCode& Catalog = EnsureCatalogActivated();
	const AngelscriptTest::FAngelscriptTestSourceResult Result =
		Catalog.Get(TEXT("Generated/DebuggerSteppingCfg/Positive"), TEXT("dbg-stepping-cfg-points"));
	REQUIRE(Result.IsSuccess());

	const AngelscriptTest::FAngelscriptTestSource Source = Result.GetCase()->GetSource();
	const TConstArrayView<uint8> Bytes = Source.GetBytes();
	const AngelscriptTest::FAngelscriptTestAnnotations& Ann = Source.GetAnnotations();

	const int32* BpSeqStartOffset = Ann.GetBreakpoint(TEXT("bp_seq_start"));
	const int32* PtStepSeq1Offset = Ann.GetPoint(TEXT("step_seq_1"));
	const int32* PtStepInBodyOffset = Ann.GetPoint(TEXT("step_in_body"));
	const int32* PtStepSeq2Offset = Ann.GetPoint(TEXT("step_seq_2"));
	const int32* BpLoopEntryOffset = Ann.GetBreakpoint(TEXT("bp_loop_entry"));
	REQUIRE(BpSeqStartOffset != nullptr);
	REQUIRE(PtStepSeq1Offset != nullptr);
	REQUIRE(PtStepInBodyOffset != nullptr);
	REQUIRE(PtStepSeq2Offset != nullptr);
	REQUIRE(BpLoopEntryOffset != nullptr);

	const int32 BpSeqStartLine = ByteOffsetToOneBasedLine(Bytes, *BpSeqStartOffset);
	const int32 PtStepSeq1Line = ByteOffsetToOneBasedLine(Bytes, *PtStepSeq1Offset);
	const int32 PtStepInBodyLine = ByteOffsetToOneBasedLine(Bytes, *PtStepInBodyOffset);
	const int32 PtStepSeq2Line = ByteOffsetToOneBasedLine(Bytes, *PtStepSeq2Offset);
	const int32 BpLoopEntryLine = ByteOffsetToOneBasedLine(Bytes, *BpLoopEntryOffset);

	const int32 Port = AllocTestDebugPort();
	const FString VirtualPath = TEXT("DebuggerSteppingCfg.as");
	FAngelscriptEngine Runtime;
	Runtime.Start(MakeInMemoryRequest(VirtualPath, Bytes, Port, TEXT("DbgStepCfg")));
	ON_SCOPE_EXIT { Runtime.Stop(); };
	REQUIRE(Runtime.IsReady());
	REQUIRE(Runtime.DebugServer != nullptr);

	FLoopbackDebugClient Client;
	REQUIRE(Client.Connect(Port, Runtime.DebugServer));
	REQUIRE(Client.SendStartDebugging(2));
	FAngelscriptDebugMessageEnvelope VerEnv;
	REQUIRE(Client.WaitForMessageType(EDebugMessageType::DebugServerVersion, VerEnv, 3.0, Runtime.DebugServer));

	// Set breakpoint at @breakpoint bp_seq_start
	REQUIRE(Client.SendSetBreakpoint(VirtualPath, BpSeqStartLine, 1, TEXT("DebuggerSteppingCfg")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 1;
	});

	asIScriptFunction* SeqFn = FindScriptFunction(Runtime, "DbgStepSequentialAndCall");
	REQUIRE(SeqFn != nullptr);

	FAngelscriptCallStack StackAtBp;
	FAngelscriptCallStack StackAfterStepOver;
	FAngelscriptCallStack StackAfterStepIn;
	FAngelscriptCallStack StackAfterStepOut;
	bool bFlowCompleted = false;

	int32 FlowStep = 0;
	const FScriptRunResult SeqRun = ExecuteFunctionWithClientThread(Runtime, SeqFn, [&]()
	{
		FAngelscriptDebugMessageEnvelope Env;
		// 1. Hit bp_seq_start ("int A = 10;")
		FlowStep = 1;
		if (!Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 3.0)) return;
		FlowStep = 2;
		if (!RequestCallStackSync(Client, StackAtBp)) return;

		// 2. StepOver -> should land on step_seq_1 ("int B = DbgStepCallee(A);")
		FlowStep = 3;
		Client.SendEmpty(EDebugMessageType::StepOver);
		if (!Client.WaitForMessageType(EDebugMessageType::HasContinued, Env, 3.0)) return;
		FlowStep = 4;
		if (!Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 3.0)) return;
		FlowStep = 5;
		if (!RequestCallStackSync(Client, StackAfterStepOver)) return;

		// 3. StepIn -> should enter DbgStepCallee at step_in_body ("int Y = X * 2;")
		FlowStep = 6;
		Client.SendEmpty(EDebugMessageType::StepIn);
		if (!Client.WaitForMessageType(EDebugMessageType::HasContinued, Env, 3.0)) return;
		FlowStep = 7;
		if (!Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 3.0)) return;
		FlowStep = 8;
		if (!RequestCallStackSync(Client, StackAfterStepIn)) return;

		// 4. StepOut -> should return to DbgStepSequentialAndCall at step_seq_2 ("return A + B;")
		FlowStep = 9;
		Client.SendEmpty(EDebugMessageType::StepOut);
		if (!Client.WaitForMessageType(EDebugMessageType::HasContinued, Env, 3.0)) return;
		FlowStep = 10;
		if (!Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 3.0)) return;
		FlowStep = 11;
		if (!RequestCallStackSync(Client, StackAfterStepOut)) return;

		// 5. Continue to completion
		FlowStep = 12;
		Client.SendEmpty(EDebugMessageType::Continue);
		if (!Client.WaitForMessageType(EDebugMessageType::HasContinued, Env, 3.0)) return;
		bFlowCompleted = true;
	});

	INFO("FlowStep=" << FlowStep
		<< " BpLine=" << (StackAtBp.Frames.Num() ? StackAtBp.Frames[0].LineNumber : -1)
		<< " OverLine=" << (StackAfterStepOver.Frames.Num() ? StackAfterStepOver.Frames[0].LineNumber : -1)
		<< " InFn=" << (StackAfterStepIn.Frames.Num() ? TCHAR_TO_UTF8(*StackAfterStepIn.Frames[0].Name) : "<none>")
		<< " OutFn=" << (StackAfterStepOut.Frames.Num() ? TCHAR_TO_UTF8(*StackAfterStepOut.Frames[0].Name) : "<none>"));
	CHECK(SeqRun.ExecStatus == asEXECUTION_FINISHED);
	CHECK(SeqRun.ReturnInt == 31);
	REQUIRE(bFlowCompleted);

	REQUIRE(StackAtBp.Frames.Num() >= 1);
	CHECK(StackAtBp.Frames[0].Name == TEXT("DbgStepSequentialAndCall"));
	CHECK(StackAtBp.Frames[0].LineNumber >= BpSeqStartLine);

	REQUIRE(StackAfterStepOver.Frames.Num() >= 1);
	CHECK(StackAfterStepOver.Frames[0].Name == TEXT("DbgStepSequentialAndCall"));
	CHECK(StackAfterStepOver.Frames[0].LineNumber >= PtStepSeq1Line);
	CHECK(StackAfterStepOver.Frames[0].LineNumber > StackAtBp.Frames[0].LineNumber);

	REQUIRE(StackAfterStepIn.Frames.Num() >= 2);
	CHECK(StackAfterStepIn.Frames[0].Name == TEXT("DbgStepCallee"));
	CHECK(StackAfterStepIn.Frames[0].LineNumber >= PtStepInBodyLine);
	CHECK(StackAfterStepIn.Frames[1].Name == TEXT("DbgStepSequentialAndCall"));

	REQUIRE(StackAfterStepOut.Frames.Num() >= 1);
	CHECK(StackAfterStepOut.Frames[0].Name == TEXT("DbgStepSequentialAndCall"));
	CHECK(StackAfterStepOut.Frames[0].LineNumber >= PtStepSeq2Line);

	// Now test loop stepping at @breakpoint bp_loop_entry
	REQUIRE(Client.SendClearBreakpoints(VirtualPath, TEXT("DebuggerSteppingCfg")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 0;
	});
	REQUIRE(Client.SendSetBreakpoint(VirtualPath, BpLoopEntryLine, 2, TEXT("DebuggerSteppingCfg")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 1;
	});

	asIScriptFunction* LoopFn = FindScriptFunction(Runtime, "DbgStepBranchAndLoop");
	REQUIRE(LoopFn != nullptr);

	TArray<int32> LoopLines;
	bool bLoopFlowDone = false;
	const FScriptRunResult LoopRun = ExecuteFunctionWithClientThread(Runtime, LoopFn, [&]()
	{
		FAngelscriptDebugMessageEnvelope Env;
		if (!Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 3.0)) return;
		FAngelscriptCallStack St;
		if (RequestCallStackSync(Client, St) && St.Frames.Num() > 0)
		{
			LoopLines.Add(St.Frames[0].LineNumber);
		}
		// Perform 3 StepOver transitions inside the loop/branch
		for (int32 StepIdx = 0; StepIdx < 3; ++StepIdx)
		{
			Client.SendEmpty(EDebugMessageType::StepOver);
			if (!Client.WaitForMessageType(EDebugMessageType::HasContinued, Env, 3.0)) return;
			if (!Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 3.0)) return;
			St.Frames.Reset();
			if (RequestCallStackSync(Client, St) && St.Frames.Num() > 0)
			{
				LoopLines.Add(St.Frames[0].LineNumber);
			}
		}
		Client.SendEmpty(EDebugMessageType::Continue);
		if (!Client.WaitForMessageType(EDebugMessageType::HasContinued, Env, 3.0)) return;
		bLoopFlowDone = true;
	});

	CHECK(LoopRun.ExecStatus == asEXECUTION_FINISHED);
	CHECK(LoopRun.ReturnInt == 64);
	CHECK(bLoopFlowDone);
	CHECK(LoopLines.Num() == 4);
}

TEST_CASE("AngelscriptBind.Debugger.GeneratedVariableTypesInspectionAndEvaluate", "[Debugger][Variables][Evaluate]")
{
	using namespace DebuggerSteppingAndInspectTestsPrivate;

	// Use AS_TEST_SOURCE + FAngelscriptTestAnnotations::Parse with @breakpoint markers
	// covering all 15+ Unreal AngelScript primitive, enum, struct, handle, and global kinds.
	const AngelscriptTest::FAngelscriptTestSourceParseResult Parsed =
		AngelscriptTest::FAngelscriptTestAnnotations::Parse(AS_TEST_SOURCE(R"AS(
enum EDbgKind { Alpha = 1, Beta = 2 }
struct DbgPair { int A = 3; float32 B = 4.5f; }
class UDbgObj : UObject { UPROPERTY() int Tag = 7; }
int GDbgGlobal = 99;

int DbgInspectPrimitives()
{
	bool VBool = true;
	int8 VI8 = -8;
	int16 VI16 = -16;
	int VI32 = 32;
	int64 VI64 = 64;
	uint8 VU8 = 8;
	uint16 VU16 = 16;
	uint VU32 = 32;
	uint64 VU64 = 64;
	float32 VF32 = 1.5f;
	float64 VF64 = 2.5;
	/** @breakpoint bp_primitives */
	return (VBool ? 1 : 0) + int(VI8) + int(VI16) + VI32 + int(VI64) + int(VU8) + int(VU16) + int(VU32) + int(VU64) + int(VF32 + VF64);
}

int DbgInspectAggregatesAndHandles(UDbgObj InH)
{
	EDbgKind E = EDbgKind::Beta;
	DbgPair S;
	UDbgObj H = InH;
	UDbgObj NullH = nullptr;
	/** @breakpoint bp_aggregates */
	return int(E) + S.A + (H != nullptr ? H.Tag : 0) + (NullH == nullptr ? 30 : 0);
}
)AS"));
	REQUIRE(Parsed.IsSuccess());

	const AngelscriptTest::FAngelscriptTestSource& Source = *Parsed.GetSource();
	const TConstArrayView<uint8> Bytes = Source.GetBytes();
	const AngelscriptTest::FAngelscriptTestAnnotations& Ann = Source.GetAnnotations();

	const int32* BpPrimitivesOffset = Ann.GetBreakpoint(TEXT("bp_primitives"));
	const int32* BpAggregatesOffset = Ann.GetBreakpoint(TEXT("bp_aggregates"));
	REQUIRE(BpPrimitivesOffset != nullptr);
	REQUIRE(BpAggregatesOffset != nullptr);

	const int32 BpPrimitivesLine = ByteOffsetToOneBasedLine(Bytes, *BpPrimitivesOffset);
	const int32 BpAggregatesLine = ByteOffsetToOneBasedLine(Bytes, *BpAggregatesOffset);

	const int32 Port = AllocTestDebugPort();
	const FString VirtualPath = TEXT("DebuggerVariableTypes.as");
	FAngelscriptEngine Runtime;
	Runtime.Start(MakeInMemoryRequest(VirtualPath, Bytes, Port, TEXT("DbgVarTypes")));
	ON_SCOPE_EXIT { Runtime.Stop(); };
	INFO("Diag: " << TCHAR_TO_UTF8(*Runtime.GetDiagnostic()));
	REQUIRE(Runtime.IsReady());
	REQUIRE(Runtime.DebugServer != nullptr);

	UClass* DbgObjClass = Runtime.FindScriptClass(TEXT("UDbgObj"));
	REQUIRE(DbgObjClass != nullptr);
	TStrongObjectPtr<UObject> DbgObjInstance(NewObject<UObject>(GetTransientPackage(), DbgObjClass));
	REQUIRE(DbgObjInstance.IsValid());

	FLoopbackDebugClient Client;
	REQUIRE(Client.Connect(Port, Runtime.DebugServer));
	REQUIRE(Client.SendStartDebugging(2));
	FAngelscriptDebugMessageEnvelope VerEnv;
	REQUIRE(Client.WaitForMessageType(EDebugMessageType::DebugServerVersion, VerEnv, 3.0, Runtime.DebugServer));

	REQUIRE(Client.SendSetBreakpoint(VirtualPath, BpPrimitivesLine, 10, TEXT("DebuggerVariableTypes")));
	REQUIRE(Client.SendSetBreakpoint(VirtualPath, BpAggregatesLine, 11, TEXT("DebuggerVariableTypes")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 2;
	});

	asIScriptFunction* PrimFn = FindScriptFunction(Runtime, "DbgInspectPrimitives");
	asIScriptFunction* AggFn = FindScriptFunction(Runtime, "DbgInspectAggregatesAndHandles");
	REQUIRE(PrimFn != nullptr);
	REQUIRE(AggFn != nullptr);

	FAngelscriptVariables PrimLocals;
	FAngelscriptVariables ModuleGlobals;
	FAngelscriptVariables AggLocals;
	FAngelscriptVariables StructMembers;
	FAngelscriptVariable EvalSA;
	FAngelscriptVariable EvalHTag;
	FAngelscriptVariable EvalGlobal;
	bool bBothStopsCompleted = false;

	Runtime.DebugServer->MaxPauseTimeoutSeconds = 5.0f;
	std::thread ClientThread([&]()
	{
		FAngelscriptDebugMessageEnvelope Env;

		// Stop 1: bp_primitives inside DbgInspectPrimitives
		if (!Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 3.0)) return;
		if (!RequestVariablesSync(Client, TEXT("0:%local%"), PrimLocals)) return;
		if (!RequestVariablesSync(Client, TEXT("0:%module%"), ModuleGlobals)) return;
		if (!RequestEvaluateSync(Client, TEXT("GDbgGlobal"), EvalGlobal, 0)) return;

		Client.SendEmpty(EDebugMessageType::Continue);
		if (!Client.WaitForMessageType(EDebugMessageType::HasContinued, Env, 3.0)) return;

		// Stop 2: bp_aggregates inside DbgInspectAggregatesAndHandles
		if (!Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 3.0)) return;
		if (!RequestVariablesSync(Client, TEXT("0:%local%"), AggLocals)) return;
		if (!RequestVariablesSync(Client, TEXT("0:S"), StructMembers)) return;
		if (!RequestEvaluateSync(Client, TEXT("S.A"), EvalSA, 0)) return;
		if (!RequestEvaluateSync(Client, TEXT("H.Tag"), EvalHTag, 0)) return;

		Client.SendEmpty(EDebugMessageType::Continue);
		if (!Client.WaitForMessageType(EDebugMessageType::HasContinued, Env, 3.0)) return;
		bBothStopsCompleted = true;
	});

	int32 PrimRet = 0;
	int32 AggRet = 0;
	{
		FAngelscriptEngineScope Scope(Runtime);
		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		asIScriptContext* Ctx = ScriptEngine->RequestContext();
		ON_SCOPE_EXIT { if (Ctx != nullptr) ScriptEngine->ReturnContext(Ctx); };
		if (Ctx != nullptr)
		{
			if (Ctx->Prepare(PrimFn) >= 0 && Ctx->Execute() == asEXECUTION_FINISHED)
			{
				PrimRet = static_cast<int32>(Ctx->GetReturnDWord());
			}
			if (Ctx->Prepare(AggFn) >= 0)
			{
				Ctx->SetArgAddress(0, DbgObjInstance.Get());
				if (Ctx->Execute() == asEXECUTION_FINISHED)
				{
					AggRet = static_cast<int32>(Ctx->GetReturnDWord());
				}
			}
		}
	}
	if (ClientThread.joinable())
	{
		ClientThread.join();
	}

	CHECK(PrimRet == 197);
	CHECK(AggRet == 42);
	REQUIRE(bBothStopsCompleted);

	DbgObjInstance.Reset();
	CollectGarbage(RF_NoFlags, true);

	// Verify primitives
	const FAngelscriptVariable* VBool = FindVar(PrimLocals, TEXT("VBool"));
	const FAngelscriptVariable* VI8 = FindVar(PrimLocals, TEXT("VI8"));
	const FAngelscriptVariable* VI16 = FindVar(PrimLocals, TEXT("VI16"));
	const FAngelscriptVariable* VI32 = FindVar(PrimLocals, TEXT("VI32"));
	const FAngelscriptVariable* VI64 = FindVar(PrimLocals, TEXT("VI64"));
	const FAngelscriptVariable* VU8 = FindVar(PrimLocals, TEXT("VU8"));
	const FAngelscriptVariable* VU32 = FindVar(PrimLocals, TEXT("VU32"));
	const FAngelscriptVariable* VF32 = FindVar(PrimLocals, TEXT("VF32"));
	const FAngelscriptVariable* VF64 = FindVar(PrimLocals, TEXT("VF64"));
	REQUIRE(VBool != nullptr);
	CHECK(VBool->Value == TEXT("true"));
	REQUIRE(VI8 != nullptr);
	CHECK(VI8->Value == TEXT("-8"));
	REQUIRE(VI16 != nullptr);
	CHECK(VI16->Value == TEXT("-16"));
	REQUIRE(VI32 != nullptr);
	CHECK(VI32->Value == TEXT("32"));
	REQUIRE(VI64 != nullptr);
	CHECK(VI64->Value == TEXT("64"));
	REQUIRE(VU8 != nullptr);
	CHECK(VU8->Value == TEXT("8"));
	REQUIRE(VU32 != nullptr);
	CHECK(VU32->Value == TEXT("32"));
	REQUIRE(VF32 != nullptr);
	CHECK(VF32->Value.StartsWith(TEXT("1.5")));
	REQUIRE(VF64 != nullptr);
	CHECK(VF64->Value.StartsWith(TEXT("2.5")));

	// Verify globals
	FString ModGlobalNames;
	for (const FAngelscriptVariable& V : ModuleGlobals.Variables)
	{
		ModGlobalNames += V.Name + TEXT("=") + V.Value + TEXT(",");
	}
	INFO("ModuleGlobals(" << ModuleGlobals.Variables.Num() << ")=" << TCHAR_TO_UTF8(*ModGlobalNames)
		<< " EvalGlobal=" << TCHAR_TO_UTF8(*EvalGlobal.Value));
	const FAngelscriptVariable* GlobalVar = FindVar(ModuleGlobals, TEXT("GDbgGlobal"));
	REQUIRE(GlobalVar != nullptr);
	CHECK(GlobalVar->Value == TEXT("99"));
	CHECK(EvalGlobal.Value == TEXT("99"));

	// Verify enum, struct, handle, null handle
	const FAngelscriptVariable* VarE = FindVar(AggLocals, TEXT("E"));
	const FAngelscriptVariable* VarS = FindVar(AggLocals, TEXT("S"));
	const FAngelscriptVariable* VarH = FindVar(AggLocals, TEXT("H"));
	const FAngelscriptVariable* VarNullH = FindVar(AggLocals, TEXT("NullH"));
	REQUIRE(VarE != nullptr);
	CHECK(VarE->Value.Contains(TEXT("Beta")));
	REQUIRE(VarS != nullptr);
	CHECK(VarS->bHasMembers);
	REQUIRE(VarH != nullptr);
	CHECK(VarH->bHasMembers);
	REQUIRE(VarNullH != nullptr);
	CHECK(VarNullH->Value.Contains(TEXT("nullptr")));

	// Verify struct member expansion & RequestEvaluate
	const FAngelscriptVariable* MemberA = FindVar(StructMembers, TEXT("A"));
	REQUIRE(MemberA != nullptr);
	CHECK(MemberA->Value == TEXT("3"));
	CHECK(EvalSA.Value == TEXT("3"));
	CHECK(EvalHTag.Value == TEXT("7"));
}

TEST_CASE("AngelscriptBind.Debugger.GeneratedCondBpMatrix", "[Debugger][Breakpoint][Conditional]")
{
	using namespace DebuggerSteppingAndInspectTestsPrivate;

	AngelscriptTest::FAngelscriptTestCode& Catalog = EnsureCatalogActivated();
	const AngelscriptTest::FAngelscriptTestSourceResult Result =
		Catalog.Get(TEXT("Generated/DebuggerCondBpMatrix/Positive"), TEXT("dbg-cond-bp-6-ops"));
	REQUIRE(Result.IsSuccess());

	const AngelscriptTest::FAngelscriptTestSource Source = Result.GetCase()->GetSource();
	const TConstArrayView<uint8> Bytes = Source.GetBytes();
	const AngelscriptTest::FAngelscriptTestAnnotations& Ann = Source.GetAnnotations();

	const int32* BpEqOffset = Ann.GetBreakpoint(TEXT("bp_cond_eq"));
	const int32* BpGtOffset = Ann.GetBreakpoint(TEXT("bp_cond_gt"));
	REQUIRE(BpEqOffset != nullptr);
	REQUIRE(BpGtOffset != nullptr);

	const int32 BpEqLine = ByteOffsetToOneBasedLine(Bytes, *BpEqOffset);
	const int32 BpGtLine = ByteOffsetToOneBasedLine(Bytes, *BpGtOffset);

	const int32 Port = AllocTestDebugPort();
	const FString VirtualPath = TEXT("DebuggerCondBpMatrix.as");
	FAngelscriptEngine Runtime;
	Runtime.Start(MakeInMemoryRequest(VirtualPath, Bytes, Port, TEXT("DbgCondMat")));
	ON_SCOPE_EXIT { Runtime.Stop(); };
	REQUIRE(Runtime.IsReady());
	REQUIRE(Runtime.DebugServer != nullptr);

	FLoopbackDebugClient Client;
	REQUIRE(Client.Connect(Port, Runtime.DebugServer));
	REQUIRE(Client.SendStartDebugging(2));
	FAngelscriptDebugMessageEnvelope VerEnv;
	REQUIRE(Client.WaitForMessageType(EDebugMessageType::DebugServerVersion, VerEnv, 3.0, Runtime.DebugServer));

	REQUIRE(Client.SendSetBreakpoint(VirtualPath, BpEqLine, 20, TEXT("DebuggerCondBpMatrix"), TEXT("St.Step == St.Threshold")));
	REQUIRE(Client.SendSetBreakpoint(VirtualPath, BpGtLine, 21, TEXT("DebuggerCondBpMatrix"), TEXT("St.Step > St.Threshold")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 2;
	});

	asIScriptFunction* VerifyFn = FindScriptFunction(Runtime, "VerifyGroup");
	REQUIRE(VerifyFn != nullptr);

	TArray<FString> ObservedSteps;
	const FScriptRunResult Run = ExecuteFunctionWithClientThread(Runtime, VerifyFn, [&]()
	{
		// Expect 1 hit for == (Step=3) and 2 hits for > (Step=4, Step=5) => total 3 stops
		for (int32 ExpectedStop = 0; ExpectedStop < 3; ++ExpectedStop)
		{
			FAngelscriptDebugMessageEnvelope Env;
			if (!Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 3.0))
			{
				break;
			}
			FAngelscriptVariable StepVar;
			if (RequestEvaluateSync(Client, TEXT("St.Step"), StepVar, 0))
			{
				ObservedSteps.Add(StepVar.Value);
			}
			Client.SendEmpty(EDebugMessageType::Continue);
			Client.WaitForMessageType(EDebugMessageType::HasContinued, Env, 3.0);
		}
	});

	FString StepsJoined;
	for (const FString& S : ObservedSteps) StepsJoined += S + TEXT(",");
	INFO("BpEqLine=" << BpEqLine << " BpGtLine=" << BpGtLine << " Observed=" << TCHAR_TO_UTF8(*StepsJoined));
	CHECK(Run.ExecStatus == asEXECUTION_FINISHED);
	CHECK(Run.ReturnInt == 0);
	REQUIRE(ObservedSteps.Num() == 3);
	CHECK(ObservedSteps[0] == TEXT("3"));
	CHECK(ObservedSteps[1] == TEXT("4"));
	CHECK(ObservedSteps[2] == TEXT("5"));
}

TEST_CASE("AngelscriptBind.Debugger.UnrealContainersAndUObjectInspection", "[Debugger][Variables][Containers]")
{
	using namespace DebuggerSteppingAndInspectTestsPrivate;

	const AngelscriptTest::FAngelscriptTestSourceParseResult Parsed =
		AngelscriptTest::FAngelscriptTestAnnotations::Parse(AS_TEST_SOURCE(R"AS(
class UDebugInspectObj : UObject
{
	UPROPERTY()
	int ObjValue = 77;
}

int InspectUEContainers(UDebugInspectObj InObj)
{
	FString Greeting = "HelloDbg";
	TArray<int> Arr;
	Arr.Add(11);
	Arr.Add(22);
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	TSet<int> SetVals;
	SetVals.Add(55);
	UDebugInspectObj Obj = InObj;
	/** @breakpoint bp_ue_containers */
	return Arr.Num() + Map.Num() + SetVals.Num() + (Obj != nullptr ? Obj.ObjValue : 0);
}
)AS"));
	REQUIRE(Parsed.IsSuccess());

	const AngelscriptTest::FAngelscriptTestSource& Source = *Parsed.GetSource();
	const TConstArrayView<uint8> Bytes = Source.GetBytes();
	const int32* BpOffset = Source.GetAnnotations().GetBreakpoint(TEXT("bp_ue_containers"));
	REQUIRE(BpOffset != nullptr);
	const int32 BpLine = ByteOffsetToOneBasedLine(Bytes, *BpOffset);

	const int32 Port = AllocTestDebugPort();
	const FString VirtualPath = TEXT("DebuggerUEContainers.as");
	FAngelscriptEngine Runtime;
	Runtime.Start(MakeInMemoryRequest(VirtualPath, Bytes, Port, TEXT("DbgUECont")));
	ON_SCOPE_EXIT { Runtime.Stop(); };
	INFO("Diag: " << TCHAR_TO_UTF8(*Runtime.GetDiagnostic()));
	REQUIRE(Runtime.IsReady());
	REQUIRE(Runtime.DebugServer != nullptr);

	UClass* ScriptClass = Runtime.FindScriptClass(TEXT("UDebugInspectObj"));
	REQUIRE(ScriptClass != nullptr);
	TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), ScriptClass));
	REQUIRE(Instance.IsValid());

	asIScriptFunction* InspectFn = FindScriptFunction(Runtime, "InspectUEContainers");
	REQUIRE(InspectFn != nullptr);

	FLoopbackDebugClient Client;
	REQUIRE(Client.Connect(Port, Runtime.DebugServer));
	REQUIRE(Client.SendStartDebugging(2));
	FAngelscriptDebugMessageEnvelope VerEnv;
	REQUIRE(Client.WaitForMessageType(EDebugMessageType::DebugServerVersion, VerEnv, 3.0, Runtime.DebugServer));

	REQUIRE(Client.SendSetBreakpoint(VirtualPath, BpLine, 30, TEXT("DebuggerUEContainers")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 1;
	});

	FAngelscriptVariables Locals;
	FAngelscriptVariables ArrMembers;
	FAngelscriptVariables MapMembers;
	FAngelscriptVariables SetMembers;
	FAngelscriptVariables ObjMembers;
	FAngelscriptVariable EvalObjVal;
	bool bDone = false;

	int32 UEStep = 0;
	Runtime.DebugServer->MaxPauseTimeoutSeconds = 5.0f;
	std::thread ClientThread([&]()
	{
		FAngelscriptDebugMessageEnvelope Env;
		UEStep = 1;
		if (!Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 3.0)) return;
		UEStep = 2;
		if (!RequestVariablesSync(Client, TEXT("0:%local%"), Locals)) return;
		UEStep = 3;
		if (!RequestVariablesSync(Client, TEXT("0:Arr"), ArrMembers)) return;
		UEStep = 4;
		if (!RequestVariablesSync(Client, TEXT("0:Map"), MapMembers)) return;
		UEStep = 5;
		if (!RequestVariablesSync(Client, TEXT("0:SetVals"), SetMembers)) return;
		UEStep = 6;
		if (!RequestVariablesSync(Client, TEXT("0:Obj"), ObjMembers)) return;
		UEStep = 7;
		if (!RequestEvaluateSync(Client, TEXT("Obj.ObjValue"), EvalObjVal, 0)) return;
		UEStep = 8;

		Client.SendEmpty(EDebugMessageType::Continue);
		if (!Client.WaitForMessageType(EDebugMessageType::HasContinued, Env, 3.0)) return;
		bDone = true;
	});

	int32 ReturnValue = 0;
	{
		FAngelscriptEngineScope Scope(Runtime);
		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		asIScriptContext* Ctx = ScriptEngine->RequestContext();
		ON_SCOPE_EXIT { if (Ctx != nullptr) ScriptEngine->ReturnContext(Ctx); };
		if (Ctx != nullptr && Ctx->Prepare(InspectFn) >= 0)
		{
			Ctx->SetArgAddress(0, Instance.Get());
			if (Ctx->Execute() == asEXECUTION_FINISHED)
			{
				ReturnValue = static_cast<int32>(Ctx->GetReturnDWord());
			}
		}
	}
	if (ClientThread.joinable())
	{
		ClientThread.join();
	}

	INFO("UEStep=" << UEStep << " BpLine=" << BpLine);
	CHECK(ReturnValue == 81);
	REQUIRE(bDone);

	Instance.Reset();
	CollectGarbage(RF_NoFlags, true);

	const FAngelscriptVariable* VarGreeting = FindVar(Locals, TEXT("Greeting"));
	const FAngelscriptVariable* VarArr = FindVar(Locals, TEXT("Arr"));
	const FAngelscriptVariable* VarMap = FindVar(Locals, TEXT("Map"));
	const FAngelscriptVariable* VarSet = FindVar(Locals, TEXT("SetVals"));
	const FAngelscriptVariable* VarObj = FindVar(Locals, TEXT("Obj"));

	REQUIRE(VarGreeting != nullptr);
	CHECK(VarGreeting->Value.Contains(TEXT("HelloDbg")));

	REQUIRE(VarArr != nullptr);
	CHECK(VarArr->bHasMembers);
	CHECK(ArrMembers.Variables.Num() >= 2);

	REQUIRE(VarMap != nullptr);
	CHECK(VarMap->bHasMembers);
	CHECK(MapMembers.Variables.Num() >= 1);

	REQUIRE(VarSet != nullptr);
	CHECK(VarSet->bHasMembers);
	CHECK(SetMembers.Variables.Num() >= 1);

	REQUIRE(VarObj != nullptr);
	CHECK(VarObj->bHasMembers);
	CHECK(ObjMembers.Variables.Num() >= 1);
	CHECK(EvalObjVal.Value == TEXT("77"));
}

#endif // WITH_AS_DEBUGSERVER && WITH_ANGELSCRIPT_TESTS
