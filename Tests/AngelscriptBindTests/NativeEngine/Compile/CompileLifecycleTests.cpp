#include "BindTestHarness.h"
#include "NativeEngine/NativeEngineTestSupport.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_builder.h"
#include "as_compile_output.h"
#include "as_engine_compile_registration.h"
#include "as_definitions.h"
#include "as_definitions.h"
#include "frontend/Compile/as_definition_consumer.h"
#include "frontend/Compile/as_descriptor_consumer.h"
#include "as_module.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"
#include "frontend/AST/as_type_context.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS

struct FBindFixture_CompileLifecycleTests_CompileLifecycle_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
	struct FInput
	{
		TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> TypeContext =
			MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;

		explicit FInput(const FString& Source)
		{
			Sources = AngelscriptNativeEngineTest::MakeSourceList(TEXT("Main.as"), Source);
			Options.StableScope = TEXT("compile-lifecycle");
			Options.TypeContext = TypeContext;
		}

		explicit FInput(TArray<TPair<FString, FString>> Files)
		{
			for (const TPair<FString, FString>& File : Files)
			{
				Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(File.Key, File.Value));
			}
			Options.StableScope = TEXT("compile-lifecycle");
			Options.TypeContext = TypeContext;
		}

		FString DescribeFailure(const asCBuilder& Builder) const
		{
			for (uint8 Stage = 0; Stage < uint8(AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed); ++Stage)
			{
				if (const auto* Result = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage(Stage)); Result && !Result->Succeeded)
				{
					return FString::Printf(TEXT("Stage %d: %s"), int32(Stage), *Result->Error);
				}
			}
			return TEXT("No failed stage observation");
		}

		static asCScriptFunction* FindNamedFunction(asCDefinitions& Set, const char* Name)
		{
			asCScriptFunction* Fallback = nullptr;
			for (asCScriptFunction* Function : Set.GetFunctions())
			{
				if (!Function || Function->name != Name) continue;
				if (!Function->objectType) return Function;
				Fallback = Function;
			}
			return Fallback;
		}
	};

public:
	void TakeSetReportsNullEngine()
	{
		FInput Input(TEXT("class Unit { int Value; void Set(int V) { Value = V; } }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), Input.DescribeFailure(Builder)));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		ASSERT_THAT(IsNotNull(Set.Get()));
		asCTypeInfo* Unit = Set->FindType("Unit");
		ASSERT_THAT(IsNotNull(Unit));
		ASSERT_THAT(IsNull(Unit->GetEngine()));
		ASSERT_THAT(IsTrue(Unit->GetTypeId() == -1));
	}

	void TakeSetMovesUniquePtr()
	{
		FInput Input(TEXT("class Unit { int Value; void Set(int V) { Value = V; } }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), Input.DescribeFailure(Builder)));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		ASSERT_THAT(IsNotNull(Set.Get()));
		ASSERT_THAT(IsNull(Builder.GetDefinitions()));
		ASSERT_THAT(IsNull(Builder.TakeDefinitions().Get()));
	}

	void TakeSetSecondBuilderResolvesFirst()
	{
		TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> SharedContext =
			MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();

		FInput FirstInput(TEXT("class First { int Value; }"));
		FirstInput.TypeContext = SharedContext;
		FirstInput.Options.TypeContext = SharedContext;
		asCBuilder FirstBuilder(FirstInput.Sources, FirstInput.Options);
		ASSERT_THAT(IsTrue(FirstBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), FirstInput.DescribeFailure(FirstBuilder)));
		TUniquePtr<asCDefinitions> FirstSet = FirstBuilder.TakeDefinitions();
		ASSERT_THAT(IsNotNull(FirstSet.Get()));
		ASSERT_THAT(IsNotNull(FirstSet->FindType("First")));

		FInput SecondInput(TEXT("class Second { First@ Field; }"));
		SecondInput.TypeContext = SharedContext;
		SecondInput.Options.TypeContext = SharedContext;
		SecondInput.Options.Dependencies.Add(FirstSet.Get());
		asCBuilder SecondBuilder(SecondInput.Sources, SecondInput.Options);
		ASSERT_THAT(IsTrue(SecondBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), SecondInput.DescribeFailure(SecondBuilder)));
		TUniquePtr<asCDefinitions> SecondSet = SecondBuilder.TakeDefinitions();
		ASSERT_THAT(IsNotNull(SecondSet.Get()));
		ASSERT_THAT(IsNotNull(SecondSet->FindType("Second")));
		ASSERT_THAT(IsNull(SecondSet->FindType("First")));
	}

	void TakeSetDestroyDeletesTypes()
	{
		asSDefinitionDestroyCounters Counters;
		{
			FInput Input(TEXT("class Gone { }"));
			asCBuilder Builder(Input.Sources, Input.Options);
			ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), Input.DescribeFailure(Builder)));
			TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
			ASSERT_THAT(IsNotNull(Set.Get()));
			ASSERT_THAT(IsNotNull(Set->FindType("Gone")));
			Set->SetDestroyCounters(&Counters);
			Set.Reset();
		}
		ASSERT_THAT(IsTrue(Counters.Types.load() >= 1));
		FInput Again(TEXT("class Gone { }"));
		asCBuilder Second(Again.Sources, Again.Options);
		ASSERT_THAT(IsTrue(Second.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), Again.DescribeFailure(Second)));
		TUniquePtr<asCDefinitions> AgainSet = Second.TakeDefinitions();
		ASSERT_THAT(IsNotNull(AgainSet.Get()));
		ASSERT_THAT(IsNotNull(AgainSet->FindType("Gone")));
	}

	void TakeSetFailedRunThroughYieldsNothing()
	{
		FInput Input(TEXT("class {"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsFalse(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)));
		ASSERT_THAT(IsNull(Builder.TakeDefinitions().Get()));
	}

	void TakeSetMutableDependencyRejected()
	{
		FInput FirstInput(TEXT("class First { int Value; }"));
		asCBuilder FirstBuilder(FirstInput.Sources, FirstInput.Options);
		ASSERT_THAT(IsTrue(FirstBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsBuilt), FirstInput.DescribeFailure(FirstBuilder)));
		const asCDefinitions* Unfrozen = FirstBuilder.GetDefinitions();
		ASSERT_THAT(IsNotNull(Unfrozen));
		ASSERT_THAT(IsFalse(Unfrozen->IsImmutable()));

		FInput SecondInput(TEXT("class Second { First@ Field; }"));
		SecondInput.Options.TypeContext = FirstInput.TypeContext;
		SecondInput.Options.Dependencies.Add(const_cast<asCDefinitions*>(Unfrozen));
		asCBuilder SecondBuilder(SecondInput.Sources, SecondInput.Options);
		ASSERT_THAT(IsFalse(SecondBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)));
		ASSERT_THAT(IsNull(SecondBuilder.TakeDefinitions().Get()));
	}

	void EmptyCompileOutputRetainsModuleIdentityAndSourceAnchor()
	{
		FInput Input(TEXT(""));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ByteCodeEmitted), Input.DescribeFailure(Builder)));
		const asCCompileOutput* Output = Builder.GetCompileOutput();
		ASSERT_THAT(IsNotNull(Output));
		ASSERT_THAT(AreEqual(1, Output->GetDefinitionOutput().GetModules().Num()));
		const auto& Module = Output->GetDefinitionOutput().GetModules()[0].Get();
		ASSERT_THAT(AreEqual(FString(TEXT("Main.as")), Module.ModuleName));
		ASSERT_THAT(IsFalse(Module.Semantic.StableDeclarationKey.IsZero()));
		ASSERT_THAT(IsTrue(Module.Semantic.SourceAnchor.IsValid()));
		ASSERT_THAT(AreEqual(FString(TEXT("Main.as")), Module.Semantic.SourceAnchor.LogicalSourceKey));
		ASSERT_THAT(AreEqual(uint32(0), Module.Semantic.SourceAnchor.BeginByteOffset));
		ASSERT_THAT(AreEqual(uint32(0), Module.Semantic.SourceAnchor.EndByteOffset));
		ASSERT_THAT(IsNull(Module.ScriptModule));
		ASSERT_THAT(AreEqual(0, Module.Classes.Num()));
		ASSERT_THAT(AreEqual(0, Module.GlobalFunctions.Num()));
		ASSERT_THAT(AreEqual(0, Module.Enums.Num()));
		ASSERT_THAT(AreEqual(0, Module.Delegates.Num()));
		AS_NAMESPACE_QUALIFIER asCSourceManager ForeignSources(AngelscriptNativeEngineTest::MakeSourceList(TEXT("Main.as"), TEXT("")));
		AS_NAMESPACE_QUALIFIER FAngelscriptPreprocessResult ForeignOutput;
		AS_NAMESPACE_QUALIFIER FAngelscriptDescriptorConsumer Projector;
		ASSERT_THAT(IsFalse(Projector.Project(*Builder.GetCompilationSession(), ForeignSources, ForeignOutput, true)));
		ASSERT_THAT(AreEqual(0, ForeignOutput.GetModules().Num()));
	}

	void EmptyCompileOutputRegistersAndDiscardsItsModule()
	{
		FInput Input(TEXT(""));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ByteCodeEmitted), Input.DescribeFailure(Builder)));
		const asCCompileOutput* Output = Builder.GetCompileOutput();
		ASSERT_THAT(IsNotNull(Output));
		ASSERT_THAT(AreEqual(1, Output->GetDefinitionOutput().GetModules().Num()));
		TArray<TUniquePtr<asCDefinitions>> Sets;
		Sets.Add(Builder.TakeDefinitions());
		ASSERT_THAT(IsNotNull(Sets[0].Get()));
		asIScriptEngine* Engine = asCreateScriptEngine();
		ASSERT_THAT(IsNotNull(Engine));
		ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
		AS_NAMESPACE_QUALIFIER asCEngineCompileRegistration Registration(*static_cast<asCScriptEngine*>(Engine));
		ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asERegistrationResult::Succeeded, Registration.Register(MoveTemp(Sets), *Output)));
		asCModule* Module = static_cast<asCModule*>(Engine->GetModule("Main.as"));
		ASSERT_THAT(IsNotNull(Module));
		ASSERT_THAT(AreEqual(asUINT(1), Engine->GetModuleCount()));
		ASSERT_THAT(AreEqual(asUINT(0), Module->GetFunctionCount()));
		ASSERT_THAT(AreEqual(asUINT(0), Module->GetObjectTypeCount()));
		Module->Discard();
		ASSERT_THAT(IsNull(Engine->GetModule("Main.as")));
		ASSERT_THAT(IsTrue(Module->discarded));
		ASSERT_THAT(AreEqual(asUINT(1), Engine->GetModuleCount()));
	}

	void CompileOutputReportsClassName()
	{
		FInput Input(TEXT("class Widget { int A; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), Input.DescribeFailure(Builder)));
		const asCCompileOutput* Output = Builder.GetCompileOutput();
		ASSERT_THAT(IsNotNull(Output));
		ASSERT_THAT(IsTrue(Output->GetDefinitionOutput().GetModules().Num() > 0));
		ASSERT_THAT(IsTrue(Output->GetDefinitionOutput().GetModules()[0]->Classes.Num() > 0));
		ASSERT_THAT(AreEqual(FString(TEXT("Widget")), Output->GetDefinitionOutput().GetModules()[0]->Classes[0]->ClassName));
	}

	void CompileOutputLeavesScriptTypeNull()
	{
		FInput Input(TEXT("class Widget { int A; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), Input.DescribeFailure(Builder)));
		const asCCompileOutput* Output = Builder.GetCompileOutput();
		ASSERT_THAT(IsNotNull(Output));
		const TSharedRef<FAngelscriptClassDesc>& Class = Output->GetDefinitionOutput().GetModules()[0]->Classes[0];
		ASSERT_THAT(IsNull(Class->ScriptType));
		ASSERT_THAT(IsNull(Output->GetDefinitionOutput().GetModules()[0]->ScriptModule));
		for (const TSharedRef<FAngelscriptFunctionDesc>& Method : Class->Methods)
		{
			ASSERT_THAT(IsNull(Method->ScriptFunction));
		}
	}

	void ProjectedUStructSurvivesDefinitionsFrozen()
	{
		FInput Input(TEXT("USTRUCT() struct FPoint { UPROPERTY() int X; };"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), Input.DescribeFailure(Builder)));
		const asCCompileOutput* Output = Builder.GetCompileOutput();
		ASSERT_THAT(IsNotNull(Output));
		ASSERT_THAT(IsTrue(Output->GetDefinitionOutput().GetModules().Num() > 0));
		ASSERT_THAT(IsTrue(Output->GetDefinitionOutput().GetModules()[0]->Classes.Num() > 0));
		const TSharedRef<FAngelscriptClassDesc>& Class = Output->GetDefinitionOutput().GetModules()[0]->Classes[0];
		ASSERT_THAT(AreEqual(FString(TEXT("FPoint")), Class->ClassName));
		ASSERT_THAT(IsTrue(Class->bIsStruct));
		ASSERT_THAT(AreEqual(1, Class->Properties.Num()));
		ASSERT_THAT(AreEqual(FString(TEXT("X")), Class->Properties[0]->PropertyName));
		ASSERT_THAT(IsNull(Class->ScriptType));
	}

	void ProjectedUStructSurvivesByteCodeEmitted()
	{
		FInput Input(TEXT("USTRUCT() struct FPoint { UPROPERTY() int X; };"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), Input.DescribeFailure(Builder)));
		const asCCompileOutput* Output = Builder.GetCompileOutput();
		ASSERT_THAT(IsNotNull(Output));
		const TSharedRef<FAngelscriptClassDesc>& Class = Output->GetDefinitionOutput().GetModules()[0]->Classes[0];
		ASSERT_THAT(AreEqual(FString(TEXT("FPoint")), Class->ClassName));
		ASSERT_THAT(IsTrue(Class->bIsStruct));
		ASSERT_THAT(AreEqual(1, Class->Properties.Num()));
		ASSERT_THAT(AreEqual(FString(TEXT("X")), Class->Properties[0]->PropertyName));
		ASSERT_THAT(IsNull(Class->ScriptType));
	}

	void CompileOutputHasNoTypeInfo()
	{
		FInput Input(TEXT("class Widget { int A; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), Input.DescribeFailure(Builder)));
		ASSERT_THAT(IsNotNull(Builder.GetCompileOutput()));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		ASSERT_THAT(IsNotNull(Set.Get()));
		ASSERT_THAT(IsNotNull(Set->FindType("Widget")));
	}

	void CompileOutputTakeMovesBag()
	{
		FInput Input(TEXT("class Widget { int A; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), Input.DescribeFailure(Builder)));
		TUniquePtr<asCCompileOutput> Output = Builder.TakeCompileOutput();
		ASSERT_THAT(IsNotNull(Output.Get()));
		ASSERT_THAT(IsNull(Builder.GetCompileOutput()));
	}

	void CompileOutputFailedKeepsDiagnostics()
	{
		FInput Input(TEXT("class {"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsFalse(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)));
		const asCCompileOutput* Output = Builder.GetCompileOutput();
		ASSERT_THAT(IsNotNull(Output));
		ASSERT_THAT(IsTrue(Output->GetDiagnostics().Num() > 0));
		ASSERT_THAT(IsNull(Builder.TakeDefinitions().Get()));
	}

	void EmitWritesStableOnFunction()
	{
		FInput Input(TEXT("int Identity(int V) { return V; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ByteCodeEmitted), Input.DescribeFailure(Builder)));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		ASSERT_THAT(IsNotNull(Set.Get()));
		asCScriptFunction* Identity = FInput::FindNamedFunction(*Set, "Identity");
		ASSERT_THAT(IsNotNull(Identity));
		ASSERT_THAT(IsTrue(Identity->GetStableByteCode().Num() > 0));
	}

	void RunThroughDefaultEmits()
	{
		FInput Input(TEXT("int Identity(int V) { return V; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), Input.DescribeFailure(Builder)));
		ASSERT_THAT(IsTrue(Builder.GetStage() == AS_NAMESPACE_QUALIFIER asEBuilderStage::ByteCodeEmitted));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		ASSERT_THAT(IsNotNull(Set.Get()));
		asCScriptFunction* Identity = FInput::FindNamedFunction(*Set, "Identity");
		ASSERT_THAT(IsNotNull(Identity));
		ASSERT_THAT(IsTrue(Identity->GetStableByteCode().Num() > 0));
	}

	void EmitWithoutEngine()
	{
		FInput Input(TEXT("int Identity(int V) { return V; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), Input.DescribeFailure(Builder)));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		asCScriptFunction* Identity = FInput::FindNamedFunction(*Set, "Identity");
		ASSERT_THAT(IsNotNull(Identity));
		ASSERT_THAT(IsNull(Identity->GetEngine()));
		ASSERT_THAT(IsTrue(Identity->GetStableByteCode().Num() > 0));
	}

	void EmitNativeSystemEmptyStable()
	{
		TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context =
			MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		TUniquePtr<asCDefinitions> Set = asCDefinitions::Create();
		ASSERT_THAT(IsTrue(Set->SetIdentityContext(Context) == asEDefinitionResult::Succeeded));
		asSFunctionIdentityDescriptor Identity;
		Identity.StableScope = TEXT("compile-lifecycle");
		Identity.Name = TEXT("NativeAdd");
		Identity.Kind = asEFunctionIdentityKind::Global;
		Context->InternPrimitiveTypeUse(asEPrimitiveType::Int32, Identity.ReturnType);
		asSStableKey Key;
		ASSERT_THAT(IsTrue(Context->GetIdentityRegistry().InternFunction(Identity, Key) == asETypeIdentityStatus::Succeeded));
		asCScriptFunction* Native = nullptr;
		ASSERT_THAT(IsTrue(Set->CreateFunction(Key, "NativeAdd", "", asFUNC_SYSTEM, Native) == asEDefinitionResult::Succeeded));
		ASSERT_THAT(IsNotNull(Native));
		ASSERT_THAT(IsTrue(Native->GetStableByteCode().Num() == 0));
	}

	void EmitStopAtFrozenSkipsStable()
	{
		FInput Input(TEXT("int Identity(int V) { return V; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen), Input.DescribeFailure(Builder)));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		asCScriptFunction* Identity = FInput::FindNamedFunction(*Set, "Identity");
		ASSERT_THAT(IsNotNull(Identity));
		ASSERT_THAT(IsTrue(Identity->GetStableByteCode().Num() == 0));
	}

	void RegisterInstallsEngineAndTypeId()
	{
		FInput Input(TEXT("class Unit { int Value; int Get() { return Value; } }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), Input.DescribeFailure(Builder)));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		asCTypeInfo* Unit = Set->FindType("Unit");
		ASSERT_THAT(IsNotNull(Unit));
		asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
		ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
		asCEngineCompileRegistration Registration(*Engine);
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(Set));
		ASSERT_THAT(IsTrue(Registration.Register(MoveTemp(Units)) == asERegistrationResult::Succeeded));
		ASSERT_THAT(IsTrue(Unit->GetEngine() == Engine));
		ASSERT_THAT(IsTrue(Unit->GetTypeId() > asTYPEID_LAST_PRIMITIVE));
		ASSERT_THAT(IsNull(Engine->GetModule("Main.as")));
	}

	void RegisterCreatesPerFileModules()
	{
		FInput Input(TArray<TPair<FString, FString>>{
			{TEXT("First.as"), TEXT("class First {}")},
			{TEXT("Second.as"), TEXT("class Second {}")}});
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), Input.DescribeFailure(Builder)));
		const asCCompileOutput* Output = Builder.GetCompileOutput();
		ASSERT_THAT(IsNotNull(Output));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		asCTypeInfo* First = Set->FindType("First");
		asCTypeInfo* Second = Set->FindType("Second");
		ASSERT_THAT(IsNotNull(First));
		ASSERT_THAT(IsNotNull(Second));
		asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
		ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
		asCEngineCompileRegistration Registration(*Engine);
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(Set));
		ASSERT_THAT(IsTrue(Registration.Register(MoveTemp(Units), *Output) == asERegistrationResult::Succeeded));
		asIScriptModule* FirstModule = Engine->GetModule("First.as");
		asIScriptModule* SecondModule = Engine->GetModule("Second.as");
		ASSERT_THAT(IsNotNull(FirstModule));
		ASSERT_THAT(IsNotNull(SecondModule));
		ASSERT_THAT(IsTrue(FirstModule != SecondModule));
		ASSERT_THAT(IsTrue(Engine->GetModuleCount() >= 2));
		ASSERT_THAT(IsTrue(First->module == FirstModule));
		ASSERT_THAT(IsTrue(Output->GetDefinitionOutput().GetModules()[0]->ScriptModule == FirstModule
			|| Output->GetDefinitionOutput().GetModules()[1]->ScriptModule == FirstModule));
		ASSERT_THAT(IsNull(Engine->GetModule("Other.as")));
		ASSERT_THAT(IsNotNull(Engine->GetModule("First.as")));
		ASSERT_THAT(IsNotNull(Engine->GetModule("Second.as")));
	}

	void RegisterCompiledDefinitionsForwardsOutput()
	{
		FInput Input(TArray<TPair<FString, FString>>{
			{TEXT("First.as"), TEXT("class First {}")},
			{TEXT("Second.as"), TEXT("class Second {}")}});
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), Input.DescribeFailure(Builder)));
		asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
		ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
		ASSERT_THAT(IsTrue(RegisterCompiledDefinitions(*Engine, Builder) == asERegistrationResult::Succeeded));
		ASSERT_THAT(IsNotNull(Engine->GetModule("First.as")));
	}

	void RegisterWritesRuntimeBytecode()
	{
		FInput Input(TEXT("class Unit { int Value; int Get() { return Value; } }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), Input.DescribeFailure(Builder)));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		asCScriptFunction* Get = FInput::FindNamedFunction(*Set, "Get");
		ASSERT_THAT(IsNotNull(Get));
		asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
		ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
		asCEngineCompileRegistration Registration(*Engine);
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(Set));
		ASSERT_THAT(IsTrue(Registration.Register(MoveTemp(Units)) == asERegistrationResult::Succeeded));
		asUINT Length = 0;
		Get->GetByteCode(&Length);
		ASSERT_THAT(IsTrue(Length > 0));
	}

	void PrepareBeforeRegisterReturnsNoFunction()
	{
		FInput Input(TEXT("int Identity(int V) { return V; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), Input.DescribeFailure(Builder)));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		asCScriptFunction* Identity = FInput::FindNamedFunction(*Set, "Identity");
		ASSERT_THAT(IsNotNull(Identity));
		asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
		ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
		asIScriptContext* Context = Engine->CreateContext();
		ON_SCOPE_EXIT { if (Context) Context->Release(); };
		ASSERT_THAT(IsTrue(Context->Prepare(Identity) == asINVALID_ARG));
	}

	void PrepareAfterRegisterExecutes()
	{
		FInput Input(TEXT("int Identity(int V) { return V; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), Input.DescribeFailure(Builder)));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		asCScriptFunction* Identity = FInput::FindNamedFunction(*Set, "Identity");
		ASSERT_THAT(IsNotNull(Identity));
		asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
		ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
		asCEngineCompileRegistration Registration(*Engine);
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(Set));
		ASSERT_THAT(IsTrue(Registration.Register(MoveTemp(Units)) == asERegistrationResult::Succeeded));
		asIScriptContext* Context = Engine->CreateContext();
		ON_SCOPE_EXIT { if (Context) Context->Release(); };
		ASSERT_THAT(IsTrue(Context->Prepare(Identity) >= 0, TEXT("Prepare after Register")));
		Context->SetArgDWord(0, 7);
		ASSERT_THAT(IsTrue(Context->Execute() == asEXECUTION_FINISHED));
		ASSERT_THAT(IsTrue(Context->GetReturnDWord() == 7));
	}

	void RegisterAllOrNothing()
	{
		FInput FirstInput(TEXT("class Unit { int Value; }"));
		asCBuilder FirstBuilder(FirstInput.Sources, FirstInput.Options);
		ASSERT_THAT(IsTrue(FirstBuilder.RunThrough(), FirstInput.DescribeFailure(FirstBuilder)));
		TUniquePtr<asCDefinitions> FirstSet = FirstBuilder.TakeDefinitions();
		FInput SecondInput(TEXT("class Unit { int Other; }"));
		asCBuilder SecondBuilder(SecondInput.Sources, SecondInput.Options);
		ASSERT_THAT(IsTrue(SecondBuilder.RunThrough(), SecondInput.DescribeFailure(SecondBuilder)));
		TUniquePtr<asCDefinitions> SecondSet = SecondBuilder.TakeDefinitions();
		asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
		ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
		asITypeInfo* Existing = Engine->GetTypeInfoByName("$obj");
		ASSERT_THAT(IsNotNull(Existing));
		asCEngineCompileRegistration Registration(*Engine);
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(FirstSet));
		Units.Add(MoveTemp(SecondSet));
		ASSERT_THAT(IsTrue(Registration.Register(MoveTemp(Units)) != asERegistrationResult::Succeeded));
		ASSERT_THAT(IsNull(Engine->FindType("", "Unit")));
		ASSERT_THAT(IsTrue(Engine->GetTypeInfoByName("$obj") == Existing));
	}

	void RegisterDoesNotUseImage()
	{
		FInput Input(TEXT("int Identity(int V) { return V; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), Input.DescribeFailure(Builder)));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
		ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
		asCEngineCompileRegistration Registration(*Engine);
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(Set));
		ASSERT_THAT(IsTrue(Registration.Register(MoveTemp(Units)) == asERegistrationResult::Succeeded));
	}

	void DefinitionSetOwnsWithoutImage()
	{
		TUniquePtr<asCDefinitions> Set = MakeUnique<asCDefinitions>();
		asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("compile-lifecycle");
		Descriptor.Name = TEXT("OwnedNode");
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context =
			MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		ASSERT_THAT(IsTrue(Set->SetIdentityContext(Context) == asEDefinitionResult::Succeeded));
		asSStableKey Key;
		ASSERT_THAT(IsTrue(Context->GetIdentityRegistry().InternNominalType(Descriptor, Key) == asETypeIdentityStatus::Succeeded));
		asCObjectType* Owned = nullptr;
		ASSERT_THAT(IsTrue(Set->CreateObjectType(Key, "OwnedNode", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Owned) == asEDefinitionResult::Succeeded));
		ASSERT_THAT(IsNotNull(Owned));
		ASSERT_THAT(IsTrue(Set->FindType("OwnedNode") == Owned));
		ASSERT_THAT(IsTrue(Set->GetTypes().Num() >= 1));
		ASSERT_THAT(IsTrue(Owned->GetDefinitions() == Set.Get()));
		ASSERT_THAT(IsNull(Owned->GetEngine()));
		ASSERT_THAT(IsTrue(Owned->GetTypeId() == -1));
	}

	void ConsumerFillsSetNotImage()
	{
		FInput Input(TEXT("class Node { Node@ Next; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified), Input.DescribeFailure(Builder)));
		auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Builder.GetCompilationSession());
		ASSERT_THAT(IsTrue(Result.Succeeded()));
		ASSERT_THAT(IsNotNull(Result.Definitions.Get()));
		asCTypeInfo* Node = Result.Definitions->FindType("Node");
		ASSERT_THAT(IsNotNull(Node));
		ASSERT_THAT(IsTrue(Node->GetDefinitions() == Result.Definitions.Get()));
		ASSERT_THAT(IsNull(Node->GetEngine()));
		ASSERT_THAT(IsTrue(Node->GetTypeId() == -1));
	}

	void RegistrationInstallsWithoutRegisterMetadataImage()
	{
		FInput Input(TEXT("int Identity(int V) { return V; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), Input.DescribeFailure(Builder)));
		TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
		asCScriptFunction* Identity = FInput::FindNamedFunction(*Set, "Identity");
		ASSERT_THAT(IsNotNull(Identity));
		asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
		ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
		asCEngineCompileRegistration Registration(*Engine);
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(Set));
		ASSERT_THAT(IsTrue(Registration.Register(MoveTemp(Units)) == asERegistrationResult::Succeeded));
		asIScriptContext* Context = Engine->CreateContext();
		ON_SCOPE_EXIT { if (Context) Context->Release(); };
		ASSERT_THAT(IsTrue(Context->Prepare(Identity) >= 0));
		Context->SetArgDWord(0, 7);
		ASSERT_THAT(IsTrue(Context->Execute() == asEXECUTION_FINISHED));
		ASSERT_THAT(IsTrue(Context->GetReturnDWord() == 7));
	}
};

TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.TakeSetReportsNullEngine", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.TakeSetReportsNullEngine();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.TakeSetMovesUniquePtr", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.TakeSetMovesUniquePtr();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.TakeSetSecondBuilderResolvesFirst", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.TakeSetSecondBuilderResolvesFirst();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.TakeSetDestroyDeletesTypes", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.TakeSetDestroyDeletesTypes();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.TakeSetFailedRunThroughYieldsNothing", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.TakeSetFailedRunThroughYieldsNothing();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.TakeSetMutableDependencyRejected", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.TakeSetMutableDependencyRejected();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.EmptyCompileOutputRetainsModuleIdentityAndSourceAnchor", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.EmptyCompileOutputRetainsModuleIdentityAndSourceAnchor();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.EmptyCompileOutputRegistersAndDiscardsItsModule", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.EmptyCompileOutputRegistersAndDiscardsItsModule();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.CompileOutputReportsClassName", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.CompileOutputReportsClassName();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.CompileOutputLeavesScriptTypeNull", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.CompileOutputLeavesScriptTypeNull();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.ProjectedUStructSurvivesDefinitionsFrozen", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.ProjectedUStructSurvivesDefinitionsFrozen();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.ProjectedUStructSurvivesByteCodeEmitted", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.ProjectedUStructSurvivesByteCodeEmitted();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.CompileOutputHasNoTypeInfo", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.CompileOutputHasNoTypeInfo();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.CompileOutputTakeMovesBag", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.CompileOutputTakeMovesBag();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.CompileOutputFailedKeepsDiagnostics", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.CompileOutputFailedKeepsDiagnostics();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.EmitWritesStableOnFunction", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.EmitWritesStableOnFunction();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.RunThroughDefaultEmits", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.RunThroughDefaultEmits();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.EmitWithoutEngine", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.EmitWithoutEngine();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.EmitNativeSystemEmptyStable", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.EmitNativeSystemEmptyStable();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.EmitStopAtFrozenSkipsStable", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.EmitStopAtFrozenSkipsStable();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.RegisterInstallsEngineAndTypeId", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.RegisterInstallsEngineAndTypeId();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.RegisterCreatesPerFileModules", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.RegisterCreatesPerFileModules();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.RegisterCompiledDefinitionsForwardsOutput", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.RegisterCompiledDefinitionsForwardsOutput();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.RegisterWritesRuntimeBytecode", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.RegisterWritesRuntimeBytecode();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.PrepareBeforeRegisterReturnsNoFunction", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.PrepareBeforeRegisterReturnsNoFunction();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.PrepareAfterRegisterExecutes", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.PrepareAfterRegisterExecutes();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.RegisterAllOrNothing", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.RegisterAllOrNothing();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.RegisterDoesNotUseImage", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.RegisterDoesNotUseImage();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.DefinitionSetOwnsWithoutImage", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.DefinitionSetOwnsWithoutImage();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.ConsumerFillsSetNotImage", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.ConsumerFillsSetNotImage();
}
TEST_CASE("AngelscriptBind.NativeEngine.CompileLifecycle.RegistrationInstallsWithoutRegisterMetadataImage", "[NativeEngine][CompileLifecycle]")
{
	FBindFixture_CompileLifecycleTests_CompileLifecycle_0 FixtureInstance;
	FixtureInstance.RegistrationInstallsWithoutRegisterMetadataImage();
}


#endif
