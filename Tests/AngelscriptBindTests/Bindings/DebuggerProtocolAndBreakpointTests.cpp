#include "Bindings/DebuggerTestClientHelper.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

#if WITH_AS_DEBUGSERVER

namespace DebuggerProtocolAndBreakpointTestsPrivate
{
	using namespace AngelscriptDebuggerTest;

	struct FDiskScriptFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/debugger-e2e/proto-bp") / Id);

		~FDiskScriptFixture()
		{
			IFileManager::Get().DeleteDirectory(*Root, false, true);
		}

		bool Write(const FString& RelativeFileName, const FString& Code) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Code, *(Root / RelativeFileName));
		}

		FString FullPath(const FString& RelativeFileName) const
		{
			return FPaths::ConvertRelativePathToFull(Root / RelativeFileName);
		}

		FAngelscriptEngineStartupRequest MakeRequest(int32 Port) const
		{
			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.SourceRoots.Add(Root);
			Req.ScriptPackageName = TEXT("/Script/AngelscriptDbgProto_") + Id;
			Req.bEnableModuleCache = false;
			Req.DebugServerPort = Port;
			return Req;
		}
	};
}

TEST_CASE("AngelscriptBind.Debugger.TcpHandshakeVersionAndDatabaseRoundTrip", "[Debugger][Protocol]")
{
	using namespace DebuggerProtocolAndBreakpointTestsPrivate;

	FDiskScriptFixture Fixture;
	REQUIRE(Fixture.Write(
		TEXT("ProtoSmoke.as"),
		TEXT(
			"int ProtoAdd(int A, int B)\n"
			"{\n"
			"    return A + B;\n"
			"}\n")));

	const int32 Port = AllocTestDebugPort();
	FAngelscriptEngine Runtime;
	Runtime.Start(Fixture.MakeRequest(Port));
	ON_SCOPE_EXIT { Runtime.Stop(); };

	REQUIRE(Runtime.IsReady());
	REQUIRE(Runtime.DebugServer != nullptr);
	REQUIRE(Runtime.DebugServer->IsListening());
	CHECK(Runtime.DebugServer->GetOwnerEngine() == &Runtime);

	FLoopbackDebugClient Client;
	REQUIRE(Client.Connect(Port, Runtime.DebugServer));

	// StartDebugging -> DebugServerVersion
	REQUIRE(Client.SendStartDebugging(2));
	FAngelscriptDebugMessageEnvelope VersionEnv;
	REQUIRE(Client.WaitForMessageType(EDebugMessageType::DebugServerVersion, VersionEnv, 3.0, Runtime.DebugServer));

	FDebugServerVersionMessage VersionMsg;
	REQUIRE(FLoopbackDebugClient::Deserialize(VersionEnv, VersionMsg));
	CHECK(VersionMsg.DebugServerVersion == DEBUG_SERVER_VERSION);
	CHECK(Runtime.DebugServer->bIsDebugging);

	// RequestDebugDatabase -> DebugDatabaseSettings + DebugDatabase chunks + DebugDatabaseFinished
	REQUIRE(Client.SendEmpty(EDebugMessageType::RequestDebugDatabase));
	bool bSawSettings = false;
	bool bSawDatabaseChunk = false;
	bool bSawFinished = false;
	const double Deadline = FPlatformTime::Seconds() + 5.0;
	while (FPlatformTime::Seconds() < Deadline && !bSawFinished)
	{
		FAngelscriptDebugMessageEnvelope Env;
		if (!Client.ReceiveNext(Env, 1.0, Runtime.DebugServer))
		{
			break;
		}
		if (Env.MessageType == EDebugMessageType::DebugDatabaseSettings)
		{
			bSawSettings = true;
		}
		else if (Env.MessageType == EDebugMessageType::DebugDatabase)
		{
			bSawDatabaseChunk = true;
		}
		else if (Env.MessageType == EDebugMessageType::DebugDatabaseFinished)
		{
			bSawFinished = true;
		}
	}
	CHECK(bSawSettings);
	CHECK(bSawDatabaseChunk);
	CHECK(bSawFinished);

	// StopDebugging clears active debugging state
	REQUIRE(Client.SendStopDebugging());
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return !Runtime.DebugServer->bIsDebugging;
	});
	CHECK_FALSE(Runtime.DebugServer->bIsDebugging);
}

TEST_CASE("AngelscriptBind.Debugger.LineBreakpointHitContinueAndClear", "[Debugger][Breakpoint]")
{
	using namespace DebuggerProtocolAndBreakpointTestsPrivate;

	FDiskScriptFixture Fixture;
	const FString FileName = TEXT("LineBp.as");
	REQUIRE(Fixture.Write(
		FileName,
		TEXT(
			"int ComputeLineBp()\n"
			"{\n"
			"    int X = 10;\n"
			"    int Y = X + 5;\n"
			"    int Z = Y * 2;\n"
			"    return Z;\n"
			"}\n")));

	const int32 Port = AllocTestDebugPort();
	FAngelscriptEngine Runtime;
	Runtime.Start(Fixture.MakeRequest(Port));
	ON_SCOPE_EXIT { Runtime.Stop(); };
	REQUIRE(Runtime.IsReady());
	REQUIRE(Runtime.DebugServer != nullptr);

	FLoopbackDebugClient Client;
	REQUIRE(Client.Connect(Port, Runtime.DebugServer));
	REQUIRE(Client.SendStartDebugging(2));
	FAngelscriptDebugMessageEnvelope VersionEnv;
	REQUIRE(Client.WaitForMessageType(EDebugMessageType::DebugServerVersion, VersionEnv, 3.0, Runtime.DebugServer));

	// Set breakpoint on line 5: "int Z = Y * 2;"
	const FString FullScriptPath = Fixture.FullPath(FileName);
	REQUIRE(Client.SendSetBreakpoint(FullScriptPath, 5, 101, TEXT("LineBp")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 1;
	});
	REQUIRE(Runtime.DebugServer->BreakpointCount == 1);

	asIScriptFunction* Fn = FindScriptFunction(Runtime, "ComputeLineBp");
	REQUIRE(Fn != nullptr);
	const char* RawModName = (Runtime.GetScriptEngine()->GetModuleCount() > 0 && Runtime.GetScriptEngine()->GetModuleByIndex(0))
		? Runtime.GetScriptEngine()->GetModuleByIndex(0)->GetName()
		: nullptr;
	FString BpKeys;
	for (const auto& Pair : Runtime.DebugServer->Breakpoints)
	{
		BpKeys += Pair.Key + TEXT("[");
		if (Pair.Value.IsValid())
		{
			for (int32 L : Pair.Value->Lines) BpKeys += FString::FromInt(L) + TEXT(",");
			BpKeys += Pair.Value->Module.IsValid() ? TEXT("hasMod") : TEXT("noMod");
		}
		BpKeys += TEXT("] ");
	}
	INFO("FnMod=" << (RawModName ? RawModName : "<null>")
		<< " BpKeys=" << TCHAR_TO_UTF8(*BpKeys));

	bool bGotStopped = false;
	FString StopReason;
	bool bGotCallStack = false;
	FString TopFuncName;
	int32 TopLine = -1;
	bool bGotContinued = false;

	const FScriptRunResult Run1 = ExecuteFunctionWithClientThread(Runtime, Fn, [&]()
	{
		FAngelscriptDebugMessageEnvelope StopEnv;
		if (Client.WaitForMessageType(EDebugMessageType::HasStopped, StopEnv, 3.0))
		{
			FStoppedMessage StopMsg;
			if (FLoopbackDebugClient::Deserialize(StopEnv, StopMsg))
			{
				bGotStopped = true;
				StopReason = StopMsg.Reason;
			}

			Client.SendEmpty(EDebugMessageType::RequestCallStack);
			FAngelscriptDebugMessageEnvelope StackEnv;
			if (Client.WaitForMessageType(EDebugMessageType::CallStack, StackEnv, 3.0))
			{
				FAngelscriptCallStack Stack;
				if (FLoopbackDebugClient::Deserialize(StackEnv, Stack) && Stack.Frames.Num() > 0)
				{
					bGotCallStack = true;
					TopFuncName = Stack.Frames[0].Name;
					TopLine = Stack.Frames[0].LineNumber;
				}
			}

			Client.SendEmpty(EDebugMessageType::Continue);
			FAngelscriptDebugMessageEnvelope ContEnv;
			bGotContinued = Client.WaitForMessageType(EDebugMessageType::HasContinued, ContEnv, 3.0);
		}
	});

	CHECK(Run1.ExecStatus == asEXECUTION_FINISHED);
	CHECK(Run1.ReturnInt == 30);
	CHECK(bGotStopped);
	CHECK(StopReason == TEXT("breakpoint"));
	CHECK(bGotCallStack);
	CHECK(TopFuncName == TEXT("ComputeLineBp"));
	CHECK(TopLine == 5);
	CHECK(bGotContinued);

	// ClearBreakpoints prevents subsequent hits
	REQUIRE(Client.SendClearBreakpoints(FullScriptPath, TEXT("LineBp")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 0;
	});
	REQUIRE(Runtime.DebugServer->BreakpointCount == 0);

	bool bUnexpectedStop = false;
	const FScriptRunResult Run2 = ExecuteFunctionWithClientThread(Runtime, Fn, [&]()
	{
		FAngelscriptDebugMessageEnvelope Env;
		if (Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 0.25))
		{
			bUnexpectedStop = true;
			Client.SendEmpty(EDebugMessageType::Continue);
		}
	});

	CHECK(Run2.ExecStatus == asEXECUTION_FINISHED);
	CHECK(Run2.ReturnInt == 30);
	CHECK_FALSE(bUnexpectedStop);
}

TEST_CASE("AngelscriptBind.Debugger.ConditionalBreakpointTrueStopsAndFalseSkips", "[Debugger][Breakpoint][Conditional]")
{
	using namespace DebuggerProtocolAndBreakpointTestsPrivate;

	FDiskScriptFixture Fixture;
	const FString FileName = TEXT("CondBp.as");
	REQUIRE(Fixture.Write(
		FileName,
		TEXT(
			"int RunLoopCondBp()\n"
			"{\n"
			"    int Acc = 0;\n"
			"    for (int I = 1; I <= 5; ++I)\n"
			"    {\n"
			"        Acc += I;\n"
			"    }\n"
			"    return Acc;\n"
			"}\n")));

	const int32 Port = AllocTestDebugPort();
	FAngelscriptEngine Runtime;
	Runtime.Start(Fixture.MakeRequest(Port));
	ON_SCOPE_EXIT { Runtime.Stop(); };
	REQUIRE(Runtime.IsReady());
	REQUIRE(Runtime.DebugServer != nullptr);

	FLoopbackDebugClient Client;
	REQUIRE(Client.Connect(Port, Runtime.DebugServer));
	REQUIRE(Client.SendStartDebugging(2));
	FAngelscriptDebugMessageEnvelope VersionEnv;
	REQUIRE(Client.WaitForMessageType(EDebugMessageType::DebugServerVersion, VersionEnv, 3.0, Runtime.DebugServer));

	const FString FullScriptPath = Fixture.FullPath(FileName);
	// Breakpoint on line 6 ("Acc += I;") only when I == 4
	REQUIRE(Client.SendSetBreakpoint(FullScriptPath, 6, 201, TEXT("CondBp"), TEXT("I == 4")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 1;
	});

	asIScriptFunction* Fn = FindScriptFunction(Runtime, "RunLoopCondBp");
	REQUIRE(Fn != nullptr);

	TArray<FString> ObservedIValues;
	int32 StopCount = 0;

	const FScriptRunResult RunTrue = ExecuteFunctionWithClientThread(Runtime, Fn, [&]()
	{
		FAngelscriptDebugMessageEnvelope StopEnv;
		if (Client.WaitForMessageType(EDebugMessageType::HasStopped, StopEnv, 3.0))
		{
			++StopCount;

			Client.SendRequestEvaluate(TEXT("I"), 0);
			FAngelscriptDebugMessageEnvelope EvalEnv;
			if (Client.WaitForMessageType(EDebugMessageType::Evaluate, EvalEnv, 2.0))
			{
				FAngelscriptVariable Var;
				if (FLoopbackDebugClient::Deserialize(EvalEnv, Var))
				{
					ObservedIValues.Add(Var.Value);
				}
			}

			Client.SendEmpty(EDebugMessageType::Continue);
			FAngelscriptDebugMessageEnvelope ContEnv;
			Client.WaitForMessageType(EDebugMessageType::HasContinued, ContEnv, 2.0);
		}
	});

	CHECK(RunTrue.ExecStatus == asEXECUTION_FINISHED);
	CHECK(RunTrue.ReturnInt == 15);
	REQUIRE(StopCount == 1);
	REQUIRE(ObservedIValues.Num() == 1);
	CHECK(ObservedIValues[0] == TEXT("4"));

	// Now replace with a never-true condition: I == 999
	REQUIRE(Client.SendClearBreakpoints(FullScriptPath, TEXT("CondBp")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 0;
	});
	REQUIRE(Client.SendSetBreakpoint(FullScriptPath, 6, 202, TEXT("CondBp"), TEXT("I == 999")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 1;
	});

	bool bFalseConditionStopped = false;
	const FScriptRunResult RunFalse = ExecuteFunctionWithClientThread(Runtime, Fn, [&]()
	{
		FAngelscriptDebugMessageEnvelope Env;
		if (Client.WaitForMessageType(EDebugMessageType::HasStopped, Env, 0.25))
		{
			bFalseConditionStopped = true;
			Client.SendEmpty(EDebugMessageType::Continue);
		}
	});

	CHECK(RunFalse.ExecStatus == asEXECUTION_FINISHED);
	CHECK(RunFalse.ReturnInt == 15);
	CHECK_FALSE(bFalseConditionStopped);
}

TEST_CASE("AngelscriptBind.Debugger.HotReloadRebindsActiveBreakpoint", "[Debugger][Breakpoint][HotReload]")
{
	using namespace DebuggerProtocolAndBreakpointTestsPrivate;

	FDiskScriptFixture Fixture;
	const FString FileName = TEXT("HotBp.as");
	REQUIRE(Fixture.Write(
		FileName,
		TEXT(
			"int HotBpValue()\n"
			"{\n"
			"    int Base = 10;\n"
			"    int Result = Base + 1;\n"
			"    return Result;\n"
			"}\n")));

	const int32 Port = AllocTestDebugPort();
	FAngelscriptEngine Runtime;
	Runtime.Start(Fixture.MakeRequest(Port));
	ON_SCOPE_EXIT { Runtime.Stop(); };
	REQUIRE(Runtime.IsReady());
	REQUIRE(Runtime.DebugServer != nullptr);

	FLoopbackDebugClient Client;
	REQUIRE(Client.Connect(Port, Runtime.DebugServer));
	REQUIRE(Client.SendStartDebugging(2));
	FAngelscriptDebugMessageEnvelope VersionEnv;
	REQUIRE(Client.WaitForMessageType(EDebugMessageType::DebugServerVersion, VersionEnv, 3.0, Runtime.DebugServer));

	const FString FullScriptPath = Fixture.FullPath(FileName);
	// Set breakpoint on line 4 ("int Result = Base + 1;")
	REQUIRE(Client.SendSetBreakpoint(FullScriptPath, 4, 301, TEXT("HotBp")));
	FLoopbackDebugClient::PumpServerUntil(Runtime.DebugServer, [&]()
	{
		return Runtime.DebugServer->BreakpointCount == 1;
	});

	// Modify file on disk (same line 4 now computes Base + 99) and reload
	FPlatformProcess::Sleep(0.05f);
	REQUIRE(Fixture.Write(
		FileName,
		TEXT(
			"int HotBpValue()\n"
			"{\n"
			"    int Base = 10;\n"
			"    int Result = Base + 99;\n"
			"    return Result;\n"
			"}\n")));

	const EAngelscriptSourceReloadResult ReloadResult = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
	CHECK(ReloadResult == EAngelscriptSourceReloadResult::Applied);

	asIScriptFunction* ReloadedFn = FindScriptFunction(Runtime, "HotBpValue");
	REQUIRE(ReloadedFn != nullptr);

	bool bHitAfterReload = false;
	int32 HitLineAfterReload = -1;
	const FScriptRunResult RunAfterReload = ExecuteFunctionWithClientThread(Runtime, ReloadedFn, [&]()
	{
		FAngelscriptDebugMessageEnvelope StopEnv;
		if (Client.WaitForMessageType(EDebugMessageType::HasStopped, StopEnv, 3.0))
		{
			bHitAfterReload = true;
			Client.SendEmpty(EDebugMessageType::RequestCallStack);
			FAngelscriptDebugMessageEnvelope StackEnv;
			if (Client.WaitForMessageType(EDebugMessageType::CallStack, StackEnv, 2.0))
			{
				FAngelscriptCallStack Stack;
				if (FLoopbackDebugClient::Deserialize(StackEnv, Stack) && Stack.Frames.Num() > 0)
				{
					HitLineAfterReload = Stack.Frames[0].LineNumber;
				}
			}
			Client.SendEmpty(EDebugMessageType::Continue);
			FAngelscriptDebugMessageEnvelope ContEnv;
			Client.WaitForMessageType(EDebugMessageType::HasContinued, ContEnv, 2.0);
		}
	});

	CHECK(RunAfterReload.ExecStatus == asEXECUTION_FINISHED);
	CHECK(RunAfterReload.ReturnInt == 109);
	CHECK(bHitAfterReload);
	CHECK(HitLineAfterReload == 4);
}

#endif // WITH_AS_DEBUGSERVER
