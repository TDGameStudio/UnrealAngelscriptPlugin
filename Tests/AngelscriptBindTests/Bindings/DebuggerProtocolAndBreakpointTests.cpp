#include "DebuggerTestClientHelper.h"

#include "catch2/catch_test_macros.hpp"

#if WITH_AS_DEBUGSERVER

using namespace AngelscriptBindTest;
using namespace AngelscriptDebuggerTest;

TEST_CASE("Angelscript.Debugger.DapFramingRoundTripAndPartialChunking", "[Debugger][Protocol]")
{
	const FString Payload1 = TEXT("{\"seq\":1,\"type\":\"request\",\"command\":\"initialize\",\"msg\":\"你好世界\"}");
	const FString Payload2 = TEXT("{\"seq\":2,\"type\":\"event\",\"event\":\"initialized\"}");

	TArray<uint8> Frame1;
	TArray<uint8> Frame2;
	REQUIRE(SerializeDapFrame(Payload1, Frame1));
	REQUIRE(SerializeDapFrame(Payload2, Frame2));

	TArray<uint8> Combined = Frame1;
	Combined.Append(Frame2);

	TArray<uint8> Partial;
	FString Parsed;
	bool bHasFrame = false;
	FString Error;

	for (int32 i = 0; i < Frame1.Num() - 1; ++i)
	{
		Partial.Add(Combined[i]);
		REQUIRE(TryParseDapFrame(Partial, Parsed, bHasFrame, &Error));
		REQUIRE_FALSE(bHasFrame);
	}

	for (int32 i = Frame1.Num() - 1; i < Combined.Num(); ++i)
	{
		Partial.Add(Combined[i]);
	}

	REQUIRE(TryParseDapFrame(Partial, Parsed, bHasFrame, &Error));
	REQUIRE(bHasFrame);
	REQUIRE(Parsed == Payload1);

	REQUIRE(TryParseDapFrame(Partial, Parsed, bHasFrame, &Error));
	REQUIRE(bHasFrame);
	REQUIRE(Parsed == Payload2);
	REQUIRE(Partial.Num() == 0);

	TArray<uint8> BadHeader;
	const char* BadText = "Content-Length: -5\r\n\r\n{}";
	BadHeader.Append(reinterpret_cast<const uint8*>(BadText), static_cast<int32>(FCStringAnsi::Strlen(BadText)));
	REQUIRE_FALSE(TryParseDapFrame(BadHeader, Parsed, bHasFrame, &Error));
	REQUIRE_FALSE(Error.IsEmpty());
}

TEST_CASE("Angelscript.Debugger.DapHandshakeAndCapabilities", "[Debugger][Protocol]")
{
	FDiskScriptRuntimeFixture Fixture;
	REQUIRE(Fixture.Write(TEXT("ProtoSmoke.as"), TEXT("int ProtoAdd(int A, int B)\n{\n    return A + B;\n}\n")));
	REQUIRE(Fixture.StartWithDebugServer(AllocTestDebugPort()));

	FLoopbackDapClient Client;
	REQUIRE(Client.Connect(Fixture.Runtime.DebugServer->GetListeningPort(), Fixture.Runtime.DebugServer));

	TSharedPtr<FJsonObject> InitResp;
	REQUIRE(Client.SendAndExpectSuccess(TEXT("initialize"), nullptr, InitResp, 3.0, Fixture.Runtime.DebugServer));
	const TSharedPtr<FJsonObject>* BodyPtr = nullptr;
	REQUIRE(InitResp->TryGetObjectField(TEXT("body"), BodyPtr));
	REQUIRE(BodyPtr != nullptr);
	REQUIRE((*BodyPtr)->GetBoolField(TEXT("supportsConfigurationDoneRequest")));
	REQUIRE((*BodyPtr)->GetBoolField(TEXT("supportsConditionalBreakpoints")));
	REQUIRE((*BodyPtr)->GetBoolField(TEXT("supportsLogPoints")));
	REQUIRE((*BodyPtr)->GetBoolField(TEXT("supportsDataBreakpoints")));
	REQUIRE((*BodyPtr)->GetBoolField(TEXT("supportsEvaluateForHovers")));

	TSharedPtr<FJsonObject> AttachResp;
	REQUIRE(Client.SendAndExpectSuccess(TEXT("attach"), nullptr, AttachResp, 3.0, Fixture.Runtime.DebugServer));
	REQUIRE(Fixture.Runtime.DebugServer->bIsDebugging);

	TSharedPtr<FJsonObject> InitEvt;
	REQUIRE(Client.WaitForEvent(TEXT("initialized"), InitEvt, 3.0, Fixture.Runtime.DebugServer));

	TSharedPtr<FJsonObject> ConfigResp;
	REQUIRE(Client.SendAndExpectSuccess(TEXT("configurationDone"), nullptr, ConfigResp, 3.0, Fixture.Runtime.DebugServer));
	REQUIRE(Fixture.Runtime.DebugServer->HasConfiguredClient());

	TSharedPtr<FJsonObject> ThreadsResp;
	REQUIRE(Client.SendAndExpectSuccess(TEXT("threads"), nullptr, ThreadsResp, 3.0, Fixture.Runtime.DebugServer));
	const TSharedPtr<FJsonObject>* ThreadsBody = nullptr;
	REQUIRE(ThreadsResp->TryGetObjectField(TEXT("body"), ThreadsBody));
	const TArray<TSharedPtr<FJsonValue>>* ThreadsArr = nullptr;
	REQUIRE((*ThreadsBody)->TryGetArrayField(TEXT("threads"), ThreadsArr));
	REQUIRE(ThreadsArr->Num() == 1);
	REQUIRE((*ThreadsArr)[0]->AsObject()->GetIntegerField(TEXT("id")) == 1);

	TSharedPtr<FJsonObject> DisconnectResp;
	REQUIRE(Client.SendAndExpectSuccess(TEXT("disconnect"), nullptr, DisconnectResp, 3.0, Fixture.Runtime.DebugServer));
	FLoopbackDapClient::PumpServerUntil(Fixture.Runtime.DebugServer, [&]()
	{
		return !Fixture.Runtime.DebugServer->bIsDebugging;
	});
	REQUIRE_FALSE(Fixture.Runtime.DebugServer->bIsDebugging);
}

TEST_CASE("Angelscript.Debugger.ConditionalBreakpoint", "[Debugger][Breakpoint]")
{
	FDiskScriptRuntimeFixture Fixture;
	const FString Code = TEXT(
		"int RunLoop()\n"
		"{\n"
		"    int Acc = 0;\n"
		"    for (int i = 1; i <= 5; ++i)\n"
		"    {\n"
		"        Acc += i;\n"
		"        int Dummy = Acc;\n"
		"    }\n"
		"    return Acc;\n"
		"}\n"
	);
	REQUIRE(Fixture.Write(TEXT("CondBpTest.as"), Code));
	REQUIRE(Fixture.StartWithDebugServer(AllocTestDebugPort()));

	asIScriptFunction* Fn = FindScriptFunction(Fixture.Runtime, "RunLoop");
	REQUIRE(Fn != nullptr);

	FLoopbackDapClient Client;
	REQUIRE(Client.Connect(Fixture.Runtime.DebugServer->GetListeningPort(), Fixture.Runtime.DebugServer));
	REQUIRE(Client.InitializeAndAttach(Fixture.Runtime.DebugServer));

	const FString ScriptPath = Fixture.FullPath(TEXT("CondBpTest.as"));
	TSharedPtr<FJsonObject> BpResp;
	REQUIRE(Client.SetBreakpoints(ScriptPath, { { 7, TEXT("Acc == 6"), TEXT("") } }, BpResp, Fixture.Runtime.DebugServer));
	REQUIRE(Fixture.Runtime.DebugServer->BreakpointCount == 1);

	std::atomic<int32> StopCount{ 0 };
	FString ObservedAcc;
	FString ObservedReason;

	const FScriptRunResult RunRes = ExecuteFunctionWithClientThread(Fixture.Runtime, Fn, [&]()
	{
		TSharedPtr<FJsonObject> StoppedEvt;
		if (!Client.WaitForEvent(TEXT("stopped"), StoppedEvt, 3.0))
		{
			return;
		}
		StopCount.fetch_add(1);
		ObservedReason = StoppedEvt->GetObjectField(TEXT("body"))->GetStringField(TEXT("reason"));

		TSharedRef<FJsonObject> EvalArgs = MakeShared<FJsonObject>();
		EvalArgs->SetStringField(TEXT("expression"), TEXT("Acc"));
		EvalArgs->SetNumberField(TEXT("frameId"), 0);
		TSharedPtr<FJsonObject> EvalResp;
		if (Client.SendAndExpectSuccess(TEXT("evaluate"), EvalArgs, EvalResp, 3.0))
		{
			ObservedAcc = EvalResp->GetObjectField(TEXT("body"))->GetStringField(TEXT("result"));
		}

		TSharedPtr<FJsonObject> ContResp;
		Client.SendAndExpectSuccess(TEXT("continue"), nullptr, ContResp, 3.0);
		TSharedPtr<FJsonObject> ContEvt;
		Client.WaitForEvent(TEXT("continued"), ContEvt, 3.0);
	});

	REQUIRE(RunRes.ExecStatus == asEXECUTION_FINISHED);
	REQUIRE(RunRes.ReturnInt == 15);
	REQUIRE(StopCount.load() == 1);
	REQUIRE(ObservedReason == TEXT("breakpoint"));
	REQUIRE(ObservedAcc == TEXT("6"));
}

TEST_CASE("Angelscript.Debugger.NonBlockingLogpoint", "[Debugger][Logpoint]")
{
	FDiskScriptRuntimeFixture Fixture;
	const FString Code = TEXT(
		"int RunLogpoint()\n"
		"{\n"
		"    int Sum = 0;\n"
		"    for (int i = 1; i <= 3; ++i)\n"
		"    {\n"
		"        Sum += i;\n"
		"        int Marker = Sum;\n"
		"    }\n"
		"    return Sum;\n"
		"}\n"
	);
	REQUIRE(Fixture.Write(TEXT("LogpointTest.as"), Code));
	REQUIRE(Fixture.StartWithDebugServer(AllocTestDebugPort()));

	asIScriptFunction* Fn = FindScriptFunction(Fixture.Runtime, "RunLogpoint");
	REQUIRE(Fn != nullptr);

	FLoopbackDapClient Client;
	REQUIRE(Client.Connect(Fixture.Runtime.DebugServer->GetListeningPort(), Fixture.Runtime.DebugServer));
	REQUIRE(Client.InitializeAndAttach(Fixture.Runtime.DebugServer));

	const FString ScriptPath = Fixture.FullPath(TEXT("LogpointTest.as"));
	TSharedPtr<FJsonObject> BpResp;
	REQUIRE(Client.SetBreakpoints(ScriptPath, { { 7, TEXT(""), TEXT("iter={i}, sum={Sum}") } }, BpResp, Fixture.Runtime.DebugServer));

	TArray<FString> Outputs;
	const FScriptRunResult RunRes = ExecuteFunctionWithClientThread(Fixture.Runtime, Fn, [&]()
	{
		for (int32 k = 0; k < 3; ++k)
		{
			TSharedPtr<FJsonObject> OutEvt;
			if (!Client.WaitForEvent(TEXT("output"), OutEvt, 3.0))
			{
				break;
			}
			Outputs.Add(OutEvt->GetObjectField(TEXT("body"))->GetStringField(TEXT("output")).TrimEnd());
		}
	});

	REQUIRE(RunRes.ExecStatus == asEXECUTION_FINISHED);
	REQUIRE(RunRes.ReturnInt == 6);
	REQUIRE(Outputs.Num() == 3);
	REQUIRE(Outputs[0] == TEXT("iter=1, sum=1"));
	REQUIRE(Outputs[1] == TEXT("iter=2, sum=3"));
	REQUIRE(Outputs[2] == TEXT("iter=3, sum=6"));
}

TEST_CASE("Angelscript.Debugger.ExceptionBreakpointsFilterToggle", "[Debugger][Exception]")
{
	FDiskScriptRuntimeFixture Fixture;
	const FString Code = TEXT(
		"int TriggerDivZero()\n"
		"{\n"
		"    int A = 10;\n"
		"    int B = 0;\n"
		"    return A / B;\n"
		"}\n"
	);
	REQUIRE(Fixture.Write(TEXT("ExceptionBpTest.as"), Code));
	REQUIRE(Fixture.StartWithDebugServer(AllocTestDebugPort()));

	asIScriptFunction* Fn = FindScriptFunction(Fixture.Runtime, "TriggerDivZero");
	REQUIRE(Fn != nullptr);

	FLoopbackDapClient Client;
	REQUIRE(Client.Connect(Fixture.Runtime.DebugServer->GetListeningPort(), Fixture.Runtime.DebugServer));
	REQUIRE(Client.InitializeAndAttach(Fixture.Runtime.DebugServer));

	TSharedPtr<FJsonObject> ExcResp;
	REQUIRE(Client.SetExceptionBreakpoints({ TEXT("all") }, ExcResp, Fixture.Runtime.DebugServer));

	FString StoppedReason;
	FString ExceptionId;
	FString ExceptionDesc;
	const FScriptRunResult Run1 = ExecuteFunctionWithClientThread(Fixture.Runtime, Fn, [&]()
	{
		TSharedPtr<FJsonObject> StoppedEvt;
		if (Client.WaitForEvent(TEXT("stopped"), StoppedEvt, 3.0))
		{
			StoppedReason = StoppedEvt->GetObjectField(TEXT("body"))->GetStringField(TEXT("reason"));

			TSharedRef<FJsonObject> InfoArgs = MakeShared<FJsonObject>();
			InfoArgs->SetNumberField(TEXT("threadId"), 1);
			TSharedPtr<FJsonObject> InfoResp;
			if (Client.SendAndExpectSuccess(TEXT("exceptionInfo"), InfoArgs, InfoResp, 3.0))
			{
				const auto Body = InfoResp->GetObjectField(TEXT("body"));
				Body->TryGetStringField(TEXT("exceptionId"), ExceptionId);
				Body->TryGetStringField(TEXT("description"), ExceptionDesc);
			}

			TSharedPtr<FJsonObject> ContResp;
			Client.SendAndExpectSuccess(TEXT("continue"), nullptr, ContResp, 3.0);
		}
	});
	REQUIRE(Run1.ExecStatus == asEXECUTION_EXCEPTION);
	REQUIRE(StoppedReason == TEXT("exception"));
	REQUIRE(ExceptionId == TEXT("AngelscriptException"));
	REQUIRE(ExceptionDesc.Contains(TEXT("Divide by zero")));

	REQUIRE(Client.SetExceptionBreakpoints({}, ExcResp, Fixture.Runtime.DebugServer));
	std::atomic<bool> bUnexpectedStop{ false };
	const FScriptRunResult Run2 = ExecuteFunctionWithClientThread(Fixture.Runtime, Fn, [&]()
	{
		TSharedPtr<FJsonObject> StoppedEvt;
		if (Client.WaitForEvent(TEXT("stopped"), StoppedEvt, 0.25))
		{
			bUnexpectedStop.store(true);
			TSharedPtr<FJsonObject> ContResp;
			Client.SendAndExpectSuccess(TEXT("continue"), nullptr, ContResp, 1.0);
		}
	});
	REQUIRE(Run2.ExecStatus == asEXECUTION_EXCEPTION);
	REQUIRE_FALSE(bUnexpectedStop.load());
}

TEST_CASE("Angelscript.Debugger.DataBreakpointInfoAndSetDataBreakpoints", "[Debugger][DataBreakpoint]")
{
	FDiskScriptRuntimeFixture Fixture;
	const FString Code = TEXT(
		"int RunDataBp()\n"
		"{\n"
		"    int Target = 10;\n"
		"    int BeforeWrite = Target;\n"
		"    Target = 99;\n"
		"    return Target + BeforeWrite;\n"
		"}\n"
	);
	REQUIRE(Fixture.Write(TEXT("DataBpTest.as"), Code));
	REQUIRE(Fixture.StartWithDebugServer(AllocTestDebugPort()));

	asIScriptFunction* Fn = FindScriptFunction(Fixture.Runtime, "RunDataBp");
	REQUIRE(Fn != nullptr);

	FLoopbackDapClient Client;
	REQUIRE(Client.Connect(Fixture.Runtime.DebugServer->GetListeningPort(), Fixture.Runtime.DebugServer));
	REQUIRE(Client.InitializeAndAttach(Fixture.Runtime.DebugServer));

	const FString ScriptPath = Fixture.FullPath(TEXT("DataBpTest.as"));
	TSharedPtr<FJsonObject> BpResp;
	REQUIRE(Client.SetBreakpoints(ScriptPath, { { 4, TEXT(""), TEXT("") } }, BpResp, Fixture.Runtime.DebugServer));

	FString DataId;
	bool bSetDataBpVerified = false;
	FString DataBpStoppedReason;
	bool bClearedDataBpOk = false;

	const FScriptRunResult RunRes = ExecuteFunctionWithClientThread(Fixture.Runtime, Fn, [&]()
	{
		TSharedPtr<FJsonObject> StoppedEvt;
		if (!Client.WaitForEvent(TEXT("stopped"), StoppedEvt, 3.0))
		{
			return;
		}

		TSharedRef<FJsonObject> ScopesArgs = MakeShared<FJsonObject>();
		ScopesArgs->SetNumberField(TEXT("frameId"), 0);
		TSharedPtr<FJsonObject> ScopesResp;
		if (Client.SendAndExpectSuccess(TEXT("scopes"), ScopesArgs, ScopesResp, 3.0))
		{
			const auto& ScopesArr = ScopesResp->GetObjectField(TEXT("body"))->GetArrayField(TEXT("scopes"));
			if (ScopesArr.Num() > 0)
			{
				const int32 LocalsRef = ScopesArr[0]->AsObject()->GetIntegerField(TEXT("variablesReference"));
				TSharedRef<FJsonObject> InfoArgs = MakeShared<FJsonObject>();
				InfoArgs->SetNumberField(TEXT("variablesReference"), LocalsRef);
				InfoArgs->SetStringField(TEXT("name"), TEXT("Target"));
				TSharedPtr<FJsonObject> InfoResp;
				if (Client.SendAndExpectSuccess(TEXT("dataBreakpointInfo"), InfoArgs, InfoResp, 3.0))
				{
					InfoResp->GetObjectField(TEXT("body"))->TryGetStringField(TEXT("dataId"), DataId);
				}
			}
		}

		if (!DataId.IsEmpty())
		{
			TSharedRef<FJsonObject> SetDataArgs = MakeShared<FJsonObject>();
			TArray<TSharedPtr<FJsonValue>> BpList;
			TSharedRef<FJsonObject> BpItem = MakeShared<FJsonObject>();
			BpItem->SetStringField(TEXT("dataId"), DataId);
			BpList.Add(MakeShared<FJsonValueObject>(BpItem));
			SetDataArgs->SetArrayField(TEXT("breakpoints"), BpList);

			TSharedPtr<FJsonObject> SetDataResp;
			if (Client.SendAndExpectSuccess(TEXT("setDataBreakpoints"), SetDataArgs, SetDataResp, 3.0))
			{
				const auto& ResBps = SetDataResp->GetObjectField(TEXT("body"))->GetArrayField(TEXT("breakpoints"));
				if (ResBps.Num() == 1)
				{
					bSetDataBpVerified = ResBps[0]->AsObject()->GetBoolField(TEXT("verified"));
				}
			}
		}

		// Continue with DR0 armed so `Target = 99;` triggers the real hardware data breakpoint.
		TSharedPtr<FJsonObject> ContResp;
		Client.SendAndExpectSuccess(TEXT("continue"), nullptr, ContResp, 3.0);
		TSharedPtr<FJsonObject> ContEvt;
		Client.WaitForEvent(TEXT("continued"), ContEvt, 3.0);

		TSharedPtr<FJsonObject> DataStopEvt;
		if (Client.WaitForEvent(TEXT("stopped"), DataStopEvt, 3.0))
		{
			DataStopEvt->GetObjectField(TEXT("body"))->TryGetStringField(TEXT("reason"), DataBpStoppedReason);

			// Disarm data breakpoints and resume cleanly.
			TSharedRef<FJsonObject> ClearArgs = MakeShared<FJsonObject>();
			ClearArgs->SetArrayField(TEXT("breakpoints"), TArray<TSharedPtr<FJsonValue>>());
			TSharedPtr<FJsonObject> ClearResp;
			bClearedDataBpOk = Client.SendAndExpectSuccess(TEXT("setDataBreakpoints"), ClearArgs, ClearResp, 3.0);

			Client.SendAndExpectSuccess(TEXT("continue"), nullptr, ContResp, 3.0);
		}
	});

	REQUIRE(RunRes.ExecStatus == asEXECUTION_FINISHED);
	REQUIRE(RunRes.ReturnInt == 109);
	REQUIRE(DataId.StartsWith(TEXT("addr:0x")));
	REQUIRE(bSetDataBpVerified);
	REQUIRE(DataBpStoppedReason == TEXT("data breakpoint"));
	REQUIRE(bClearedDataBpOk);
	REQUIRE(Fixture.Runtime.DebugServer->DataBreakpoints.Num() == 0);
}

#endif // WITH_AS_DEBUGSERVER
