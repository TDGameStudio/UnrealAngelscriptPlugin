#include "DebuggerTestClientHelper.h"

#include "catch2/catch_test_macros.hpp"

#if WITH_AS_DEBUGSERVER

using namespace AngelscriptBindTest;
using namespace AngelscriptDebuggerTest;

namespace
{
	bool RequestStackFrames(FLoopbackDapClient& Client, TArray<TSharedPtr<FJsonObject>>& OutFrames)
	{
		OutFrames.Reset();
		TSharedRef<FJsonObject> Args = MakeShared<FJsonObject>();
		Args->SetNumberField(TEXT("threadId"), 1);
		TSharedPtr<FJsonObject> Resp;
		if (!Client.SendAndExpectSuccess(TEXT("stackTrace"), Args, Resp, 3.0))
		{
			return false;
		}
		const auto& Arr = Resp->GetObjectField(TEXT("body"))->GetArrayField(TEXT("stackFrames"));
		for (const TSharedPtr<FJsonValue>& Val : Arr)
		{
			OutFrames.Add(Val->AsObject());
		}
		return true;
	}
}

TEST_CASE("Angelscript.Debugger.StepOverStepInStepOutAndStackTrace", "[Debugger][Stepping]")
{
	FDiskScriptRuntimeFixture Fixture;
	const FString Code = TEXT(
		"int Inner(int V)\n"
		"{\n"
		"    int Doubled = V * 2;\n"
		"    return Doubled + 1;\n"
		"}\n"
		"\n"
		"int Outer()\n"
		"{\n"
		"    int A = 10;\n"
		"    int B = 20;\n"
		"    int C = Inner(A + B);\n"
		"    return C;\n"
		"}\n"
	);
	REQUIRE(Fixture.Write(TEXT("StepTest.as"), Code));
	REQUIRE(Fixture.StartWithDebugServer(AllocTestDebugPort()));

	asIScriptFunction* Fn = FindScriptFunction(Fixture.Runtime, "Outer");
	REQUIRE(Fn != nullptr);

	FLoopbackDapClient Client;
	REQUIRE(Client.Connect(Fixture.Runtime.DebugServer->GetListeningPort(), Fixture.Runtime.DebugServer));
	REQUIRE(Client.InitializeAndAttach(Fixture.Runtime.DebugServer));

	const FString ScriptPath = Fixture.FullPath(TEXT("StepTest.as"));
	TSharedPtr<FJsonObject> BpResp;
	REQUIRE(Client.SetBreakpoints(ScriptPath, { { 9, TEXT(""), TEXT("") } }, BpResp, Fixture.Runtime.DebugServer));

	int32 LineAtBp = -1;
	int32 LineAfterNext1 = -1;
	int32 LineAfterNext2 = -1;
	FString FuncAfterStepIn;
	int32 DepthAfterStepIn = 0;
	FString FuncAfterStepOut;

	const FScriptRunResult RunRes = ExecuteFunctionWithClientThread(Fixture.Runtime, Fn, [&]()
	{
		TSharedPtr<FJsonObject> Evt;
		TSharedPtr<FJsonObject> Resp;
		TArray<TSharedPtr<FJsonObject>> Frames;

		if (!Client.WaitForEvent(TEXT("stopped"), Evt, 3.0)) return;
		if (RequestStackFrames(Client, Frames) && Frames.Num() > 0)
		{
			LineAtBp = Frames[0]->GetIntegerField(TEXT("line"));
		}

		Client.SendAndExpectSuccess(TEXT("next"), nullptr, Resp, 3.0);
		if (!Client.WaitForEvent(TEXT("continued"), Evt, 3.0)) return;
		if (!Client.WaitForEvent(TEXT("stopped"), Evt, 3.0)) return;
		if (RequestStackFrames(Client, Frames) && Frames.Num() > 0)
		{
			LineAfterNext1 = Frames[0]->GetIntegerField(TEXT("line"));
		}

		Client.SendAndExpectSuccess(TEXT("next"), nullptr, Resp, 3.0);
		if (!Client.WaitForEvent(TEXT("continued"), Evt, 3.0)) return;
		if (!Client.WaitForEvent(TEXT("stopped"), Evt, 3.0)) return;
		if (RequestStackFrames(Client, Frames) && Frames.Num() > 0)
		{
			LineAfterNext2 = Frames[0]->GetIntegerField(TEXT("line"));
		}

		Client.SendAndExpectSuccess(TEXT("stepIn"), nullptr, Resp, 3.0);
		if (!Client.WaitForEvent(TEXT("continued"), Evt, 3.0)) return;
		if (!Client.WaitForEvent(TEXT("stopped"), Evt, 3.0)) return;
		if (RequestStackFrames(Client, Frames) && Frames.Num() > 0)
		{
			FuncAfterStepIn = Frames[0]->GetStringField(TEXT("name"));
			DepthAfterStepIn = Frames.Num();
		}

		Client.SendAndExpectSuccess(TEXT("stepOut"), nullptr, Resp, 3.0);
		if (!Client.WaitForEvent(TEXT("continued"), Evt, 3.0)) return;
		if (!Client.WaitForEvent(TEXT("stopped"), Evt, 3.0)) return;
		if (RequestStackFrames(Client, Frames) && Frames.Num() > 0)
		{
			FuncAfterStepOut = Frames[0]->GetStringField(TEXT("name"));
		}

		Client.SendAndExpectSuccess(TEXT("continue"), nullptr, Resp, 3.0);
	});

	REQUIRE(RunRes.ExecStatus == asEXECUTION_FINISHED);
	REQUIRE(RunRes.ReturnInt == 61);
	REQUIRE(LineAtBp == 9);
	REQUIRE(LineAfterNext1 == 10);
	REQUIRE(LineAfterNext2 == 11);
	REQUIRE(FuncAfterStepIn == TEXT("Inner"));
	REQUIRE(DepthAfterStepIn >= 2);
	REQUIRE(FuncAfterStepOut == TEXT("Outer"));
}

TEST_CASE("Angelscript.Debugger.ScopesVariablesAndEvaluate", "[Debugger][Inspect]")
{
	FDiskScriptRuntimeFixture Fixture;
	const FString Code = TEXT(
		"int GModuleCounter = 7;\n"
		"struct FInspectPair\n"
		"{\n"
		"    int First = 11;\n"
		"    int Second = 22;\n"
		"}\n"
		"int RunInspect()\n"
		"{\n"
		"    int LocalVal = 42;\n"
		"    FInspectPair Pair;\n"
		"    Pair.First = 100;\n"
		"    int Result = LocalVal + Pair.First + GModuleCounter;\n"
		"    return Result;\n"
		"}\n"
	);
	REQUIRE(Fixture.Write(TEXT("InspectTest.as"), Code));
	REQUIRE(Fixture.StartWithDebugServer(AllocTestDebugPort()));

	asIScriptFunction* Fn = FindScriptFunction(Fixture.Runtime, "RunInspect");
	REQUIRE(Fn != nullptr);

	FLoopbackDapClient Client;
	REQUIRE(Client.Connect(Fixture.Runtime.DebugServer->GetListeningPort(), Fixture.Runtime.DebugServer));
	REQUIRE(Client.InitializeAndAttach(Fixture.Runtime.DebugServer));

	const FString ScriptPath = Fixture.FullPath(TEXT("InspectTest.as"));
	TSharedPtr<FJsonObject> BpResp;
	REQUIRE(Client.SetBreakpoints(ScriptPath, { { 12, TEXT(""), TEXT("") } }, BpResp, Fixture.Runtime.DebugServer));

	FString LocalValFromVars;
	FString PairFirstFromExpandedVars;
	FString GlobalFromVars;
	FString EvalLocalVal;
	FString EvalPairFirst;
	bool bInvalidEvalFailed = false;

	const FScriptRunResult RunRes = ExecuteFunctionWithClientThread(Fixture.Runtime, Fn, [&]()
	{
		TSharedPtr<FJsonObject> Evt;
		if (!Client.WaitForEvent(TEXT("stopped"), Evt, 3.0)) return;

		TSharedRef<FJsonObject> ScopesArgs = MakeShared<FJsonObject>();
		ScopesArgs->SetNumberField(TEXT("frameId"), 0);
		TSharedPtr<FJsonObject> ScopesResp;
		if (Client.SendAndExpectSuccess(TEXT("scopes"), ScopesArgs, ScopesResp, 3.0))
		{
			const auto& ScopesArr = ScopesResp->GetObjectField(TEXT("body"))->GetArrayField(TEXT("scopes"));
			int32 LocalsRef = 0;
			int32 GlobalsRef = 0;
			for (const TSharedPtr<FJsonValue>& Val : ScopesArr)
			{
				const TSharedPtr<FJsonObject> Obj = Val->AsObject();
				const FString ScopeName = Obj->GetStringField(TEXT("name"));
				if (ScopeName == TEXT("Locals")) LocalsRef = Obj->GetIntegerField(TEXT("variablesReference"));
				else if (ScopeName == TEXT("Module Globals")) GlobalsRef = Obj->GetIntegerField(TEXT("variablesReference"));
			}

			if (LocalsRef > 0)
			{
				TSharedRef<FJsonObject> VarArgs = MakeShared<FJsonObject>();
				VarArgs->SetNumberField(TEXT("variablesReference"), LocalsRef);
				TSharedPtr<FJsonObject> VarResp;
				if (Client.SendAndExpectSuccess(TEXT("variables"), VarArgs, VarResp, 3.0))
				{
					int32 PairRef = 0;
					for (const TSharedPtr<FJsonValue>& V : VarResp->GetObjectField(TEXT("body"))->GetArrayField(TEXT("variables")))
					{
						const TSharedPtr<FJsonObject> VarObj = V->AsObject();
						const FString VarName = VarObj->GetStringField(TEXT("name"));
						if (VarName == TEXT("LocalVal"))
						{
							LocalValFromVars = VarObj->GetStringField(TEXT("value"));
						}
						else if (VarName == TEXT("Pair"))
						{
							PairRef = VarObj->GetIntegerField(TEXT("variablesReference"));
						}
					}

					if (PairRef > 0)
					{
						TSharedRef<FJsonObject> PairVarArgs = MakeShared<FJsonObject>();
						PairVarArgs->SetNumberField(TEXT("variablesReference"), PairRef);
						TSharedPtr<FJsonObject> PairVarResp;
						if (Client.SendAndExpectSuccess(TEXT("variables"), PairVarArgs, PairVarResp, 3.0))
						{
							for (const TSharedPtr<FJsonValue>& V : PairVarResp->GetObjectField(TEXT("body"))->GetArrayField(TEXT("variables")))
							{
								const TSharedPtr<FJsonObject> MemberObj = V->AsObject();
								if (MemberObj->GetStringField(TEXT("name")) == TEXT("First"))
								{
									PairFirstFromExpandedVars = MemberObj->GetStringField(TEXT("value"));
								}
							}
						}
					}
				}
			}

			if (GlobalsRef > 0)
			{
				TSharedRef<FJsonObject> GlobArgs = MakeShared<FJsonObject>();
				GlobArgs->SetNumberField(TEXT("variablesReference"), GlobalsRef);
				TSharedPtr<FJsonObject> GlobResp;
				if (Client.SendAndExpectSuccess(TEXT("variables"), GlobArgs, GlobResp, 3.0))
				{
					for (const TSharedPtr<FJsonValue>& V : GlobResp->GetObjectField(TEXT("body"))->GetArrayField(TEXT("variables")))
					{
						const TSharedPtr<FJsonObject> VarObj = V->AsObject();
						if (VarObj->GetStringField(TEXT("name")) == TEXT("GModuleCounter"))
						{
							GlobalFromVars = VarObj->GetStringField(TEXT("value"));
						}
					}
				}
			}
		}

		{
			TSharedRef<FJsonObject> EvalArgs = MakeShared<FJsonObject>();
			EvalArgs->SetStringField(TEXT("expression"), TEXT("LocalVal"));
			EvalArgs->SetNumberField(TEXT("frameId"), 0);
			TSharedPtr<FJsonObject> EvalResp;
			if (Client.SendAndExpectSuccess(TEXT("evaluate"), EvalArgs, EvalResp, 3.0))
			{
				EvalLocalVal = EvalResp->GetObjectField(TEXT("body"))->GetStringField(TEXT("result"));
			}
		}
		{
			TSharedRef<FJsonObject> EvalArgs = MakeShared<FJsonObject>();
			EvalArgs->SetStringField(TEXT("expression"), TEXT("Pair.First"));
			EvalArgs->SetNumberField(TEXT("frameId"), 0);
			TSharedPtr<FJsonObject> EvalResp;
			if (Client.SendAndExpectSuccess(TEXT("evaluate"), EvalArgs, EvalResp, 3.0))
			{
				EvalPairFirst = EvalResp->GetObjectField(TEXT("body"))->GetStringField(TEXT("result"));
			}
		}
		{
			TSharedRef<FJsonObject> EvalArgs = MakeShared<FJsonObject>();
			EvalArgs->SetStringField(TEXT("expression"), TEXT("NonExistentSymbolXYZ"));
			EvalArgs->SetNumberField(TEXT("frameId"), 0);
			const int32 Seq = Client.SendRequest(TEXT("evaluate"), EvalArgs);
			TSharedPtr<FJsonObject> EvalResp;
			if (Seq > 0 && Client.WaitForResponse(Seq, EvalResp, 3.0))
			{
				bInvalidEvalFailed = !EvalResp->GetBoolField(TEXT("success"));
			}
		}

		TSharedPtr<FJsonObject> ContResp;
		Client.SendAndExpectSuccess(TEXT("continue"), nullptr, ContResp, 3.0);
	});

	REQUIRE(RunRes.ExecStatus == asEXECUTION_FINISHED);
	REQUIRE(RunRes.ReturnInt == 149);
	REQUIRE(LocalValFromVars == TEXT("42"));
	REQUIRE(PairFirstFromExpandedVars == TEXT("100"));
	REQUIRE(GlobalFromVars == TEXT("7"));
	REQUIRE(EvalLocalVal == TEXT("42"));
	REQUIRE(EvalPairFirst == TEXT("100"));
	REQUIRE(bInvalidEvalFailed);
}

TEST_CASE("Angelscript.Debugger.HotReloadReapplyBreakpoints", "[Debugger][HotReload]")
{
	FDiskScriptRuntimeFixture Fixture;
	const FString Code = TEXT(
		"int RunReloaded()\n"
		"{\n"
		"    int X = 5;\n"
		"    return X + 1;\n"
		"}\n"
	);
	REQUIRE(Fixture.Write(TEXT("ReloadBpTest.as"), Code));
	REQUIRE(Fixture.StartWithDebugServer(AllocTestDebugPort()));

	asIScriptFunction* Fn = FindScriptFunction(Fixture.Runtime, "RunReloaded");
	REQUIRE(Fn != nullptr);

	FLoopbackDapClient Client;
	REQUIRE(Client.Connect(Fixture.Runtime.DebugServer->GetListeningPort(), Fixture.Runtime.DebugServer));
	REQUIRE(Client.InitializeAndAttach(Fixture.Runtime.DebugServer));

	const FString ScriptPath = Fixture.FullPath(TEXT("ReloadBpTest.as"));
	TSharedPtr<FJsonObject> BpResp;
	REQUIRE(Client.SetBreakpoints(ScriptPath, { { 3, TEXT(""), TEXT("") } }, BpResp, Fixture.Runtime.DebugServer));
	REQUIRE(Fixture.Runtime.DebugServer->BreakpointCount == 1);

	Fixture.Runtime.DebugServer->ReapplyBreakpoints();

	bool bHitAfterReapply = false;
	const FScriptRunResult RunRes = ExecuteFunctionWithClientThread(Fixture.Runtime, Fn, [&]()
	{
		TSharedPtr<FJsonObject> Evt;
		if (Client.WaitForEvent(TEXT("stopped"), Evt, 3.0))
		{
			bHitAfterReapply = Evt->GetObjectField(TEXT("body"))->GetStringField(TEXT("reason")) == TEXT("breakpoint");
			TSharedPtr<FJsonObject> ContResp;
			Client.SendAndExpectSuccess(TEXT("continue"), nullptr, ContResp, 3.0);
		}
	});

	REQUIRE(RunRes.ExecStatus == asEXECUTION_FINISHED);
	REQUIRE(RunRes.ReturnInt == 6);
	REQUIRE(bHitAfterReapply);
}

TEST_CASE("Angelscript.Debugger.StepOverHitsBreakpointInCallee", "[Debugger][Stepping]")
{
	FDiskScriptRuntimeFixture Fixture;
	const FString Code = TEXT(
		"int Callee(int V)\n"
		"{\n"
		"    int X = V + 10;\n"
		"    return X;\n"
		"}\n"
		"int Caller()\n"
		"{\n"
		"    int R = Callee(5);\n"
		"    return R;\n"
		"}\n"
	);
	REQUIRE(Fixture.Write(TEXT("StepCalleeBp.as"), Code));
	REQUIRE(Fixture.StartWithDebugServer(AllocTestDebugPort()));

	asIScriptFunction* Fn = FindScriptFunction(Fixture.Runtime, "Caller");
	REQUIRE(Fn != nullptr);

	FLoopbackDapClient Client;
	REQUIRE(Client.Connect(Fixture.Runtime.DebugServer->GetListeningPort(), Fixture.Runtime.DebugServer));
	REQUIRE(Client.InitializeAndAttach(Fixture.Runtime.DebugServer));

	// Breakpoints on line 8 (Caller) and line 3 (inside Callee).
	const FString ScriptPath = Fixture.FullPath(TEXT("StepCalleeBp.as"));
	TSharedPtr<FJsonObject> BpResp;
	REQUIRE(Client.SetBreakpoints(ScriptPath, { { 8, TEXT(""), TEXT("") }, { 3, TEXT(""), TEXT("") } }, BpResp, Fixture.Runtime.DebugServer));

	FString FuncHitDuringStepOver;
	FString ReasonDuringStepOver;
	const FScriptRunResult RunRes = ExecuteFunctionWithClientThread(Fixture.Runtime, Fn, [&]()
	{
		TSharedPtr<FJsonObject> Evt;
		TSharedPtr<FJsonObject> Resp;
		TArray<TSharedPtr<FJsonObject>> Frames;

		// 1. Hit breakpoint in Caller at line 8.
		if (!Client.WaitForEvent(TEXT("stopped"), Evt, 3.0)) return;

		// 2. Issue StepOver (`next`) across Callee(5): must STILL hit breakpoint inside Callee!
		Client.SendAndExpectSuccess(TEXT("next"), nullptr, Resp, 3.0);
		if (!Client.WaitForEvent(TEXT("continued"), Evt, 3.0)) return;
		if (!Client.WaitForEvent(TEXT("stopped"), Evt, 3.0)) return;
		ReasonDuringStepOver = Evt->GetObjectField(TEXT("body"))->GetStringField(TEXT("reason"));
		if (RequestStackFrames(Client, Frames) && Frames.Num() > 0)
		{
			FuncHitDuringStepOver = Frames[0]->GetStringField(TEXT("name"));
		}

		Client.SendAndExpectSuccess(TEXT("continue"), nullptr, Resp, 3.0);
	});

	REQUIRE(RunRes.ExecStatus == asEXECUTION_FINISHED);
	REQUIRE(RunRes.ReturnInt == 15);
	REQUIRE(ReasonDuringStepOver == TEXT("breakpoint"));
	REQUIRE(FuncHitDuringStepOver == TEXT("Callee"));
}

#endif // WITH_AS_DEBUGSERVER
