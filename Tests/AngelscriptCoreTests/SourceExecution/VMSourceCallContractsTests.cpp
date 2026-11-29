#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_compile_output.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "frontend/AST/as_ast_visitor.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/AST/as_decl.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/AST/as_expr.h"


namespace VMSourceCallContractsPrivate
{
	TArray<int32> GMarkTrace;
	int32 GNativeRefCalls = 0;
	int32 GNativeCombineCalls = 0;

	void ResetTraces()
	{
		GMarkTrace.Reset();
		GNativeRefCalls = 0;
		GNativeCombineCalls = 0;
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

	void GenericFill(asIScriptGeneric* Generic)
	{
		++GNativeRefCalls;
		*static_cast<int32*>(Generic->GetArgAddress(0)) = 41;
	}

	void GenericBump(asIScriptGeneric* Generic)
	{
		++GNativeRefCalls;
		int32* Value = static_cast<int32*>(Generic->GetArgAddress(0));
		*Value = *Value + 1;
	}

	void GenericPeek(asIScriptGeneric* Generic)
	{
		++GNativeRefCalls;
		Generic->SetReturnDWord(*static_cast<int32*>(Generic->GetArgAddress(0)));
	}

	void GenericScaled(asIScriptGeneric* Generic)
	{
		++GNativeCombineCalls;
		const int32 A = static_cast<int32>(Generic->GetArgDWord(0));
		const int32 B = static_cast<int32>(Generic->GetArgDWord(1));
		Generic->SetReturnDWord(static_cast<asDWORD>(10 * A + B));
	}

	asSDefinitionParameter MakeIntParam(const char* Name, asETypeModifiers Flags = asTM_NONE, bool bConst = false, const char* Default = nullptr)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = Name;
		Parameter.Type = asCDataType::CreatePrimitive(ttInt, bConst);
		Parameter.Flags = Flags;
		if (Default)
		{
			Parameter.DefaultArgument = Default;
		}
		return Parameter;
	}

	struct FContractHost
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Fill = nullptr;
		asCScriptFunction* Bump = nullptr;
		asCScriptFunction* Peek = nullptr;
		asCScriptFunction* Mark = nullptr;
		asCScriptFunction* Pack = nullptr;
		asCScriptFunction* Scaled = nullptr;

		bool Initialize()
		{
			Fixture.Scope = TEXT("vm-source-call-host");
			asSDefinitionParameter FillParam = MakeIntParam("X", asTM_OUTREF);
			FillParam.Type = Fixture.Set->Primitive(ttInt);
			FillParam.Type.MakeReference(true);
			Fill = Fixture.DefineFunction(TEXT("Fill"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), MakeArrayView(&FillParam, 1));
			asSDefinitionParameter BumpParam = MakeIntParam("X", asTM_INOUTREF);
			BumpParam.Type = Fixture.Set->Primitive(ttInt);
			BumpParam.Type.MakeReference(true);
			Bump = Fixture.DefineFunction(TEXT("Bump"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), MakeArrayView(&BumpParam, 1));
			asSDefinitionParameter PeekParam = MakeIntParam("X", asTM_INREF, true);
			PeekParam.Type = Fixture.Set->Primitive(ttInt, true);
			PeekParam.Type.MakeReference(true);
			Peek = Fixture.DefineFunction(TEXT("Peek"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&PeekParam, 1));
			asSDefinitionParameter MarkParam = MakeIntParam("n");
			MarkParam.Type = Fixture.Set->Primitive(ttInt);
			Mark = Fixture.DefineFunction(TEXT("Mark"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&MarkParam, 1));
			asSDefinitionParameter PackParams[2] = {MakeIntParam("a"), MakeIntParam("b")};
			PackParams[0].Type = Fixture.Set->Primitive(ttInt);
			PackParams[1].Type = Fixture.Set->Primitive(ttInt);
			Pack = Fixture.DefineFunction(TEXT("Pack"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(PackParams, 2));
			asSDefinitionParameter ScaledParams[2] = {MakeIntParam("A"), MakeIntParam("B", asTM_NONE, false, "4")};
			ScaledParams[0].Type = Fixture.Set->Primitive(ttInt);
			ScaledParams[1].Type = Fixture.Set->Primitive(ttInt);
			ScaledParams[1].DefaultArgument = "4";
			Scaled = Fixture.DefineFunction(TEXT("Scaled"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(ScaledParams, 2));
			return Fill && Bump && Peek && Mark && Pack && Scaled && Fixture.FinalizeAndFreeze();
		}
	};

	bool BindHost(asCScriptEngine& Engine, const FContractHost& Host)
	{
		return Engine.BindNativeFunction(Host.Fill->GetStableKey(), asFUNCTION(GenericFill), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded
			&& Engine.BindNativeFunction(Host.Bump->GetStableKey(), asFUNCTION(GenericBump), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded
			&& Engine.BindNativeFunction(Host.Peek->GetStableKey(), asFUNCTION(GenericPeek), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded
			&& Engine.BindNativeFunction(Host.Mark->GetStableKey(), asFUNCTION(GenericMark), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded
			&& Engine.BindNativeFunction(Host.Pack->GetStableKey(), asFUNCTION(GenericPack), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded
			&& Engine.BindNativeFunction(Host.Scaled->GetStableKey(), asFUNCTION(GenericScaled), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded;
	}

	bool ExecuteLinked(
		asCBuilder& Builder,
		asCScriptEngine& Engine,
		asCExecutableSnapshot*& Snapshot,
		TUniquePtr<asCByteCodeImage>& Image)
	{
		FSessionEmission Emitted = EmitFromSession(Builder);
		if (Emitted.EmissionStatus != asEByteCodeEmissionStatus::Succeeded || !Emitted.Image.Get())
		{
			return false;
		}
		if (RegisterCompiledDefinitions(Engine, Builder) != asERegistrationResult::Succeeded
			&& RegisterCompiledDefinitions(Engine, Builder) != asERegistrationResult::AlreadyRegistered)
		{
			return false;
		}
		if (asLinkByteCodeImage(Engine, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded)
		{
			return false;
		}
		Image = MoveTemp(Emitted.Image);
		return Snapshot != nullptr;
	}

	bool ExecuteFunction(asCScriptEngine& Engine, asCScriptFunction* Function, int32& OutValue)
	{
		if (!Function)
		{
			return false;
		}
		asIScriptContext* Context = Engine.CreateContext();
		if (Context->Prepare(Function) != 0 || Context->Execute() != asEXECUTION_FINISHED)
		{
			Context->Release();
			return false;
		}
		OutValue = static_cast<int32>(Context->GetReturnDWord());
		Context->Release();
		return true;
	}

	bool ExecuteNamed(asCBuilder& Builder, const char* Name, int32& OutValue, asCScriptEngine* Engine = nullptr)
	{
		asCScriptFunction* Function = FindSourceFunction(Builder, Name);
		if (!Function)
		{
			return false;
		}
		FNativeEngineOwner Owned;
		asCScriptEngine* Use = Engine ? Engine : Owned.Ptr;
		asCExecutableSnapshot* Snapshot = nullptr;
		TUniquePtr<asCByteCodeImage> Image;
		if (!ExecuteLinked(Builder, *Use, Snapshot, Image))
		{
			return false;
		}
		const bool bOk = ExecuteFunction(*Use, Function, OutValue);
		if (Snapshot)
		{
			Snapshot->Release();
		}
		return bOk;
	}

	FString CollectDiagnosticText(asCDiagnosticsEngine& Diagnostics)
	{
		asCCollectingDiagnosticConsumer Consumer;
		Diagnostics.EmitTo(Consumer);
		FString Out;
		for (const asSDiagnosticRecord& Record : Consumer.GetRecords())
		{
			for (const asSDiagnosticArgument& Argument : Record.Arguments)
			{
				Out += Argument.ToDisplayString();
				Out += TEXT(" ");
			}
		}
		return Out;
	}

	const asCFunctionDecl* FindDecl(const asCCompilationSession& Session, const FString& Name)
	{
		const TConstArrayView<asCDecl*> Found = Session.Lookup(Name);
		return Found.Num() > 0 ? dyn_cast<asCFunctionDecl>(Found[0]) : nullptr;
	}

	const asCConstructExpr* FindConstruct(const asCASTNode* Root)
	{
		const asCConstructExpr* Found = nullptr;
		asCASTVisitor::Walk(Root, [&Found](const asCASTNode& Node)
		{
			if (!Found)
			{
				Found = dyn_cast<asCConstructExpr>(&Node);
			}
		});
		return Found;
	}

	const asCThisExpr* FindImplicitThis(const asCASTNode* Root)
	{
		const asCThisExpr* Found = nullptr;
		asCASTVisitor::Walk(Root, [&Found](const asCASTNode& Node)
		{
			if (!Found)
			{
				if (const asCThisExpr* This = dyn_cast<asCThisExpr>(&Node); This && This->IsImplicit())
				{
					Found = This;
				}
			}
		});
		return Found;
	}

	bool WriteU32(TArray<uint8>& Bytes, int32 Offset, uint32 Value)
	{
		if (Offset < 0 || Offset + 4 > Bytes.Num())
		{
			return false;
		}
		Bytes[Offset] = static_cast<uint8>(Value);
		Bytes[Offset + 1] = static_cast<uint8>(Value >> 8);
		Bytes[Offset + 2] = static_cast<uint8>(Value >> 16);
		Bytes[Offset + 3] = static_cast<uint8>(Value >> 24);
		return true;
	}

	int32 FindU32Sequence(const TArray<uint8>& Bytes, TConstArrayView<uint32> Values)
	{
		if (Values.Num() == 0)
		{
			return INDEX_NONE;
		}
		const int32 Span = Values.Num() * 4;
		for (int32 Offset = 0; Offset + Span <= Bytes.Num(); ++Offset)
		{
			bool bMatch = true;
			for (int32 Index = 0; bMatch && Index < Values.Num(); ++Index)
			{
				uint32 Read = uint32(Bytes[Offset + Index * 4])
					| (uint32(Bytes[Offset + Index * 4 + 1]) << 8)
					| (uint32(Bytes[Offset + Index * 4 + 2]) << 16)
					| (uint32(Bytes[Offset + Index * 4 + 3]) << 24);
				if (Read != Values[Index])
				{
					bMatch = false;
				}
			}
			if (bMatch)
			{
				return Offset;
			}
		}
		return INDEX_NONE;
	}

	FString LogicalKey(asCSourceManager& Sources, const asCSourceRange& Range)
	{
		asSStableSourceAnchor Anchor;
		if (!Sources.TryCreateStableAnchor(Range, Anchor))
		{
			return FString();
		}
		return Anchor.LogicalSourceKey;
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.NativeFillBumpPeekLocalWritesFortyTwo", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	ResetTraces();
	FContractHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(
		TEXT("int Run() { int A = 0; Host::Fill(A); Host::Bump(A); return Host::Peek(A); }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindHost(*Engine.Ptr, Host));
	int32 Value = 0;
	CHECK(ExecuteNamed(Builder, "Run", Value, Engine.Ptr));
	CHECK(Value == 42);
	CHECK(GNativeRefCalls == 3);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.NativeFillBumpPeekMemberWritesFortyTwo", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	ResetTraces();
	FContractHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(
		TEXT("class Holder { int Value; } int Run() { Holder H; H.Value = 0; Host::Fill(H.Value); Host::Bump(H.Value); return Host::Peek(H.Value); }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindHost(*Engine.Ptr, Host));
	int32 Value = 0;
	CHECK(ExecuteNamed(Builder, "Run", Value, Engine.Ptr));
	CHECK(Value == 42);
	CHECK(GNativeRefCalls == 3);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.NativeFillBumpPeekForwardedRefWritesFortyTwo", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	ResetTraces();
	FContractHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(
		TEXT("void ForwardFill(int&out X) { Host::Fill(X); } void ForwardBump(int&inout X) { Host::Bump(X); } int ForwardPeek(const int&in X) { return Host::Peek(X); } int Run() { int A = 0; ForwardFill(A); ForwardBump(A); return ForwardPeek(A); }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindHost(*Engine.Ptr, Host));
	int32 Value = 0;
	CHECK(ExecuteNamed(Builder, "Run", Value, Engine.Ptr));
	CHECK(Value == 42);
	CHECK(GNativeRefCalls == 3);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.ScriptFillRunsThenLiteralOutRejects", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	FSourceExecutionInput Valid(TEXT("void Fill(int&out X) { int T = 41; X = T; } int Ok() { int A = 0; Fill(A); return A; }"));
	asCBuilder ValidBuilder(Valid.Sources, Valid.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(ValidBuilder)))); CHECK(ValidBuilder.RunThrough()); }
	int32 Value = 0;
	CHECK(ExecuteNamed(ValidBuilder, "Ok", Value));
	CHECK(Value == 41);

	FSourceExecutionInput Invalid(TEXT("void Fill(int&out X) { X = 41; } int Run() { Fill(1); return 0; }"));
	asCBuilder InvalidBuilder(Invalid.Sources, Invalid.Options);
	CHECK_FALSE(InvalidBuilder.RunThrough());
	FSessionEmission Emitted = EmitFromSession(InvalidBuilder);
	CHECK(Emitted.EmissionStatus != asEByteCodeEmissionStatus::Succeeded);
	CHECK(Emitted.Image.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.ConstOutRvalueMismatchesReject", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	ResetTraces();
	FContractHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput ConstInput(
		TEXT("int Run() { const int A = 0; Host::Fill(A); return A; }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder ConstBuilder(ConstInput.Sources, ConstInput.Options);
	CHECK_FALSE(ConstBuilder.RunThrough());
	CHECK(GNativeRefCalls == 0);

	FSourceExecutionInput RvalueInput(
		TEXT("int Run() { Host::Fill(1); return 0; }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder RvalueBuilder(RvalueInput.Sources, RvalueInput.Options);
	CHECK_FALSE(RvalueBuilder.RunThrough());
	CHECK(GNativeRefCalls == 0);

	FSourceExecutionInput OutRvalue(
		TEXT("void Fill(int&out X) { X = 41; } int Run() { Fill(1); return 0; }"));
	asCBuilder OutBuilder(OutRvalue.Sources, OutRvalue.Options);
	CHECK_FALSE(OutBuilder.RunThrough());
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.TypedDefaultHostMarkTwiceIsSixtyEight", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	ResetTraces();
	FContractHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(
		TEXT("int Combine(int A, int B=Host::Mark(4)) { return A*10+B; } int Run() { return Combine(3)+Combine(3); }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindHost(*Engine.Ptr, Host));
	int32 Value = 0;
	CHECK(ExecuteNamed(Builder, "Run", Value, Engine.Ptr));
	CHECK(Value == 68);
	CHECK(GMarkTrace.Num() == 2);
	CHECK(GMarkTrace[0] == 4);
	CHECK(GMarkTrace[1] == 4);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.ExplicitArgSuppressesTypedDefault", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	ResetTraces();
	FContractHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(
		TEXT("int Combine(int A, int B=Host::Mark(4)) { return A*10+B; } int Run() { return Combine(3, 5); }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindHost(*Engine.Ptr, Host));
	int32 Value = 0;
	CHECK(ExecuteNamed(Builder, "Run", Value, Engine.Ptr));
	CHECK(Value == 35);
	CHECK(GMarkTrace.Num() == 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.MetadataLiteralDefaultOmitExecutesWithDeclaredValue", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	ResetTraces();
	FContractHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(
		TEXT("int Run() { return Host::Scaled(3); }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool bBuilt = Builder.RunThrough();
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(bBuilt); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindHost(*Engine.Ptr, Host));
	int32 Value = 0;
	CHECK(ExecuteNamed(Builder, "Run", Value, Engine.Ptr));
	CHECK(Value == 34);
	CHECK(GNativeCombineCalls == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.MetadataStringDefaultExplicitSucceeds", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	ResetTraces();
	FContractHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(
		TEXT("int Run() { return Host::Scaled(3, 5); }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindHost(*Engine.Ptr, Host));
	int32 Value = 0;
	CHECK(ExecuteNamed(Builder, "Run", Value, Engine.Ptr));
	CHECK(Value == 35);
	CHECK(GNativeCombineCalls == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.TwoFilesEitherOrderReturnSevenWithLocations", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	const TArray<TPair<FString, FString>> CallerFirst = {
		{TEXT("Caller.as"), TEXT("int Run() { return Callee(); }")},
		{TEXT("Callee.as"), TEXT("int Callee() { return 7; }")}
	};
	const TArray<TPair<FString, FString>> CalleeFirst = {
		{TEXT("Callee.as"), TEXT("int Callee() { return 7; }")},
		{TEXT("Caller.as"), TEXT("int Run() { return Callee(); }")}
	};
	for (const TArray<TPair<FString, FString>>& Files : {CallerFirst, CalleeFirst})
	{
		FSourceExecutionInput Input(Files);
		asCBuilder Builder(Input.Sources, Input.Options);
		{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
		int32 Value = 0;
		CHECK(ExecuteNamed(Builder, "Run", Value));
		CHECK(Value == 7);
		const asCCompilationSession* Session = Builder.GetCompilationSession();
		REQUIRE(Session != nullptr);
		const asCFunctionDecl* Run = FindDecl(*Session, TEXT("Run"));
		const asCFunctionDecl* Callee = FindDecl(*Session, TEXT("Callee"));
		REQUIRE(Run != nullptr);
		REQUIRE(Callee != nullptr);
		AS_NAMESPACE_QUALIFIER asCSourceManager Sources = *Builder.GetSourceManager();
		CHECK(LogicalKey(Sources, Run->GetSourceRange()) == FString(TEXT("Caller.as")));
		CHECK(LogicalKey(Sources, Callee->GetSourceRange()) == FString(TEXT("Callee.as")));
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.PositionalNamedReverseFormalTraceTwelve", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	ResetTraces();
	FContractHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(
		TEXT("int Positional() { return Host::Pack(Host::Mark(1), Host::Mark(2)); } int Named() { return Host::Pack(b:Host::Mark(2), a:Host::Mark(1)); }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindHost(*Engine.Ptr, Host));
	asCScriptFunction* PositionalFn = FindSourceFunction(Builder, "Positional");
	asCScriptFunction* NamedFn = FindSourceFunction(Builder, "Named");
	asCExecutableSnapshot* Snapshot = nullptr;
	TUniquePtr<asCByteCodeImage> Image;
	CHECK(ExecuteLinked(Builder, *Engine.Ptr, Snapshot, Image));
	int32 Positional = 0;
	CHECK(ExecuteFunction(*Engine.Ptr, PositionalFn, Positional));
	CHECK(Positional == 12);
	CHECK(GMarkTrace.Num() == 2);
	CHECK(GMarkTrace[0] == 2);
	CHECK(GMarkTrace[1] == 1);
	ResetTraces();
	int32 Named = 0;
	CHECK(ExecuteFunction(*Engine.Ptr, NamedFn, Named));
	CHECK(Named == 12);
	CHECK(GMarkTrace.Num() == 2);
	CHECK(GMarkTrace[0] == 2);
	CHECK(GMarkTrace[1] == 1);
	if (Snapshot)
	{
		Snapshot->Release();
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.PairNamedCtorStoresWithReverseFormalTrace", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	ResetTraces();
	FContractHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(
		TEXT("class Pair { int a; int b; Pair(int a, int b) { this.a = a; this.b = b; } int Read() const { return 10 * a + b; } } int Run() { Pair Local(b:Host::Mark(2), a:Host::Mark(1)); return Local.Read(); }"),
		Host.Fixture.Context, Host.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Host.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(BindHost(*Engine.Ptr, Host));
	int32 Value = 0;
	CHECK(ExecuteNamed(Builder, "Run", Value, Engine.Ptr));
	CHECK(Value == 12);
	CHECK(GMarkTrace.Num() == 2);
	CHECK(GMarkTrace[0] == 2);
	CHECK(GMarkTrace[1] == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.ImplicitThisMemberAccessReturnsSeven", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	FSourceExecutionInput Input(TEXT("class Holder { int Value; void Write(int X) { Value = X; } int Read() const { return Value; } } int Run() { Holder H; H.Write(7); return H.Read(); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	int32 Value = 0;
	CHECK(ExecuteNamed(Builder, "Run", Value));
	CHECK(Value == 7);
	const asCCompilationSession* Session = Builder.GetCompilationSession();
	REQUIRE(Session != nullptr);
	const asCFunctionDecl* Write = FindDecl(*Session, TEXT("Write"));
	REQUIRE(Write != nullptr);
	REQUIRE(FindImplicitThis(Write->GetBody()) != nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCallContracts.ConstructorOrdinalsRoundtripAndRejectCorrupt", "[SourceExecution][VMSourceCallContracts]")
{
	using namespace VMSourceCallContractsPrivate;
	FSourceExecutionInput Input(TEXT("class Pair { int a; int b; Pair(int A, int B = 0) { a = A; b = B; } } int Named() { Pair Local(b:2, a:1); return 0; } int Defaulted() { Pair Local(1); return 0; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	const asCCompilationSession* Session = Builder.GetCompilationSession();
	REQUIRE(Session != nullptr);
	const asCFunctionDecl* Named = FindDecl(*Session, TEXT("Named"));
	const asCFunctionDecl* Defaulted = FindDecl(*Session, TEXT("Defaulted"));
	REQUIRE(Named != nullptr);
	REQUIRE(Defaulted != nullptr);
	const asCConstructExpr* NamedConstruct = FindConstruct(Named->GetBody());
	const asCConstructExpr* DefaultConstruct = FindConstruct(Defaulted->GetBody());
	REQUIRE(NamedConstruct != nullptr);
	REQUIRE(DefaultConstruct != nullptr);
	CHECK(NamedConstruct->GetArgumentSourceOrdinals().Num() == 2);
	CHECK(NamedConstruct->GetArgumentSourceOrdinals()[0] == 1);
	CHECK(NamedConstruct->GetArgumentSourceOrdinals()[1] == 0);
	CHECK(DefaultConstruct->GetArgumentSourceOrdinals().Num() == 2);
	CHECK(DefaultConstruct->GetArgumentSourceOrdinals()[0] == 0);
	CHECK(DefaultConstruct->GetArgumentSourceOrdinals()[1] == INDEX_NONE);

	asCASTProjection Projection;
	FString Error;
	{ INFO(TCHAR_TO_UTF8(*(Error))); CHECK(asCASTProjection::Build(Session->GetASTContext(), NamedConstruct, Projection, Error)); }
	TArray<uint8> Bytes;
	CHECK(asCASTCodec::Encode(Projection, Bytes) == asEASTCodecStatus::Succeeded);
	CHECK(Bytes.Num() > 6);
	CHECK(Bytes[4] == static_cast<uint8>(asCASTCodec::CurrentVersion));
	asCASTProjection Decoded;
	CHECK(asCASTCodec::Decode(Bytes, Decoded) == asEASTCodecStatus::Succeeded);
	CHECK(Projection.Equals(Decoded));

	uint32 NamedPattern[3] = {2, 1, 0};
	const int32 NamedOffset = FindU32Sequence(Bytes, MakeArrayView(NamedPattern, 3));
	CHECK(NamedOffset != INDEX_NONE);

	TArray<uint8> Duplicate = Bytes;
	CHECK(WriteU32(Duplicate, NamedOffset + 8, 1));
	asCASTProjection DuplicateDecoded;
	CHECK(asCASTCodec::Decode(Duplicate, DuplicateDecoded) == asEASTCodecStatus::InvalidPayload);

	TArray<uint8> Missing = Bytes;
	CHECK(WriteU32(Missing, NamedOffset + 4, 1));
	CHECK(WriteU32(Missing, NamedOffset + 8, static_cast<uint32>(INDEX_NONE)));
	asCASTProjection MissingDecoded;
	CHECK(asCASTCodec::Decode(Missing, MissingDecoded) == asEASTCodecStatus::InvalidPayload);

	TArray<uint8> Corrupt = Bytes;
	CHECK(WriteU32(Corrupt, NamedOffset + 4, 99));
	asCASTProjection CorruptDecoded;
	CHECK(asCASTCodec::Decode(Corrupt, CorruptDecoded) == asEASTCodecStatus::InvalidPayload);
}

