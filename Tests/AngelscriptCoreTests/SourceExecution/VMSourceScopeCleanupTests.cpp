#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_datatype.h"
#include "as_generic.h"


namespace VMSourceScopeCleanupPrivate
{
	TArray<int32> GScopeCleanupTrace;
	int32 GCtorCount = 0;
	int32 GDtorCount = 0;

	void ResetTraces()
	{
		GScopeCleanupTrace.Reset();
		GCtorCount = 0;
		GDtorCount = 0;
	}

	void GenericMark(asIScriptGeneric* Generic)
	{
		const int32 Value = static_cast<int32>(Generic->GetArgDWord(0));
		GScopeCleanupTrace.Add(Value);
		Generic->SetReturnDWord(static_cast<asDWORD>(Value));
	}

	asSDefinitionParameter MakeIntParam(const char* Name)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = Name;
		Parameter.Type = asCDataType::CreatePrimitive(ttInt, false);
		return Parameter;
	}

	struct FCleanupHost
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Mark = nullptr;

		bool Initialize()
		{
			Fixture.Scope = TEXT("vm-source-scope-host");
			asSDefinitionParameter Param = MakeIntParam("n");
			Param.Type = Fixture.Set->Primitive(ttInt);
			Mark = Fixture.DefineFunction(TEXT("Mark"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Param, 1));
			return Mark && Fixture.FinalizeAndFreeze();
		}
	};

	const TCHAR* BoxSource()
	{
		return TEXT("class Box { int Id; Box(int Initial) { Id = Initial; } ~Box() { Host::Mark(Id); } } ");
	}

	FString GLastExecuteError;

	bool ExecuteRun(asCBuilder& Builder, asCScriptEngine& Engine, int32& OutValue)
	{
		GLastExecuteError.Reset();
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		if (!Function)
		{
			GLastExecuteError = TEXT("missing-run");
			return false;
		}
		FSessionEmission Emitted = EmitFromSession(Builder);
		if (Emitted.EmissionStatus != asEByteCodeEmissionStatus::Succeeded || !Emitted.Image.Get())
		{
			GLastExecuteError = FString::Printf(TEXT("emit-%d"), int32(Emitted.EmissionStatus));
			return false;
		}
		if (RegisterCompiledDefinitions(Engine, Builder) != asERegistrationResult::Succeeded
			&& RegisterCompiledDefinitions(Engine, Builder) != asERegistrationResult::AlreadyRegistered)
		{
			GLastExecuteError = TEXT("register-defs");
			return false;
		}
		asCExecutableSnapshot* Snapshot = nullptr;
		const asEByteCodeLinkStatus Link = asLinkByteCodeImage(Engine, *Emitted.Image, Snapshot);
		if (Link != asEByteCodeLinkStatus::Succeeded)
		{
			GLastExecuteError = FString::Printf(TEXT("link-%d"), int32(Link));
			return false;
		}
		asIScriptContext* Context = Engine.CreateContext();
		const int Prepare = Context->Prepare(Function);
		const int Exec = Prepare == 0 ? Context->Execute() : Prepare;
		if (Prepare != 0 || Exec != asEXECUTION_FINISHED)
		{
			GLastExecuteError = FString::Printf(TEXT("prep-%d-exec-%d-%s"), Prepare, Exec,
				Prepare == 0 && Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT(""));
			Context->Release();
			if (Snapshot)
			{
				Snapshot->Release();
			}
			return false;
		}
		OutValue = static_cast<int32>(Context->GetReturnDWord());
		Context->Release();
		Snapshot->Release();
		return true;
	}

	FString GLastCleanupError;

	bool RunCleanup(const FString& Body, int32& OutValue)
	{
		GLastCleanupError.Reset();
		FCleanupHost Host;
		if (!Host.Initialize())
		{
			GLastCleanupError = TEXT("host-init");
			return false;
		}
		FSourceExecutionInput Input(FString(BoxSource()) + Body, Host.Fixture.Context, Host.Fixture.Set.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		if (!Builder.RunThrough())
		{
			GLastCleanupError = TEXT("compile:") + DescribeBuilderFailure(Builder);
			return false;
		}
		FNativeEngineOwner Engine;
		if (RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) != asERegistrationResult::Succeeded)
		{
			GLastCleanupError = TEXT("register");
			return false;
		}
		if (Engine.Ptr->BindNativeFunction(Host.Mark->GetStableKey(), asFUNCTION(GenericMark), asCALL_GENERIC) != asEByteCodeLinkStatus::Succeeded)
		{
			GLastCleanupError = TEXT("bind");
			return false;
		}
		if (!ExecuteRun(Builder, *Engine.Ptr, OutValue))
		{
			GLastCleanupError = TEXT("execute:") + GLastExecuteError;
			return false;
		}
		return true;
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceScopeCleanup.ConditionalReturnsEachDestroyOuterLocalOnce", "[SourceExecution][VMSourceScopeCleanup]")
{
	using namespace VMSourceScopeCleanupPrivate;
	for (int32 Flag : {0, 1})
	{
		ResetTraces();
		int32 Value = 0;
		const FString Source = FString::Printf(TEXT("int Run() { Box A(1); if (%d == 0) return 7; return 9; }"), Flag);
		{ INFO(TCHAR_TO_UTF8(*(GLastCleanupError))); CHECK(RunCleanup(Source, Value)); }
		CHECK(Value == (Flag == 0 ? 7 : 9));
		CHECK(GScopeCleanupTrace.Num() == 1);
		CHECK(GScopeCleanupTrace[0] == 1);
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceScopeCleanup.IntegerControlStillSeven", "[SourceExecution][VMSourceScopeCleanup]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 1+2*3; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FNativeEngineOwner Engine;
	int32 Value = 0;
	CHECK(VMSourceScopeCleanupPrivate::ExecuteRun(Builder, *Engine.Ptr, Value));
	CHECK(Value == 7);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceScopeCleanup.NestedInnerDestroysBeforeMarkerThenOuter", "[SourceExecution][VMSourceScopeCleanup]")
{
	using namespace VMSourceScopeCleanupPrivate;
	ResetTraces();
	int32 Value = 0;
	CHECK(RunCleanup(TEXT("int Run() { Box A(1); { Box B(2); } return Host::Mark(3); }"), Value));
	CHECK(Value == 3);
	CHECK(GScopeCleanupTrace.Num() == 3);
	CHECK(GScopeCleanupTrace[0] == 2);
	CHECK(GScopeCleanupTrace[1] == 3);
	CHECK(GScopeCleanupTrace[2] == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceScopeCleanup.UntakenConstructionBranchHasNoDestructor", "[SourceExecution][VMSourceScopeCleanup]")
{
	using namespace VMSourceScopeCleanupPrivate;
	ResetTraces();
	int32 Value = 0;
	{ INFO(TCHAR_TO_UTF8(*(GLastCleanupError))); CHECK(RunCleanup(TEXT("int Run() { Box A(1); if (1 == 0) { Box B(2); } return Host::Mark(3); }"), Value)); }
	CHECK(Value == 3);
	CHECK(GScopeCleanupTrace.Num() == 2);
	CHECK(GScopeCleanupTrace[0] == 3);
	CHECK(GScopeCleanupTrace[1] == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceScopeCleanup.ForInitSurvivesContinueBodyDestroyedEachIteration", "[SourceExecution][VMSourceScopeCleanup]")
{
	using namespace VMSourceScopeCleanupPrivate;
	ResetTraces();
	int32 Value = 0;
	{ INFO(TCHAR_TO_UTF8(*(GLastCleanupError))); CHECK(RunCleanup(
		TEXT("int Run() { int I = 0; for (Box Init(10); I < 2; I = I + 1) { Box Body(20 + I); continue; } return 0; }"),
		Value)); }
	CHECK(Value == 0);
	CHECK(GScopeCleanupTrace.Num() == 3);
	CHECK(GScopeCleanupTrace[0] == 20);
	CHECK(GScopeCleanupTrace[1] == 21);
	CHECK(GScopeCleanupTrace[2] == 10);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceScopeCleanup.BreakDestroysBodyBeforeInitializer", "[SourceExecution][VMSourceScopeCleanup]")
{
	using namespace VMSourceScopeCleanupPrivate;
	ResetTraces();
	int32 Value = 0;
	{ INFO(TCHAR_TO_UTF8(*(GLastCleanupError))); CHECK(RunCleanup(
		TEXT("int Run() { int I = 0; for (Box Init(10); I < 5; I = I + 1) { Box Body(20); break; } return 0; }"),
		Value)); }
	CHECK(Value == 0);
	CHECK(GScopeCleanupTrace.Num() == 2);
	CHECK(GScopeCleanupTrace[0] == 20);
	CHECK(GScopeCleanupTrace[1] == 10);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceScopeCleanup.NestedWhileContinueUsesBackedge", "[SourceExecution][VMSourceScopeCleanup]")
{
	using namespace VMSourceScopeCleanupPrivate;
	ResetTraces();
	int32 Value = 0;
	{ INFO(TCHAR_TO_UTF8(*(GLastCleanupError))); CHECK(RunCleanup(
		TEXT("int Run() { int N = 0; while (N < 2) { Box Body(30 + N); N = N + 1; continue; } return N; }"),
		Value)); }
	CHECK(Value == 2);
	CHECK(GScopeCleanupTrace.Num() == 2);
	CHECK(GScopeCleanupTrace[0] == 30);
	CHECK(GScopeCleanupTrace[1] == 31);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceScopeCleanup.NestedForBreakSelectsNearest", "[SourceExecution][VMSourceScopeCleanup]")
{
	using namespace VMSourceScopeCleanupPrivate;
	ResetTraces();
	int32 Value = 0;
	{ INFO(TCHAR_TO_UTF8(*(GLastCleanupError))); CHECK(RunCleanup(
		TEXT("int Run() { int Outer = 0; for (Box A(1); Outer < 2; Outer = Outer + 1) { int Inner = 0; for (Box B(2); Inner < 2; Inner = Inner + 1) { Box C(3); break; } } return 0; }"),
		Value)); }
	CHECK(Value == 0);
	CHECK(GScopeCleanupTrace.Num() == 5);
	CHECK(GScopeCleanupTrace[0] == 3);
	CHECK(GScopeCleanupTrace[1] == 2);
	CHECK(GScopeCleanupTrace[2] == 3);
	CHECK(GScopeCleanupTrace[3] == 2);
	CHECK(GScopeCleanupTrace[4] == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceScopeCleanup.SwitchBreakSelectsNearest", "[SourceExecution][VMSourceScopeCleanup]")
{
	using namespace VMSourceScopeCleanupPrivate;
	ResetTraces();
	int32 Value = 0;
	{ INFO(TCHAR_TO_UTF8(*(GLastCleanupError))); CHECK(RunCleanup(
		TEXT("int Run() { Box A(1); switch (1) { case 1: { Box B(2); break; } } return Host::Mark(3); }"),
		Value)); }
	CHECK(Value == 3);
	CHECK(GScopeCleanupTrace.Num() == 3);
	CHECK(GScopeCleanupTrace[0] == 2);
	CHECK(GScopeCleanupTrace[1] == 3);
	CHECK(GScopeCleanupTrace[2] == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceScopeCleanup.EarlyReturnPreservesValueThroughDestructors", "[SourceExecution][VMSourceScopeCleanup]")
{
	using namespace VMSourceScopeCleanupPrivate;
	ResetTraces();
	int32 Value = 0;
	CHECK(RunCleanup(
		TEXT("int Run() { Box A(1); { Box B(2); return 42; } }"),
		Value));
	CHECK(Value == 42);
	CHECK(GScopeCleanupTrace.Num() == 2);
	CHECK(GScopeCleanupTrace[0] == 2);
	CHECK(GScopeCleanupTrace[1] == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceScopeCleanup.NoDuplicateDestructionOnNestedScopes", "[SourceExecution][VMSourceScopeCleanup]")
{
	using namespace VMSourceScopeCleanupPrivate;
	ResetTraces();
	int32 Value = 0;
	CHECK(RunCleanup(
		TEXT("int Run() { Box A(1); { Box B(2); } { Box C(4); } return Host::Mark(3); }"),
		Value));
	CHECK(Value == 3);
	CHECK(GScopeCleanupTrace.Num() == 4);
	CHECK(GScopeCleanupTrace[0] == 2);
	CHECK(GScopeCleanupTrace[1] == 4);
	CHECK(GScopeCleanupTrace[2] == 3);
	CHECK(GScopeCleanupTrace[3] == 1);
}

