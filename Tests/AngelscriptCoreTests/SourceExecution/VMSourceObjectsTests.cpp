#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "frontend/AST/as_ast_visitor.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/AST/as_expr.h"


namespace VMSourceObjectsFileHelpers
{
	TArray<int32> GObjectMarkTrace;

	void ResetObjectMarkTrace()
	{
		GObjectMarkTrace.Reset();
	}

	void GenericObjectMark(asIScriptGeneric* Generic)
	{
		const int32 Value = static_cast<int32>(Generic->GetArgDWord(0));
		GObjectMarkTrace.Add(Value);
		Generic->SetReturnDWord(static_cast<asDWORD>(Value));
	}

	asSDefinitionParameter MakeObjectIntParam(const char* Name)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = Name;
		Parameter.Type = asCDataType::CreatePrimitive(ttInt, false);
		return Parameter;
	}

	struct FObjectHost
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Mark = nullptr;
		bool Initialize()
		{
			Fixture.Scope = TEXT("vm-source-object-host");
			asSDefinitionParameter Param = MakeObjectIntParam("n");
			Param.Type = Fixture.Set->Primitive(ttInt);
			Mark = Fixture.DefineFunction(TEXT("Mark"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Param, 1));
			return Mark && Fixture.FinalizeAndFreeze();
		}
	};

	asCScriptFunction* FindRun(asCBuilder& Builder)
	{
		return FindSourceFunction(Builder, "Run");
	}

	bool ExecuteRun(asCBuilder& Builder, int32& OutValue, asCScriptEngine* Engine = nullptr)
	{
		asCScriptFunction* Function = FindRun(Builder);
		if (!Function) return false;
		FSessionEmission Emitted = EmitFromSession(Builder);
		if (Emitted.Status != asEByteCodeImageStatus::Succeeded || !Emitted.Image.Get()) return false;
		FNativeEngineOwner Owned;
		asCScriptEngine* Use = Engine ? Engine : Owned.Ptr;
		if (RegisterCompiledDefinitions(*Use, Builder) != asERegistrationResult::Succeeded
			&& RegisterCompiledDefinitions(*Use, Builder) != asERegistrationResult::AlreadyRegistered)
		{
			return false;
		}
		asCExecutableSnapshot* Snapshot = nullptr;
		if (asLinkByteCodeImage(*Use, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded) return false;
		asIScriptContext* Context = Use->CreateContext();
		if (Context->Prepare(Function) != 0 || Context->Execute() != asEXECUTION_FINISHED)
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

	const asCConstructExpr* FindConstruct(const asCASTNode* Root)
	{
		const asCConstructExpr* Found = nullptr;
		asCASTVisitor::Walk(Root, [&Found](const asCASTNode& Node)
		{
			if (!Found) Found = dyn_cast<asCConstructExpr>(&Node);
		});
		return Found;
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.SourceFreeFunctionStillExecutes", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Run() { return 7; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	int32 Value = 0;
	CHECK(ExecuteRun(Builder, Value));
	CHECK(Value == 7);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.ClassNamespaceKeepsTypeVisibleInHelperBodies", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("class Value { int Number; Value(int Initial) { Number = Initial; } } "
		"namespace Value { int Read() { Value Local(31); return Local.Number; } } "
		"int Run() { return Value::Read(); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool Built = Builder.RunThrough();
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
	int32 Value = 0;
	CHECK(ExecuteRun(Builder, Value));
	CHECK(Value == 31);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.SourceValueLocalSevenReadsSeven", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("class Value { int Number; Value(int Initial) { Number = Initial; } int Read() const { return Number; } } int Run() { Value Local(7); return Local.Read(); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool Built = Builder.RunThrough();
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
	int32 Value = 0;
	CHECK(ExecuteRun(Builder, Value));
	CHECK(Value == 7);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.SourceValueFieldWriteThenRead", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("class Value { int Number; Value(int Initial) { Number = Initial; } int Read() const { return Number; } } int Run() { Value Local(7); Local.Number = 9; return Local.Read(); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	int32 Value = 0;
	CHECK(ExecuteRun(Builder, Value));
	CHECK(Value == 9);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.SourceEmptyDefaultConstructCompletes", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("class Empty {} int Run() { Empty Local; return 1; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	int32 Value = 0;
	CHECK(ExecuteRun(Builder, Value));
	CHECK(Value == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.SourcePlainCopyReadsNine", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("class Plain { int X; } int Run() { Plain A; A.X = 9; Plain B(A); return B.X; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	int32 Value = 0;
	CHECK(ExecuteRun(Builder, Value));
	CHECK(Value == 9);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.SourcePairNamedConstructorFormalOrder", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("class Pair { int a; int b; Pair(int A, int B) { this.a = A; this.b = B; } int Read() const { return 10 * a + b; } } int Run() { Pair Local(b:2, a:1); return Local.Read(); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	int32 Value = 0;
	CHECK(ExecuteRun(Builder, Value));
	CHECK(Value == 12);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.SourceConstructOrdinalsRoundtripAndRejectBadVersion", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("class Pair { int a; int b; Pair(int A, int B) { a = A; b = B; } } int Run() { Pair Local(b:2, a:1); return 0; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	const asCCompilationSession* Session = Builder.GetCompilationSession();
	REQUIRE(Session != nullptr);
	const TConstArrayView<asCDecl*> Found = Session->Lookup(TEXT("Run"));
	CHECK(Found.Num() > 0);
	const asCFunctionDecl* Run = dyn_cast<asCFunctionDecl>(Found[0]);
	REQUIRE(Run != nullptr);
	const asCConstructExpr* Construct = FindConstruct(Run->GetBody());
	REQUIRE(Construct != nullptr);
	CHECK(Construct->GetArguments().Num() == 2);
	CHECK(Construct->GetArgumentSourceOrdinals().Num() == 2);
	CHECK(Construct->GetArgumentSourceOrdinals()[0] == 1);
	CHECK(Construct->GetArgumentSourceOrdinals()[1] == 0);
	asCASTProjection Projection;
	FString Error;
	{ INFO(TCHAR_TO_UTF8(*(Error))); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
	TArray<uint8> Bytes;
	CHECK(asCASTCodec::Encode(Projection, Bytes) == asEASTCodecStatus::Succeeded);
	asCASTProjection Decoded;
	CHECK(asCASTCodec::Decode(Bytes, Decoded) == asEASTCodecStatus::Succeeded);
	CHECK(Projection.Equals(Decoded));
	CHECK(Bytes.Num() > 8);
	Bytes[4] = 7;
	Bytes[5] = 0;
	asCASTProjection Old;
	CHECK(asCASTCodec::Decode(Bytes, Old) == asEASTCodecStatus::IncompatibleVersion);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.SourceReverseDestroyOnReturn", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	ResetObjectMarkTrace();
	FObjectHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("class Box { int Id; Box(int Initial) { Id = Initial; } ~Box() { Host::Mark(Id); } } int Run() { Box A(1); Box B(2); return 0; }"), Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(Engine.Ptr->BindNativeFunction(Host.Mark->GetStableKey(), asFUNCTION(GenericObjectMark), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);
	int32 Value = 0;
	CHECK(ExecuteRun(Builder, Value, Engine.Ptr));
	CHECK(Value == 0);
	CHECK(GObjectMarkTrace.Num() == 2);
	CHECK(GObjectMarkTrace[0] == 2);
	CHECK(GObjectMarkTrace[1] == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.NestedOwnedObjectsConstructOuterThenInner", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	ResetObjectMarkTrace();
	FObjectHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT(
		"class Box { int Id; Box(int Initial) { Id = Initial; Host::Mark(Initial); } ~Box() { Host::Mark(Id + 10); } } "
		"int Run() { Box Outer(1); Box Inner(2); return 0; }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(Engine.Ptr->BindNativeFunction(Host.Mark->GetStableKey(), asFUNCTION(GenericObjectMark), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);
	int32 Value = 0;
	CHECK(ExecuteRun(Builder, Value, Engine.Ptr));
	CHECK(Value == 0);
	CHECK(GObjectMarkTrace.Num() == 4);
	CHECK(GObjectMarkTrace[0] == 1);
	CHECK(GObjectMarkTrace[1] == 2);
	CHECK(GObjectMarkTrace[2] == 12);
	CHECK(GObjectMarkTrace[3] == 11);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.ReferenceWriteBackChangesCallerStorage", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("void Write(int&inout X){ int T = 9; X = T; } int Run(){ int A = 7; Write(A); return A; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	int32 Value = 0;
	CHECK(ExecuteRun(Builder, Value));
	CHECK(Value == 9);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.InheritedOverrideDispatchReturnsFour", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT(
		"class A { int F(int Value) { return Value; } } "
		"class B : A { int F(int Value) override { return Value + 1; } int F() { return 0; } } "
		"int Exact() { B Local; return Local.F(3); } "
		"int Extra() { B Local; return Local.F(); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool Built = Builder.RunThrough();
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
	asCScriptFunction* Exact = FindSourceFunction(Builder, "Exact");
	asCScriptFunction* Extra = FindSourceFunction(Builder, "Extra");
	REQUIRE(Exact != nullptr);
	REQUIRE(Extra != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	auto Exec = [&](asCScriptFunction* Function, int32 Expected)
	{
		CHECK(Context->Prepare(Function) == 0);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(Context->GetReturnDWord()) == Expected);
	};
	Exec(Exact, 4);
	Exec(Extra, 0);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.MutableModuleGlobalPublishesEngineOwnedStorage", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Counter; int Run(){ Counter = 1; return Counter; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool bBuilt = Builder.RunThrough();
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(bBuilt); }
	int32 Value = 0;
	CHECK(ExecuteRun(Builder, Value));
	CHECK(Value == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.AdditionAndCompoundAssignmentDispatchToScriptMethods", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("class Counter { int Number; Counter(int Initial) { Number=Initial; } "
		"int opAdd(int Other) const { return Number+Other; } void opAddAssign(int Other) { Number+=Other; } } "
		"int Run() { Counter Local(7); Local+=3; return Local+2; }"));
	asCBuilder Builder(Input.Sources,Input.Options);
	const bool Built=Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
	int32 Value=-1; CHECK(ExecuteRun(Builder,Value)); CHECK(Value == 12);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.AdditionUsesTheReadOnlyOperatorOnAConstReceiver", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("class Counter { int Number; Counter(int Initial) { Number=Initial; } "
		"int opAdd(int Other) const { return Number+Other; } } "
		"int Read(const Counter& Object) { return Object+2; } int Run() { Counter Local(7); return Read(Local); }"));
	asCBuilder Builder(Input.Sources,Input.Options);
	const bool Built=Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
	int32 Value=-1; CHECK(ExecuteRun(Builder,Value)); CHECK(Value == 9);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.LocalScalarReferencesKeepAliasesAndStorageWidths", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("int Run() { int Value=3; int& Alias=Value; Alias*=2; Alias=7; "
		"int64 Wide=10000000000; int64& WideAlias=Wide; WideAlias=10000000001; "
		"uint8 Tiny=3; uint8& TinyAlias=Tiny; TinyAlias=9; bool Flag=false; bool& FlagAlias=Flag; FlagAlias=true; "
		"return Value==7 && Wide==10000000001 && Tiny==9 && Flag ? 1 : 0; }"));
	asCBuilder Builder(Input.Sources,Input.Options); const bool Built=Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
	int32 Value=-1; CHECK(ExecuteRun(Builder,Value)); CHECK(Value == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceObjects.EqualityAndInequalityDispatchToTheReadOnlyValueOperator", "[SourceExecution][VMSourceObjects]")
{
	using namespace VMSourceObjectsFileHelpers;

	FSourceExecutionInput Input(TEXT("class Counter { int Number; Counter(int Initial) { Number=Initial; } "
		"bool opEquals(const Counter& Other) const { return Number==Other.Number; } } "
		"int Run() { Counter First(7); Counter Same(7); Counter Different(9); "
		"return (First==Same ? 1 : 0)+(First!=Different ? 2 : 0)+(First!=Same ? 4 : 0)+(First==Different ? 8 : 0); }"));
	asCBuilder Builder(Input.Sources,Input.Options); const bool Built=Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
	int32 Value=-1; CHECK(ExecuteRun(Builder,Value)); CHECK(Value == 3);
}

