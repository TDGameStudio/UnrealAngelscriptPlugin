#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "frontend/AST/as_type_context.h"
#include "Misc/ScopeExit.h"

namespace AngelscriptCoreSemaSyntaxTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	static bool HasFeatureDiagnostic(const FSessionRun& Run, const TCHAR* Feature, const TCHAR* Marker)
	{
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		for (const asSDiagnosticRecord& Record : Consumer.GetRecords())
		{
			if (Record.DiagnosticID != 3008 || Record.Severity != asEDiagnosticSeverity::Error
				|| Record.Arguments.Num() != 1 || Record.Arguments[0].TextValue != Feature) continue;
			TConstArrayView<uint8> Bytes;
			if (!Run.SourceManager.TryGetBytes(Record.PrimaryRange.Begin.FileID, Bytes)
				|| Record.PrimaryRange.End.ByteOffset > static_cast<asUINT>(Bytes.Num())) continue;
			FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Bytes.GetData() + Record.PrimaryRange.Begin.ByteOffset),
				Record.PrimaryRange.Length());
			if (FString(Text.Length(), Text.Get()) == Marker) return true;
		}
		return false;
	}

	struct FHostTypes
	{
		TSharedRef<asCTypeContext, ESPMode::ThreadSafe> Types = MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
		TUniquePtr<asCDefinitions> Set = MakeUnique<asCDefinitions>();

		bool Initialize()
		{
			if (Set->SetIdentityContext(Types) != asEDefinitionResult::Succeeded) return false;
			for (const TPair<FString, uint32>& Entry : TArray<TPair<FString, uint32>>{{TEXT("TArray"), 1}, {TEXT("TMap"), 2}})
			{
				asSNominalTypeDescriptor Descriptor;
				Descriptor.StableScope = TEXT("language-surface-host");
				Descriptor.Kind = asETypeDeclKind::Struct;
				Descriptor.Name = Entry.Key;
				Descriptor.GenericArity = Entry.Value;
				asSStableKey Key;
				asCObjectType* Type = nullptr;
				const auto Name = StringCast<ANSICHAR>(*Entry.Key);
				if (Types->GetIdentityRegistry().InternNominalType(Descriptor, Key) != asETypeIdentityStatus::Succeeded
					|| Set->CreateObjectType(Key, Name.Get(), "", asOBJ_VALUE | asOBJ_TEMPLATE, Type) != asEDefinitionResult::Succeeded
					|| Set->SetTypeDeclarationFacts(*Type, asETypeDeclKind::Struct, Entry.Value) != asEDefinitionResult::Succeeded
					|| Set->SetFixedTemplateLayout(*Type, 16, 8) != asEDefinitionResult::Succeeded) return false;
			}
			asSStableKey IntKey, YieldKey;
			Types->InternPrimitiveTypeUse(asEPrimitiveType::Int32, IntKey);
			asSFunctionIdentityDescriptor Yield;
			Yield.StableScope = TEXT("language-surface-host");
			Yield.Name = TEXT("yield");
			Yield.Kind = asEFunctionIdentityKind::Global;
			Yield.ReturnType = IntKey;
			asCScriptFunction* Function = nullptr;
			return Types->GetIdentityRegistry().InternFunction(Yield, YieldKey) == asETypeIdentityStatus::Succeeded
				&& Set->CreateFunction(YieldKey, "yield", "", asFUNC_SYSTEM, Function) == asEDefinitionResult::Succeeded
				&& Set->DefineFunction(*Function, Set->Primitive(ttInt), {}) == asEDefinitionResult::Succeeded
				&& Set->SetFunctionDeclarationFacts(*Function, asEFunctionIdentityKind::Global) == asEDefinitionResult::Succeeded
				&& Set->FinalizeLayouts() == asEDefinitionResult::Succeeded
				&& Set->Freeze() == asEDefinitionResult::Succeeded;
		}
	};

TEST_CASE("AngelscriptCore.Sema.Syntax.ModuleModifiersReportFeatureAndKeepFollowingDeclaration", "[Sema][Syntax]")
{
	for (const TCHAR* Source : {TEXT("shared class C {}"), TEXT("external class C {}"),
		TEXT("shared interface I {}"), TEXT("shared int Bad(){return 1;}"), TEXT("external int Bad();")})
	{
		FSessionRun Run({{TEXT("Removed.as"), FString(Source) + TEXT(" int Good(){return 7;}")}});
		CHECK(Run.Session->CloseDeclarationBarrier());
		CHECK_FALSE(Run.Session->ResolveDeclarations(1));
		CHECK_FALSE(Run.Session->IsPublishable());
		REQUIRE((Run.Function(TEXT("Good"))) != nullptr);
		{
			INFO(TCHAR_TO_UTF8(*FString(Source)));
			CHECK(HasFeatureDiagnostic(Run, TEXT("ModuleSharing"),
			FString(Source).StartsWith(TEXT("shared")) ? TEXT("shared") : TEXT("external")));
		}
	}
}

TEST_CASE("AngelscriptCore.Sema.Syntax.FuncdefReportsItsDeclarationFeature", "[Sema][Syntax]")
{
	FSessionRun Run({{TEXT("Funcdef.as"), TEXT("funcdef int Callback(int); int Good(){return 7;}")}});
	CHECK(Run.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Run.Session->ResolveDeclarations(1));
	REQUIRE((Run.Function(TEXT("Good"))) != nullptr);
	CHECK_FALSE(Run.Session->IsPublishable());
	CHECK(HasFeatureDiagnostic(Run, TEXT("FuncdefDeclaration"), TEXT("funcdef")));
}

TEST_CASE("AngelscriptCore.Sema.Syntax.ExceptionStatementsReportFeatureAtKeyword", "[Sema][Syntax]")
{
	for (const TPair<FString, FString>& Case : TArray<TPair<FString, FString>>{
		{TEXT("try { Work(); } catch {}"), TEXT("try")}, {TEXT("catch {}"), TEXT("catch")},
		{TEXT("throw 1;"), TEXT("throw")}})
	{
		FSessionRun Run({{TEXT("Exceptions.as"), TEXT("void Work(){} void Bad(){") + Case.Key + TEXT("} int Good(){return 7;}")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		CHECK_FALSE(Run.Session->IsPublishable());
		REQUIRE((Run.Function(TEXT("Good"))) != nullptr);
		{
			INFO(TCHAR_TO_UTF8(*FString(Case.Key)));
			CHECK(HasFeatureDiagnostic(Run, TEXT("ScriptException"), *Case.Value));
		}
	}
}

TEST_CASE("AngelscriptCore.Sema.Syntax.CoroutineStatementsReportFeatureAtKeyword", "[Sema][Syntax]")
{
	for (const TPair<FString, FString>& Case : TArray<TPair<FString, FString>>{
		{TEXT("yield;"), TEXT("yield")}, {TEXT("yield 1;"), TEXT("yield")},
		{TEXT("coroutine { Work(); }"), TEXT("coroutine")}})
	{
		FSessionRun Run({{TEXT("Coroutine.as"), TEXT("void Work(){} void Bad(){") + Case.Key + TEXT("} int Good(){return 7;}")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		CHECK_FALSE(Run.Session->IsPublishable());
		REQUIRE((Run.Function(TEXT("Good"))) != nullptr);
		{
			INFO(TCHAR_TO_UTF8(*FString(Case.Key)));
			CHECK(HasFeatureDiagnostic(Run, TEXT("ScriptCoroutine"), *Case.Value));
		}
	}
}

TEST_CASE("AngelscriptCore.Sema.Syntax.UserTemplatesReportFeatureAndRecoverPastBodies", "[Sema][Syntax]")
{
	for (const TCHAR* Source : {TEXT("template<class T> class Box { T Value; }"),
		TEXT("template<class T> T Identity(T Value){return Value;}"), TEXT("template<> class Box<int> {}")})
	{
		FSessionRun Run({{TEXT("Template.as"), FString(Source) + TEXT(" int Good(){return 7;}")}});
		CHECK(Run.Session->CloseDeclarationBarrier());
		CHECK_FALSE(Run.Session->ResolveDeclarations(1));
		CHECK_FALSE(Run.Session->IsPublishable());
		REQUIRE((Run.Function(TEXT("Good"))) != nullptr);
		{
			INFO(TCHAR_TO_UTF8(*FString(Source)));
			CHECK(HasFeatureDiagnostic(Run, TEXT("UserTemplate"), TEXT("template")));
		}
	}
}

TEST_CASE("AngelscriptCore.Sema.Syntax.VirtualPropertiesFailCompilationWithoutSynthesizingMembers", "[Sema][Syntax]")
{
	for (const TPair<FString, FString>& Case : TArray<TPair<FString, FString>>{
		{TEXT("int Value { get { return 1; } set {} }"), TEXT("{")},
		{TEXT("int get_Value() property {return 1;}"), TEXT("property")}})
	{
		FSessionRun Run({{TEXT("Property.as"), TEXT("class Item {") + Case.Key + TEXT("} int Good(){return 7;}")}});
		CHECK(Run.Session->CloseDeclarationBarrier());
		CHECK_FALSE(Run.Session->ResolveDeclarations(1));
		CHECK_FALSE(Run.Session->IsPublishable());
		REQUIRE((Run.Function(TEXT("Good"))) != nullptr);
		{
			INFO(TCHAR_TO_UTF8(*FString(Case.Key)));
			asCCollectingDiagnosticConsumer Consumer;
			Run.Diagnostics.EmitTo(Consumer);
			bool bHasError = false;
			bool bHasVirtualPropertyFeature = false;
			for (const asSDiagnosticRecord& Record : Consumer.GetRecords())
			{
				if (Record.Severity == asEDiagnosticSeverity::Error)
				{
					bHasError = true;
				}
				if (Record.DiagnosticID == 3008
					&& Record.Arguments.Num() == 1
					&& Record.Arguments[0].TextValue == TEXT("VirtualProperty"))
				{
					bHasVirtualPropertyFeature = true;
				}
			}
			CHECK(bHasError);
			CHECK_FALSE(bHasVirtualPropertyFeature);
		}
		auto* Item = cast<asCRecordDecl>(Run.Session->GetTranslationUnit()->GetDecls()[0]);
		REQUIRE((Item->Lookup(TEXT("Value")).Num()) == (0));
		REQUIRE((Item->Lookup(TEXT("get_Value")).Num()) == (0));
	}
}

TEST_CASE("AngelscriptCore.Sema.Syntax.InactiveRemovedSyntaxProducesNoFeatureErrors", "[Sema][Syntax]")
{
	const FString Source = TEXT("#if REMOVED\nshared class C {}\nexternal int F();\nfuncdef int Callback();\n")
		TEXT("template<class T> class Box {}\nint Value {get{return 1;}}\nvoid Bad(){try{}catch{} throw 1; yield;}\n")
		TEXT("#endif\nint Good(){return 7;}");
	FSessionRun Run({{TEXT("Inactive.as"), Source}}, {{TEXT("REMOVED"), false}});
	CHECK(Run.ResolveDeclarations());
	CHECK(Run.Session->AnalyzeBodies(1));
	CHECK(Run.Session->VerifyAST());
	CHECK((Run.Diagnostics.GetPendingCount()) == (asUINT(0)));
}

TEST_CASE("AngelscriptCore.Sema.Syntax.OrdinaryNamesAndCrossFileCallsExecuteSeven", "[Sema][Syntax]")
{
	FSourceExecutionInput Input(TArray<TPair<FString, FString>>{
		{TEXT("Calls.as"), TEXT("int Good(){return get()+set()+get_Value()+shared()+external();}")},
		{TEXT("Names.as"), TEXT("int get(){return 1;} int set(){return 2;} int get_Value(){return 3;} int shared(){return 1;} int external(){return 0;}")}});
	asCBuilder Builder(Input.Sources, Input.Options);
	{
		INFO(TCHAR_TO_UTF8(*FString(DescribeBuilderFailure(Builder))));
		CHECK(Builder.RunThrough());
	}
	asCScriptFunction* Good = FindSourceFunction(Builder, "Good");
	REQUIRE((Good) != nullptr);
	auto Emitted = EmitFromSession(Builder);
	CHECK((Emitted.Status) == (asEByteCodeImageStatus::Succeeded));
	FNativeEngineOwner Engine;
	CHECK((RegisterCompiledDefinitions(*Engine.Ptr, Builder)) == (asERegistrationResult::Succeeded));
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK((asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
	ON_SCOPE_EXIT { Snapshot->Release(); };
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	ON_SCOPE_EXIT { Context->Release(); };
	CHECK((Context->Prepare(Good)) == (0));
	CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
	CHECK((static_cast<int32>(Context->GetReturnDWord())) == (7));
}

TEST_CASE("AngelscriptCore.Sema.Syntax.OrdinaryGetterDoesNotCreateImplicitProperty", "[Sema][Syntax]")
{
	FSessionRun Run({{TEXT("NoImplicitProperty.as"), TEXT("class Item {int get_Value(){return 7;} int Bad(){return Value;}}")}});
	CHECK(Run.ResolveDeclarations());
	CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	CHECK_FALSE(Run.Session->IsPublishable());
}

TEST_CASE("AngelscriptCore.Sema.Syntax.RegisteredNestedHostTypesAndYieldNamedCallbackRemainAvailable", "[Sema][Syntax]")
{
	FHostTypes Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("struct Grid {TMap<int,TArray<TArray<int>>> Values;} int Good(){return yield();}"), Host.Types, Host.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{
		INFO(TCHAR_TO_UTF8(*FString(DescribeBuilderFailure(Builder))));
		CHECK(Builder.RunThrough());
	}
	CHECK(Builder.GetDefinitions()->ValidateFrozenDefinitions());
	REQUIRE((FindSourceFunction(Builder, "Good")) != nullptr);
}

TEST_CASE("AngelscriptCore.Sema.Syntax.UnknownHostProviderAndWrongArityDoNotPublish", "[Sema][Syntax]")
{
	FHostTypes Host;
	CHECK(Host.Initialize());
	for (const TCHAR* Type : {TEXT("Unknown<int>"), TEXT("TArray<int,int>"), TEXT("TMap<int>")})
	{
		FSourceExecutionInput Input(FString::Printf(TEXT("struct Bad {%s Value;}"), Type), Host.Types, Host.Set.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		{
			INFO(TCHAR_TO_UTF8(*FString(Type)));
			CHECK_FALSE(Builder.RunThrough());
		}
	}
}

TEST_CASE("AngelscriptCore.Sema.Syntax.CastIntrinsicRetainsExplicitTypedConversion", "[Sema][Syntax]")
{
	FSessionRun Run({{TEXT("Cast.as"), TEXT("float64 Good(){return Cast<float64>(7);}")}});
	CHECK(Run.ResolveDeclarations());
	CHECK(Run.Session->AnalyzeBodies(1));
	CHECK(Run.Session->VerifyAST());
	auto* Body = cast<asCCompoundStmt>(Run.Function(TEXT("Good"))->GetBody());
	auto* Return = cast<asCReturnStmt>(Body->GetStatements()[0]);
	REQUIRE((dyn_cast<asCExplicitCastExpr>(Return->GetValue())) != nullptr);
}
}
