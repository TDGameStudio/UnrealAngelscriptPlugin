#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_datatype.h"
#include "as_generic.h"


namespace VMSourceCallsFileHelpers
{
	TArray<int32> GMarkTrace;
	int32 GNativeAddCalls = 0;
	int32 GNativeLastA = 0;
	int32 GNativeLastB = 0;

	void ResetNativeCallTrace()
	{
		GMarkTrace.Reset();
		GNativeAddCalls = 0;
		GNativeLastA = 0;
		GNativeLastB = 0;
	}

	void GenericMark(asIScriptGeneric* Generic)
	{
		const int32 Value = static_cast<int32>(Generic->GetArgDWord(0));
		GMarkTrace.Add(Value);
		Generic->SetReturnDWord(static_cast<asDWORD>(Value));
	}

	void GenericPack(asIScriptGeneric* Generic)
	{
		const int32 A = static_cast<int32>(Generic->GetArgDWord(0));
		const int32 B = static_cast<int32>(Generic->GetArgDWord(1));
		Generic->SetReturnDWord(static_cast<asDWORD>(10 * A + B));
	}

	void GenericAdd(asIScriptGeneric* Generic)
	{
		const int32 A = static_cast<int32>(Generic->GetArgDWord(0));
		const int32 B = static_cast<int32>(Generic->GetArgDWord(1));
		++GNativeAddCalls;
		GNativeLastA = A;
		GNativeLastB = B;
		Generic->SetReturnDWord(static_cast<asDWORD>(A + B));
	}

	void GenericThrow(asIScriptGeneric* Generic)
	{
		(void)Generic;
		asGetActiveContext()->SetException("native failed");
	}

	asSDefinitionParameter MakeIntParam(const char* Name)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = Name;
		Parameter.Type = asCDataType::CreatePrimitive(ttInt, false);
		return Parameter;
	}

	struct FCallHost
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Add = nullptr;
		asCScriptFunction* Mark = nullptr;
		asCScriptFunction* Pack = nullptr;
		asCScriptFunction* Fail = nullptr;

		bool Initialize()
		{
			Fixture.Scope = TEXT("vm-source-host");
			asSDefinitionParameter AddParams[2] = {MakeIntParam("A"), MakeIntParam("B")};
			AddParams[0].Type = Fixture.Set->Primitive(ttInt);
			AddParams[1].Type = Fixture.Set->Primitive(ttInt);
			Add = Fixture.DefineFunction(TEXT("Add"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(AddParams, 2));
			asSDefinitionParameter MarkParam = MakeIntParam("n");
			MarkParam.Type = Fixture.Set->Primitive(ttInt);
			Mark = Fixture.DefineFunction(TEXT("Mark"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&MarkParam, 1));
			asSDefinitionParameter PackParams[2] = {MakeIntParam("a"), MakeIntParam("b")};
			PackParams[0].Type = Fixture.Set->Primitive(ttInt);
			PackParams[1].Type = Fixture.Set->Primitive(ttInt);
			Pack = Fixture.DefineFunction(TEXT("Pack"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(PackParams, 2));
			Fail = Fixture.DefineFunction(TEXT("Fail"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {});
			return Add && Mark && Pack && Fail && Fixture.FinalizeAndFreeze();
		}
	};

	bool BindCallHost(asCScriptEngine& Engine, const FCallHost& Host)
	{
		return Engine.BindNativeFunction(Host.Add->GetStableKey(), asFUNCTION(GenericAdd), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded
			&& Engine.BindNativeFunction(Host.Mark->GetStableKey(), asFUNCTION(GenericMark), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded
			&& Engine.BindNativeFunction(Host.Pack->GetStableKey(), asFUNCTION(GenericPack), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded
			&& Engine.BindNativeFunction(Host.Fail->GetStableKey(), asFUNCTION(GenericThrow), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded;
	}

	bool ExecuteSourceFunction(asCBuilder& Builder, asCScriptFunction* Function, int32& OutValue, asCScriptEngine* Engine = nullptr, int32 Arg0 = MAX_int32)
	{
		FSessionEmission Emitted = EmitFromSession(Builder);
		if (Emitted.Status != asEByteCodeImageStatus::Succeeded || !Emitted.Image.Get())
		{
			return false;
		}
		FNativeEngineOwner Owned;
		asCScriptEngine* UseEngine = Engine ? Engine : Owned.Ptr;
		if (RegisterCompiledDefinitions(*UseEngine, Builder) != asERegistrationResult::Succeeded
			&& RegisterCompiledDefinitions(*UseEngine, Builder) != asERegistrationResult::AlreadyRegistered)
		{
			return false;
		}
		asCExecutableSnapshot* Snapshot = nullptr;
		if (asLinkByteCodeImage(*UseEngine, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded)
		{
			return false;
		}
		asIScriptContext* Context = UseEngine->CreateContext();
		if (Context->Prepare(Function) != 0)
		{
			Context->Release();
			if (Snapshot) Snapshot->Release();
			return false;
		}
		if (Arg0 != MAX_int32)
		{
			Context->SetArgDWord(0, static_cast<asDWORD>(Arg0));
		}
		const int Status = Context->Execute();
		if (Status != asEXECUTION_FINISHED)
		{
			Context->Release();
			if (Snapshot) Snapshot->Release();
			return false;
		}
		OutValue = static_cast<int32>(Context->GetReturnDWord());
		Context->Release();
		Snapshot->Release();
		return true;
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.SourceLiteralReturnExecutes", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	int32 Value = 0;
	CHECK(ExecuteSourceFunction(Builder, Function, Value));
	CHECK(Value == 42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.SourceCallerReturnsSeven", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Callee() { return 7; } int Run() { return Callee(); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	int32 Value = 0;
	CHECK(ExecuteSourceFunction(Builder, Function, Value));
	CHECK(Value == 7);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.SourceForwardCalleeAfterCallerReturnsSeven", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Run() { return Callee(); } int Callee() { return 7; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	int32 Value = 0;
	CHECK(ExecuteSourceFunction(Builder, Function, Value));
	CHECK(Value == 7);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.SourceFactorialZeroOneFive", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Fact(int n) { if (n <= 1) return 1; return n * Fact(n - 1); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindSourceFunction(Builder, "Fact");
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 0) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 1);
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 1) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 1);
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 5) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 120);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.SourceOverloadsReturnDistinctMarkers", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Marker(int x) { return 1; } int Marker(int x, int y) { return 2; } int Run() { return Marker(0) * 10 + Marker(0, 1); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	int32 Value = 0;
	CHECK(ExecuteSourceFunction(Builder, Function, Value));
	CHECK(Value == 12);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.SourceCombineNamedAndDefaultIsThirtyFour", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Combine(int A, int B = 4) { return 10 * A + B; } int Named() { return Combine(B:4, A:3); } int Defaulted() { return Combine(3); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Named = FindSourceFunction(Builder, "Named");
	asCScriptFunction* Defaulted = FindSourceFunction(Builder, "Defaulted");
	REQUIRE(Named != nullptr);
	REQUIRE(Defaulted != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Named) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 34);
	CHECK(Context->Prepare(Defaulted) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 34);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.SourcePackMarkPositionalAndNamedReturnTwelve", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Mark(int n) { return n; } int Pack(int a, int b) { return 10 * a + b; } int Positional() { return Pack(Mark(1), Mark(2)); } int Named() { return Pack(b:Mark(2), a:Mark(1)); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Positional = FindSourceFunction(Builder, "Positional");
	asCScriptFunction* Named = FindSourceFunction(Builder, "Named");
	REQUIRE(Positional != nullptr);
	REQUIRE(Named != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Positional) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 12);
	CHECK(Context->Prepare(Named) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 12);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.SourceFillAndBumpYieldFortyTwo", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("void Fill(int&out X) { int T = 41; X = T; } void Bump(int&inout X) { int T = X + 1; X = T; } int Run() { int A = 0; Fill(A); Bump(A); return A; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	int32 Value = 0;
	CHECK(ExecuteSourceFunction(Builder, Function, Value));
	CHECK(Value == 42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.SourceInRefPreservesCallerValue", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Peek(const int&in X) { return X; } int Run() { int A = 7; int B = Peek(A); return A * 10 + B; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	int32 Value = 0;
	CHECK(ExecuteSourceFunction(Builder, Function, Value));
	CHECK(Value == 77);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.NativePackMarkTracesReverseFormal", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	ResetNativeCallTrace();
	FCallHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Positional() { return Host::Pack(Host::Mark(1), Host::Mark(2)); } int Named() { return Host::Pack(b:Host::Mark(2), a:Host::Mark(1)); }"), Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindCallHost(*Engine.Ptr, Host));
	asCScriptFunction* PositionalFn = FindSourceFunction(Builder, "Positional");
	asCScriptFunction* NamedFn = FindSourceFunction(Builder, "Named");
	REQUIRE(PositionalFn != nullptr);
	REQUIRE(NamedFn != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(PositionalFn) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 12);
	CHECK(GMarkTrace.Num() == 2);
	CHECK(GMarkTrace[0] == 2);
	CHECK(GMarkTrace[1] == 1);
	ResetNativeCallTrace();
	CHECK(Context->Prepare(NamedFn) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 12);
	CHECK(GMarkTrace.Num() == 2);
	CHECK(GMarkTrace[0] == 2);
	CHECK(GMarkTrace[1] == 1);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.NativeHostAddTwentyAndTwentyTwo", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	ResetNativeCallTrace();
	FCallHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { return Host::Add(20, 22); }"), Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindCallHost(*Engine.Ptr, Host));
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	int32 Value = 0;
	CHECK(ExecuteSourceFunction(Builder, Function, Value, Engine.Ptr));
	CHECK(Value == 42);
	CHECK(GNativeAddCalls == 1);
	CHECK(GNativeLastA == 20);
	CHECK(GNativeLastB == 22);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.TypedDefaultMarkRunsPerCallSite", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	ResetNativeCallTrace();
	FCallHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Marker() { return Host::Mark(4); } int Combine(int A, int B = Marker()) { return 10 * A + B; } int Run() { return Combine(3) + Combine(3); }"), Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool Built = Builder.RunThrough();
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindCallHost(*Engine.Ptr, Host));
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	int32 Value = 0;
	CHECK(ExecuteSourceFunction(Builder, Function, Value, Engine.Ptr));
	CHECK(Value == 68);
	CHECK(GMarkTrace.Num() == 2);
	CHECK(GMarkTrace[0] == 4);
	CHECK(GMarkTrace[1] == 4);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.NativeSetExceptionReportsVmException", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FCallHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { return Host::Fail(); }"), Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindCallHost(*Engine.Ptr, Host));
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_EXCEPTION);
	CHECK(FCStringAnsi::Strstr(Context->GetExceptionString(), "native failed") != nullptr);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.WrongNamedArgumentPublishesNoImage", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Combine(int A, int B) { return 10 * A + B; } int Run() { return Combine(C:1, A:2); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK_FALSE(Builder.RunThrough());
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.MissingOverloadPublishesNoImage", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Marker(int x) { return 1; } int Run() { return Marker(true); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK_FALSE(Builder.RunThrough());
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.OutTemporaryPublishesNoImage", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("void Fill(int&out X) { X = 41; } int Run() { Fill(1); return 0; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK_FALSE(Builder.RunThrough());
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.MissingNativeBindingRejectsLink", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	ResetNativeCallTrace();
	FCallHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { return Host::Add(20, 22); }"), Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::MissingBinding);
	CHECK(Snapshot == nullptr);
	CHECK(GNativeAddCalls == 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.UnsupportedThiscallBindingRejected", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	ResetNativeCallTrace();
	FCallHost Host;
	CHECK(Host.Initialize());
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(Engine.Ptr->BindNativeFunction(Host.Add->GetStableKey(), asFUNCTION(GenericAdd), asCALL_THISCALL) == asEByteCodeLinkStatus::InvalidArgument);
	CHECK(GNativeAddCalls == 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.RuntimePickDefaultSecondIsThirtyTwo", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT(
		"int Pick(int First, int Second = 2){ return First * 10 + Second; } "
		"int Defaulted(){ return Pick(3); } "
		"int Named(){ return Pick(Second:4, First:3); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Defaulted = FindSourceFunction(Builder, "Defaulted");
	asCScriptFunction* Named = FindSourceFunction(Builder, "Named");
	REQUIRE(Defaulted != nullptr);
	REQUIRE(Named != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Defaulted) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 32);
	CHECK(Context->Prepare(Named) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 34);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.RuntimeQualifiedNamespaceCallIsSeven", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("namespace N { int F(){ return 7; } } int Run(){ return N::F(); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	int32 Value = 0;
	CHECK(ExecuteSourceFunction(Builder, FindSourceFunction(Builder, "Run"), Value));
	CHECK(Value == 7);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCalls.ReturnTypeOnlyOverloadsPublishNoImage", "[SourceExecution][VMSourceCalls]")
{
	using namespace VMSourceCallsFileHelpers;

	FSourceExecutionInput Input(TEXT("int F(){ return 1; } double F(){ return 2; } int Run(){ return F(); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK_FALSE(Builder.RunThrough());
}

