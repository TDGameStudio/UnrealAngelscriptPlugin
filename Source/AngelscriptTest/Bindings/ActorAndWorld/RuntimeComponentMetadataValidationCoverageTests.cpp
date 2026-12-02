#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Framework/RuntimeComponentMetadataValidationTestTypes.h"
#include "ClassGenerator/ASClass.h"
#include "Components/ActorTestSpawner.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ComponentMetadataValidationCoveragePrivate
{
	inline bool IsInlineASWhitespace(const TCHAR Character)
	{
		return Character == TEXT(' ') || Character == TEXT('\t') || Character == TEXT('\r');
	}

	inline bool IsInlineASWhitespaceOnlyLine(const FString& Line)
	{
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				return false;
			}
		}

		return true;
	}

	inline int32 CountInlineASIndent(const FString& Line)
	{
		int32 Count = 0;
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				break;
			}

			++Count;
		}

		return Count;
	}

	inline FString NormalizeInlineASSource(const TCHAR* Source)
	{
		if (Source == nullptr)
		{
			return FString();
		}

		FString Text(Source);
		Text.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		Text.ReplaceInline(TEXT("\r"), TEXT("\n"));

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines[0]))
		{
			Lines.RemoveAt(0, 1, EAllowShrinking::No);
		}
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines.Last()))
		{
			Lines.Pop(EAllowShrinking::No);
		}

		int32 CommonIndent = MAX_int32;
		for (const FString& Line : Lines)
		{
			if (!IsInlineASWhitespaceOnlyLine(Line))
			{
				CommonIndent = FMath::Min(CommonIndent, CountInlineASIndent(Line));
			}
		}
		if (CommonIndent == MAX_int32)
		{
			CommonIndent = 0;
		}

		FString Result;
		for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			FString Line = Lines[LineIndex];
			if (!IsInlineASWhitespaceOnlyLine(Line) && CommonIndent > 0)
			{
				Line.RightChopInline(CommonIndent, EAllowShrinking::No);
			}

			if (LineIndex > 0)
			{
				Result += TEXT("\n");
			}
			Result += Line;
		}

		return Result;
	}

    struct FAngelscriptCompileTraceDiagnosticSummary
    {
        FString Section;int32 Row=0;int32 Column=0;
        bool bIsError=false;bool bIsInfo=false;FString Message;
    };
    struct FAngelscriptCompileTraceSummary
    {
        ECompileResult CompileResult=ECompileResult::Error;
        TArray<FString> ModuleNames;
        TArray<FAngelscriptCompileTraceDiagnosticSummary> Diagnostics;
    };
    struct FCurrentComponentValidationRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentComponentValidationRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            UAngelscriptVerifyClassPlainActorComponent::StaticClass();
            UAngelscriptVerifyClassAbstractSceneComponent::StaticClass();
            UAngelscriptVerifyClassNotSpawnableSceneComponent::StaticClass();
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ComponentValidationSeed"),TEXT("ComponentValidationSeed.as"),TEXT("int ComponentValidationSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static bool CompileModuleWithSummary(FCurrentComponentValidationRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& OriginalFilename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressLogs)
    {
        Summary=FAngelscriptCompileTraceSummary();
        if(!Fixture||Type!=ECompileType::FullReload||!Fixture->Runtime.Test.TestTrue(TEXT("Original component validation requests preprocessing"),UsePreprocessor))return false;
        auto& Test=Fixture->Runtime.Test;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture->Runtime.CompiledOwner->GetScriptEngine());
        if(!Test.TestNotNull(TEXT("Component validation retains explicit owning Engine"),Owner))return false;
        Owner->ResetDiagnostics();
        const FString Path=Fixture->Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture->Runtime.CompileIndex)/(ModuleName.ToString()+TEXT(".as"));
        Test.AddInfo(FString::Printf(TEXT("Original component validation filename=%s;actual disk module=%s"),*OriginalFilename,*Path));
        if(!Test.TestTrue(TEXT("Original component validation source stays in current Runtime scratch root"),FPaths::IsUnderDirectory(Path,Fixture->Runtime.Root))
            ||!Test.TestTrue(TEXT("Complete original component validation source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return false;
        const auto PreviousVerbosity=Angelscript.GetVerbosity();if(SuppressLogs)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
        ON_SCOPE_EXIT{if(SuppressLogs)Angelscript.SetVerbosity(PreviousVerbosity);};
        const bool Applied=Fixture->Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
        Summary.CompileResult=Applied?ECompileResult::FullyHandled:ECompileResult::Error;
        for(const auto& Active:Owner->GetActiveModules())Summary.ModuleNames.Add(Active->ModuleName);
        for(const auto& Pair:Owner->Diagnostics)for(const auto& D:Pair.Value.Diagnostics)
        {FAngelscriptCompileTraceDiagnosticSummary Item;Item.Section=Pair.Key;Item.Row=D.Row;Item.Column=D.Column;Item.bIsError=D.bIsError;Item.bIsInfo=D.bIsInfo;Item.Message=D.Message;Summary.Diagnostics.Add(MoveTemp(Item));}
        if(Summary.Diagnostics.IsEmpty()&&!Fixture->Runtime.CompiledOwner->GetDiagnostic().IsEmpty())
        {FAngelscriptCompileTraceDiagnosticSummary Item;Item.Section=Path;Item.Message=Fixture->Runtime.CompiledOwner->GetDiagnostic();Item.bIsError=!Applied;Summary.Diagnostics.Add(MoveTemp(Item));}
        return Applied;
    }

UClass* FindGeneratedClass(FAngelscriptEngine* Engine, FName ClassName)
{
	if (Engine == nullptr)
	{
		return nullptr;
	}

	UPackage* Package = Engine->GetPackageInstance();
	if (Package == nullptr)
	{
		return nullptr;
	}

	const FString ClassNameStr = ClassName.ToString();
	if (UClass* Found = FindObject<UClass>(Package, *ClassNameStr))
	{
		if (UASClass* ScriptClass = Cast<UASClass>(Found))
		{
			return ScriptClass->GetMostUpToDateClass();
		}
		return Found;
	}

	if (ClassNameStr.Len() >= 2 && (ClassNameStr[0] == TEXT('U') || ClassNameStr[0] == TEXT('A')) && FChar::IsUpper(ClassNameStr[1]))
	{
		if (UClass* Found = FindObject<UClass>(Package, *ClassNameStr.Mid(1)))
		{
			if (UASClass* ScriptClass = Cast<UASClass>(Found))
			{
				return ScriptClass->GetMostUpToDateClass();
			}
			return Found;
		}
	}

	return nullptr;
}
TEST_CLASS_WITH_FLAGS(ComponentMetadataValidationCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName ValidModuleName = FName(TEXT("ASComponentVerifyClassValid"));
	inline static const FString ValidFilename = FString(TEXT("ASComponentVerifyClassValid.as"));
	inline static const FName ValidActorClassName = FName(TEXT("AComponentVerifyClassValidActor"));

	inline static const FName InvalidAttachParentModuleName = FName(TEXT("ASComponentInvalidAttachParent"));
	inline static const FString InvalidAttachParentFilename = FString(TEXT("ComponentInvalidAttachParent.as"));
	inline static const FName InvalidAttachParentClassName = FName(TEXT("AComponentInvalidAttachParent"));
	inline static const FString InvalidAttachParentDiagnosticFragment = FString(
		TEXT("Attach parent MissingParent does not exist for DefaultComponent Billboard."));

	inline static const FName MissingOverrideTargetModuleName = FName(TEXT("ASComponentMissingOverrideTarget"));
	inline static const FString MissingOverrideTargetFilename = FString(TEXT("ComponentMissingOverrideTarget.as"));
	inline static const FName MissingOverrideTargetBaseClassName = FName(TEXT("ABaseOverrideMissing"));
	inline static const FName MissingOverrideTargetDerivedClassName = FName(TEXT("ADerivedOverrideMissing"));
	inline static const FString MissingOverrideTargetDiagnosticFragment = FString(
		TEXT("OverrideComponent ADerivedOverrideMissing::ReplacementRoot could not find component MissingScene in base class to override."));

	inline static const FName AbstractOverrideModuleName = FName(TEXT("ASComponentVerifyClassAbstractOverride"));
	inline static const FString AbstractOverrideFilename = FString(TEXT("ASComponentVerifyClassAbstractOverride.as"));
	inline static const FName AbstractOverrideDerivedClassName = FName(TEXT("AComponentVerifyClassConcreteMissingOverrideActor"));
	inline static const FName NonSceneParentModuleName = FName(TEXT("ASComponentVerifyClassNonSceneParent"));
	inline static const FString NonSceneParentFilename = FString(TEXT("ASComponentVerifyClassNonSceneParent.as"));
	inline static const FName NonSceneParentClassName = FName(TEXT("AComponentVerifyClassNonSceneParentActor"));
	inline static const FName EditorOnlyParentModuleName = FName(TEXT("ASComponentVerifyClassEditorOnlyParent"));
	inline static const FString EditorOnlyParentFilename = FString(TEXT("ASComponentVerifyClassEditorOnlyParent.as"));
	inline static const FName EditorOnlyParentClassName = FName(TEXT("AComponentVerifyClassEditorOnlyParentActor"));
	inline static const FString EditorOnlyParentDiagnosticFragment = FString(
		TEXT("Non-Editor DefaultComponent RuntimeBillboard cannot be attached to Editor-Only attach parent EditorParent."));

	inline static const FName EditorOnlyRootModuleName = FName(TEXT("ASComponentVerifyClassEditorOnlyRoot"));
	inline static const FString EditorOnlyRootFilename = FString(TEXT("ASComponentVerifyClassEditorOnlyRoot.as"));
	inline static const FName EditorOnlyRootClassName = FName(TEXT("AComponentVerifyClassEditorOnlyRootActor"));
	inline static const FString EditorOnlyRootDiagnosticFragment = FString(
		TEXT("Editor-Only DefaultComponent EditorRoot cannot be the RootComponent of non-editor actor AComponentVerifyClassEditorOnlyRootActor."));

	inline static const FName NotSpawnableModuleName = FName(TEXT("ASComponentVerifyClassNotSpawnable"));
	inline static const FString NotSpawnableFilename = FString(TEXT("ASComponentVerifyClassNotSpawnable.as"));
	inline static const FName NotSpawnableClassName = FName(TEXT("AComponentVerifyClassNotSpawnableActor"));
	inline static const FName DeprecatedModuleName = FName(TEXT("ASComponentVerifyClassDeprecated"));
	inline static const FString DeprecatedFilename = FString(TEXT("ASComponentVerifyClassDeprecated.as"));
	inline static const FName DeprecatedClassName = FName(TEXT("AComponentVerifyClassDeprecatedActor"));
	inline static const FString DeprecatedDiagnosticFragment = FString(TEXT("is deprecated"));

	inline static const FName DeveloperOnlyBypassModuleName = FName(TEXT("Dev.ASComponentVerifyClassDeveloperOnlyBypass"));
	inline static const FString DeveloperOnlyBypassFilename = FString(TEXT("Dev.ASComponentVerifyClassDeveloperOnlyBypass.as"));
	inline static const FName DeveloperOnlyBypassClassName = FName(TEXT("AComponentVerifyClassDeveloperOnlyBypassActor"));
	inline static const FString DeveloperOnlyBypassDiagnosticFragment = FString(
		TEXT("Editor-Only DefaultComponent EditorRoot cannot be the RootComponent of non-editor actor AComponentVerifyClassDeveloperOnlyBypassActor."));

	struct FCompileObservation
	{
		bool bCompiled = false;
		FAngelscriptCompileTraceSummary Summary;
	};

	static FCompileObservation CompileCase(
        FCurrentComponentValidationRuntime& Fixture,
		FAngelscriptEngine& Engine,
		const FName ModuleName,
		const FString& Filename,
		const FString& ScriptSource)
	{
		FCompileObservation Observation;
		Observation.bCompiled = CompileModuleWithSummary(
            &Fixture,
			ECompileType::FullReload,
			ModuleName,
			Filename,
			ScriptSource,
			true,
			Observation.Summary,
			true);
		return Observation;
	}

	static const FAngelscriptCompileTraceDiagnosticSummary* FindDiagnosticContaining(
		const TArray<FAngelscriptCompileTraceDiagnosticSummary>& Diagnostics,
		const FString& Fragment,
		const bool bExpectedError)
	{
		return Diagnostics.FindByPredicate(
			[&Fragment, bExpectedError](const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic)
			{
				return Diagnostic.bIsError == bExpectedError && Diagnostic.Message.Contains(Fragment);
			});
	}

	static bool HasErrorDiagnostic(const TArray<FAngelscriptCompileTraceDiagnosticSummary>& Diagnostics)
	{
		return Diagnostics.ContainsByPredicate(
			[](const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic)
			{
				return Diagnostic.bIsError;
			});
	}

	static FString DescribeCompileObservation(const FCompileObservation& Observation)
	{
		FString DiagnosticsText;
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Observation.Summary.Diagnostics)
		{
			DiagnosticsText += FString::Printf(
				TEXT("[%s:%d:%d:%s:%s]"),
				*Diagnostic.Section,
				Diagnostic.Row,
				Diagnostic.Column,
				Diagnostic.bIsError ? TEXT("error") : Diagnostic.bIsInfo ? TEXT("info") : TEXT("warning"),
				*Diagnostic.Message);
		}

		return FString::Printf(
			TEXT("compiled=%s result=%d modules=[%s] diagnostics=%d %s"),
			Observation.bCompiled ? TEXT("true") : TEXT("false"),
			static_cast<int32>(Observation.Summary.CompileResult),
			*FString::Join(Observation.Summary.ModuleNames, TEXT(",")),
			Observation.Summary.Diagnostics.Num(),
			*DiagnosticsText);
	}

	static bool IsHandledResult(const ECompileResult CompileResult)
	{
		return CompileResult == ECompileResult::FullyHandled || CompileResult == ECompileResult::PartiallyHandled;
	}

	static const UASClass::FDefaultComponent* FindDefaultComponentEntryByName(const UASClass* ScriptClass, FName ComponentName)
	{
		if (ScriptClass == nullptr)
		{
			return nullptr;
		}

		return ScriptClass->DefaultComponents.FindByPredicate(
			[ComponentName](const UASClass::FDefaultComponent& Entry)
			{
				return Entry.ComponentName == ComponentName;
			});
	}

public:
	TEST_METHOD(ValidRootAndAttachedSceneComponentsPublishMetadata)
	{
        FCurrentComponentValidationRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Component validation fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AComponentVerifyClassValidActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent RootScene;

				UPROPERTY(DefaultComponent, Attach = RootScene)
				UBillboardComponent Billboard;
			}
			)AS"));

		const FCompileObservation Observation = CompileCase(Runtime, Engine, ValidModuleName, ValidFilename, ScriptSource);
		UASClass* ActorClass = Cast<UASClass>(FindGeneratedClass(&Engine, ValidActorClassName));
		ASSERT_THAT(IsTrue(Observation.bCompiled, TEXT("Valid component metadata should compile")));
		ASSERT_THAT(IsTrue(IsHandledResult(Observation.Summary.CompileResult), TEXT("Valid component metadata should report a handled compile result")));
		ASSERT_THAT(IsFalse(HasErrorDiagnostic(Observation.Summary.Diagnostics), TEXT("Valid component metadata should not emit error diagnostics")));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("Valid component metadata should publish the actor class")));
		if (ActorClass == nullptr)
		{
			return;
		}

		const UASClass::FDefaultComponent* RootEntry = FindDefaultComponentEntryByName(ActorClass, TEXT("RootScene"));
		const UASClass::FDefaultComponent* BillboardEntry = FindDefaultComponentEntryByName(ActorClass, TEXT("Billboard"));
		ASSERT_THAT(IsNotNull(RootEntry, TEXT("Valid component metadata should retain the root component entry")));
		ASSERT_THAT(IsNotNull(BillboardEntry, TEXT("Valid component metadata should retain the attached component entry")));
		if (RootEntry == nullptr || BillboardEntry == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(RootEntry->bIsRoot, TEXT("Valid component metadata should mark RootScene as root")));
		ASSERT_THAT(IsTrue(RootEntry->Attach.IsNone(), TEXT("Valid component metadata should leave RootScene unattached")));
		ASSERT_THAT(AreEqual(FName(TEXT("RootScene")), BillboardEntry->Attach, TEXT("Valid component metadata should attach Billboard to RootScene")));
	}
	TEST_METHOD(InvalidAttachParentFailsClosed)
	{
        FCurrentComponentValidationRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Component validation fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UComponentInvalidAttachParentRoot : USceneComponent
			{
			}

			UCLASS()
			class AComponentInvalidAttachParent : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UComponentInvalidAttachParentRoot RootScene;

				UPROPERTY(DefaultComponent, Attach = MissingParent)
				UBillboardComponent Billboard;
			}
			)AS"));

		const FCompileObservation Observation = CompileCase(Runtime, Engine, InvalidAttachParentModuleName, InvalidAttachParentFilename, ScriptSource);
		const TSharedPtr<FAngelscriptModuleDesc> FailedModuleRecord =
			Engine.GetModuleByModuleName(InvalidAttachParentModuleName.ToString());

		ASSERT_THAT(IsFalse(Observation.bCompiled, TEXT("Invalid attach-parent metadata should fail compilation instead of silently succeeding")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Observation.Summary.CompileResult, TEXT("Invalid attach-parent metadata should surface an error compile result")));
		ASSERT_THAT(IsNotNull(
			FindDiagnosticContaining(Observation.Summary.Diagnostics, InvalidAttachParentDiagnosticFragment, true),
			TEXT("Invalid attach-parent metadata should report the missing attach-parent diagnostic")));
		ASSERT_THAT(IsNull(FindGeneratedClass(&Engine, InvalidAttachParentClassName), TEXT("Invalid attach-parent metadata should not publish the generated actor class after failure")));
		ASSERT_THAT(IsTrue(!FailedModuleRecord.IsValid(), TEXT("Invalid attach-parent metadata should not publish a module record after failure")));
	}
	TEST_METHOD(MissingOverrideTargetFailsClosed)
	{
        FCurrentComponentValidationRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Component validation fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UBaseOverrideMissingRoot : USceneComponent
			{
			}

			UCLASS()
			class UDerivedOverrideMissingRoot : UBaseOverrideMissingRoot
			{
			}

			UCLASS()
			class ABaseOverrideMissing : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UBaseOverrideMissingRoot RootScene;
			}

			UCLASS()
			class ADerivedOverrideMissing : ABaseOverrideMissing
			{
				UPROPERTY(OverrideComponent = MissingScene)
				UDerivedOverrideMissingRoot ReplacementRoot;
			}
			)AS"));

		const FCompileObservation Observation = CompileCase(Runtime, Engine, MissingOverrideTargetModuleName, MissingOverrideTargetFilename, ScriptSource);
		const TSharedPtr<FAngelscriptModuleDesc> FailedModuleRecord =
			Engine.GetModuleByModuleName(MissingOverrideTargetModuleName.ToString());

		ASSERT_THAT(IsFalse(Observation.bCompiled, TEXT("Missing override-target metadata should fail compilation instead of silently succeeding")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Observation.Summary.CompileResult, TEXT("Missing override-target metadata should surface an error compile result")));
		ASSERT_THAT(IsNotNull(
			FindDiagnosticContaining(Observation.Summary.Diagnostics, MissingOverrideTargetDiagnosticFragment, true),
			TEXT("Missing override-target metadata should report the missing base-component diagnostic")));
		ASSERT_THAT(IsNull(FindGeneratedClass(&Engine, MissingOverrideTargetDerivedClassName), TEXT("Missing override-target metadata should not publish the derived actor class after failure")));
		ASSERT_THAT(IsTrue(!FailedModuleRecord.IsValid(), TEXT("Missing override-target metadata should not publish a live module record after failure")));
		ASSERT_THAT(IsTrue(
			FindGeneratedClass(&Engine, MissingOverrideTargetBaseClassName) == nullptr || FindGeneratedClass(&Engine, MissingOverrideTargetDerivedClassName) == nullptr,
			TEXT("Missing override-target metadata should not silently publish the broken derived class")));
	}
	TEST_METHOD(AbstractBaseComponentRequiresConcreteOverride)
	{
        FCurrentComponentValidationRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Component validation fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS(Abstract)
			class AComponentVerifyClassAbstractBaseActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UAngelscriptVerifyClassAbstractSceneComponent AbstractRoot;
			}

			UCLASS()
			class AComponentVerifyClassConcreteMissingOverrideActor : AComponentVerifyClassAbstractBaseActor
			{
			}
			)AS"));

		const FCompileObservation Observation = CompileCase(Runtime, Engine, AbstractOverrideModuleName, AbstractOverrideFilename, ScriptSource);
		ASSERT_THAT(IsFalse(Observation.bCompiled, TEXT("Concrete actor inheriting an abstract component should fail without an override")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Observation.Summary.CompileResult, TEXT("Missing abstract-component override should surface an error compile result")));
		ASSERT_THAT(IsTrue(
			HasErrorDiagnostic(Observation.Summary.Diagnostics),
			TEXT("Missing abstract-component override should emit an error diagnostic")));
		ASSERT_THAT(IsNull(FindGeneratedClass(&Engine, AbstractOverrideDerivedClassName), TEXT("Missing abstract-component override should not publish the concrete actor")));
	}
	TEST_METHOD(AttachParentMustBeSceneComponent)
	{
        FCurrentComponentValidationRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Component validation fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AComponentVerifyClassNonSceneParentActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent RootScene;

				UPROPERTY(DefaultComponent)
				UAngelscriptVerifyClassPlainActorComponent PlainParent;

				UPROPERTY(DefaultComponent, Attach = PlainParent)
				UBillboardComponent Billboard;
			}
			)AS"));

		const FCompileObservation Observation = CompileCase(Runtime, Engine, NonSceneParentModuleName, NonSceneParentFilename, ScriptSource);
		ASSERT_THAT(IsFalse(Observation.bCompiled, TEXT("DefaultComponent attach parent should reject non-scene components")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Observation.Summary.CompileResult, TEXT("Non-scene attach parent should surface an error compile result")));
		ASSERT_THAT(IsTrue(
			HasErrorDiagnostic(Observation.Summary.Diagnostics),
			TEXT("Non-scene attach parent should emit an error diagnostic")));
		ASSERT_THAT(IsNull(FindGeneratedClass(&Engine, NonSceneParentClassName), TEXT("Non-scene attach parent should not publish the generated actor")));
	}
#if 0 // Historical publication contract difference: Data/ComponentEditorOnlyPublicationContractHold-20261123.json
	TEST_METHOD(NonEditorComponentCannotAttachToEditorOnlyParent)
	{
        FCurrentComponentValidationRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Component validation fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		TGuardValue<bool> UseEditorScriptsGuard(Engine.bUseEditorScripts, true);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AComponentVerifyClassEditorOnlyParentActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent RootScene;

				#if EDITOR
				UPROPERTY(DefaultComponent, Attach = RootScene)
				USceneComponent EditorParent;
				#endif

				UPROPERTY(DefaultComponent, Attach = EditorParent)
				UBillboardComponent RuntimeBillboard;
			}
			)AS"));

		const FCompileObservation Observation = CompileCase(Runtime, Engine, EditorOnlyParentModuleName, EditorOnlyParentFilename, ScriptSource);
		ASSERT_THAT(IsTrue(Observation.bCompiled, *FString::Printf(
			TEXT("Editor-only parent violation should remain a handled compile with diagnostics; %s"),
			*DescribeCompileObservation(Observation))));
		ASSERT_THAT(IsTrue(IsHandledResult(Observation.Summary.CompileResult), TEXT("Editor-only parent violation should report a handled compile result")));
		ASSERT_THAT(IsNotNull(
			FindDiagnosticContaining(Observation.Summary.Diagnostics, EditorOnlyParentDiagnosticFragment, true),
			TEXT("Editor-only parent violation should report the VerifyClass diagnostic")));
		ASSERT_THAT(IsNotNull(FindGeneratedClass(&Engine, EditorOnlyParentClassName), TEXT("Editor-only parent violation should still publish the generated actor while reporting diagnostics")));
	}
#endif
#if 0 // Historical publication contract difference: Data/ComponentEditorOnlyPublicationContractHold-20261123.json
	TEST_METHOD(EditorOnlyRootRejectedForRuntimeActor)
	{
        FCurrentComponentValidationRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Component validation fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		TGuardValue<bool> UseEditorScriptsGuard(Engine.bUseEditorScripts, true);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AComponentVerifyClassEditorOnlyRootActor : AActor
			{
				#if EDITOR
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent EditorRoot;
				#endif
			}
			)AS"));

		const FCompileObservation Observation = CompileCase(Runtime, Engine, EditorOnlyRootModuleName, EditorOnlyRootFilename, ScriptSource);
		ASSERT_THAT(IsTrue(Observation.bCompiled, *FString::Printf(
			TEXT("Editor-only root violation should remain a handled compile with diagnostics; %s"),
			*DescribeCompileObservation(Observation))));
		ASSERT_THAT(IsTrue(IsHandledResult(Observation.Summary.CompileResult), TEXT("Editor-only root violation should report a handled compile result")));
		ASSERT_THAT(IsNotNull(
			FindDiagnosticContaining(Observation.Summary.Diagnostics, EditorOnlyRootDiagnosticFragment, true),
			TEXT("Editor-only root violation should report the VerifyClass diagnostic")));
		ASSERT_THAT(IsNotNull(FindGeneratedClass(&Engine, EditorOnlyRootClassName), TEXT("Editor-only root violation should still publish the generated actor while reporting diagnostics")));
	}
#endif
	TEST_METHOD(NotAngelscriptSpawnableComponentRejectedAsDefaultComponent)
	{
        FCurrentComponentValidationRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Component validation fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AComponentVerifyClassNotSpawnableActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UAngelscriptVerifyClassNotSpawnableSceneComponent BlockedRoot;
			}
			)AS"));

		const FCompileObservation Observation = CompileCase(Runtime, Engine, NotSpawnableModuleName, NotSpawnableFilename, ScriptSource);
		ASSERT_THAT(IsFalse(Observation.bCompiled, TEXT("NotAngelscriptSpawnable component should be rejected as a DefaultComponent")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Observation.Summary.CompileResult, TEXT("NotAngelscriptSpawnable component should surface an error compile result")));
		ASSERT_THAT(IsTrue(
			HasErrorDiagnostic(Observation.Summary.Diagnostics),
			TEXT("NotAngelscriptSpawnable component should emit an error diagnostic")));
		ASSERT_THAT(IsNull(FindGeneratedClass(&Engine, NotSpawnableClassName), TEXT("NotAngelscriptSpawnable component should not publish the generated actor")));
	}
	TEST_METHOD(DeprecatedComponentWarnsButPublishesActor)
	{
        FCurrentComponentValidationRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Component validation fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS(Deprecated)
			class UComponentVerifyClassDeprecatedSceneComponent : USceneComponent
			{
			}

			UCLASS()
			class AComponentVerifyClassDeprecatedActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UComponentVerifyClassDeprecatedSceneComponent DeprecatedRoot;
			}
			)AS"));

		const FCompileObservation Observation = CompileCase(Runtime, Engine, DeprecatedModuleName, DeprecatedFilename, ScriptSource);
		UClass* ActorClass = FindGeneratedClass(&Engine, DeprecatedClassName);
		ASSERT_THAT(IsTrue(Observation.bCompiled, TEXT("Deprecated component should warn but still compile")));
		ASSERT_THAT(IsTrue(IsHandledResult(Observation.Summary.CompileResult), TEXT("Deprecated component warning should keep a handled compile result")));
		ASSERT_THAT(IsFalse(HasErrorDiagnostic(Observation.Summary.Diagnostics), TEXT("Deprecated component warning should not emit an error diagnostic")));
		ASSERT_THAT(IsNotNull(
			FindDiagnosticContaining(Observation.Summary.Diagnostics, DeprecatedDiagnosticFragment, false),
			TEXT("Deprecated component should emit a warning diagnostic")));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("Deprecated component warning should still publish the actor class")));
	}
#if 0 // Historical publication contract difference: Data/ComponentEditorOnlyPublicationContractHold-20261123.json
	TEST_METHOD(DeveloperOnlyModuleReportsEditorOnlyRootDiagnosticDuringGeneration)
	{
        FCurrentComponentValidationRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Component validation fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		TGuardValue<bool> UseEditorScriptsGuard(Engine.bUseEditorScripts, true);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AComponentVerifyClassDeveloperOnlyBypassActor : AActor
			{
				#if EDITOR
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent EditorRoot;
				#endif
			}
			)AS"));

		const FCompileObservation Observation = CompileCase(Runtime, Engine, DeveloperOnlyBypassModuleName, DeveloperOnlyBypassFilename, ScriptSource);
		UASClass* ActorClass = Cast<UASClass>(FindGeneratedClass(&Engine, DeveloperOnlyBypassClassName));
		ASSERT_THAT(IsTrue(Observation.bCompiled, TEXT("Developer-only module should remain a handled compile while reporting VerifyClass diagnostics")));
		ASSERT_THAT(IsTrue(IsHandledResult(Observation.Summary.CompileResult), TEXT("Developer-only module should report a handled compile result")));
		ASSERT_THAT(IsNotNull(
			FindDiagnosticContaining(Observation.Summary.Diagnostics, DeveloperOnlyBypassDiagnosticFragment, true),
			*FString::Printf(
				TEXT("Developer-only module should report the current VerifyClass diagnostic before module swap-in; %s"),
				*DescribeCompileObservation(Observation))));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("Developer-only module should still publish the actor class while reporting diagnostics")));
		if (ActorClass == nullptr)
		{
			return;
		}

		FObjectProperty* EditorRootProperty = FindFProperty<FObjectProperty>(ActorClass, TEXT("EditorRoot"));
		ASSERT_THAT(IsNotNull(EditorRootProperty, TEXT("Dev-style helper module should still reflect EditorRoot while reporting diagnostics")));
		if (EditorRootProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(EditorRootProperty->HasAnyPropertyFlags(CPF_EditorOnly), TEXT("Dev-style helper module should keep EditorRoot marked editor-only")));
	}
#endif
};

    static int32 ExecuteValidationSeed(FAutomationTestBase& Test,FAngelscriptEngine& Owner)
    {
        const auto Module=Owner.GetModuleByModuleName(TEXT("ComponentValidationSeed"));
        if(!Test.TestTrue(TEXT("Rejected candidate preserves the published seed module"),Module.IsValid()&&Module->ScriptModule))return -1;
        asIScriptFunction* Function=nullptr;
        for(asUINT Index=0;Index<Module->ScriptModule->GetFunctionCount();++Index)
        {auto* Candidate=Module->ScriptModule->GetFunctionByIndex(Index);if(Candidate&&FCStringAnsi::Strcmp(Candidate->GetName(),"ComponentValidationSeed")==0)Function=Candidate;}
        if(!Test.TestNotNull(TEXT("Published seed remains callable after rejected validation"),Function))return -1;
        asIScriptContext* Context=Owner.GetScriptEngine()->CreateContext();
        if(!Test.TestNotNull(TEXT("Retained seed call has a real current SDK context"),Context))return -1;
        ON_SCOPE_EXIT{Context->Release();};FAngelscriptEngineScope Scope(Owner);
        if(!Test.TestTrue(TEXT("Retained seed prepares successfully"),Context->Prepare(Function)>=0)
            ||!Test.TestTrue(TEXT("Retained seed executes successfully"),Context->Execute()==asEXECUTION_FINISHED))return -1;
        return int32(Context->GetReturnDWord());
    }
TEST_CLASS_WITH_FLAGS(ComponentMetadataContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
public:
    TEST_METHOD(ConcreteOverridesResolveInheritedAbstractComponents)
    {
        for(bool Intermediate:{false,true})
        {
            FCurrentComponentValidationRuntime Fixture(*TestRunner);auto* Owner=Fixture.Start();ASSERT_THAT(IsNotNull(Owner));
            FAngelscriptEngineScope Scope(*Owner);
            FString Source=TEXT("UCLASS() class UConcreteValidationRoot:UAngelscriptVerifyClassAbstractSceneComponent {} ")
                TEXT("UCLASS(Abstract) class AAbstractValidationOwner:AActor { UPROPERTY(DefaultComponent,RootComponent) UAngelscriptVerifyClassAbstractSceneComponent AbstractRoot; } ");
            Source+=Intermediate
                ?TEXT("UCLASS(Abstract) class AIntermediateValidationOwner:AAbstractValidationOwner { UPROPERTY(OverrideComponent=AbstractRoot) UConcreteValidationRoot ReplacementRoot; } UCLASS() class AConcreteValidationOwner:AIntermediateValidationOwner {}")
                :TEXT("UCLASS() class AConcreteValidationOwner:AAbstractValidationOwner { UPROPERTY(OverrideComponent=AbstractRoot) UConcreteValidationRoot ReplacementRoot; }");
            FAngelscriptCompileTraceSummary Summary;
            ASSERT_THAT(IsTrue(CompileModuleWithSummary(&Fixture,ECompileType::FullReload,TEXT("ConcreteOverrideControl"),TEXT("ConcreteOverrideControl.as"),Source,true,Summary,true)));
            UClass* ActorClass=Fixture.Runtime.CompiledOwner->FindScriptClass(TEXT("AConcreteValidationOwner"));
            UClass* ComponentClass=Fixture.Runtime.CompiledOwner->FindScriptClass(TEXT("UConcreteValidationRoot"));
            ASSERT_THAT(IsNotNull(ActorClass));ASSERT_THAT(IsNotNull(ComponentClass));
            ASSERT_THAT(IsFalse(ComponentClass->HasAnyClassFlags(CLASS_Abstract)));
            FActorTestSpawner Spawner;Spawner.InitializeGameSubsystems();
            AActor& Actor=Spawner.SpawnActor<AActor>(FActorSpawnParameters(),ActorClass);
            ASSERT_THAT(IsNotNull(Actor.GetRootComponent()));
            ASSERT_THAT(IsTrue(Actor.GetRootComponent()->GetClass()==ComponentClass));
            ASSERT_THAT(AreEqual(1,ExecuteValidationSeed(*TestRunner,*Owner)));
        }
    }
    TEST_METHOD(InheritedAbstractComponentsRejectWithoutPublishingAndKeepSeed)
    {
        FCurrentComponentValidationRuntime Fixture(*TestRunner);auto* Owner=Fixture.Start();ASSERT_THAT(IsNotNull(Owner));
        FAngelscriptEngineScope Scope(*Owner);auto* BeforeSdk=Fixture.Runtime.CompiledOwner->GetScriptEngine();
        FAngelscriptCompileTraceSummary Summary;
        const FString Source=NormalizeInlineASSource(TEXT(R"AS(
			UCLASS(Abstract)
			class AComponentVerifyClassAbstractBaseActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UAngelscriptVerifyClassAbstractSceneComponent AbstractRoot;
			}

			UCLASS()
			class AComponentVerifyClassConcreteMissingOverrideActor : AComponentVerifyClassAbstractBaseActor
			{
			}
			)AS"));
        ASSERT_THAT(IsFalse(CompileModuleWithSummary(&Fixture,ECompileType::FullReload,TEXT("AbstractNoOverrideControl"),TEXT("AbstractNoOverrideControl.as"),Source,true,Summary,true)));
        ASSERT_THAT(IsTrue(Summary.Diagnostics.ContainsByPredicate([](const auto& D){return D.bIsError&&D.Message.Contains(TEXT("Abstract"),ESearchCase::IgnoreCase);})));
        ASSERT_THAT(IsTrue(Fixture.Runtime.CompiledOwner->IsReady()));
        ASSERT_THAT(IsTrue(BeforeSdk==Fixture.Runtime.CompiledOwner->GetScriptEngine()));
        ASSERT_THAT(IsNull(Fixture.Runtime.CompiledOwner->FindScriptClass(TEXT("AComponentVerifyClassAbstractBaseActor"))));
        ASSERT_THAT(IsNull(Fixture.Runtime.CompiledOwner->FindScriptClass(TEXT("AComponentVerifyClassConcreteMissingOverrideActor"))));
        ASSERT_THAT(IsFalse(Owner->GetModuleByModuleName(TEXT("AbstractNoOverrideControl")).IsValid()));
        ASSERT_THAT(AreEqual(1,ExecuteValidationSeed(*TestRunner,*Owner)));
    }
    TEST_METHOD(EditorOnlyComponentErrorsRejectCandidateAndKeepPublishedSeed)
    {
        struct FCase{const TCHAR* Module;const TCHAR* Class;const TCHAR* Fragment;const TCHAR* Source;};
        for(const FCase& Case:{FCase{TEXT("ASComponentVerifyClassEditorOnlyParent"),TEXT("AComponentVerifyClassEditorOnlyParentActor"),TEXT("Non-Editor DefaultComponent RuntimeBillboard cannot be attached to Editor-Only attach parent EditorParent."),TEXT(R"AS(
			UCLASS()
			class AComponentVerifyClassEditorOnlyParentActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent RootScene;

				#if EDITOR
				UPROPERTY(DefaultComponent, Attach = RootScene)
				USceneComponent EditorParent;
				#endif

				UPROPERTY(DefaultComponent, Attach = EditorParent)
				UBillboardComponent RuntimeBillboard;
			}
			)AS")},
FCase{TEXT("ASComponentVerifyClassEditorOnlyRoot"),TEXT("AComponentVerifyClassEditorOnlyRootActor"),TEXT("Editor-Only DefaultComponent EditorRoot cannot be the RootComponent of non-editor actor AComponentVerifyClassEditorOnlyRootActor."),TEXT(R"AS(
			UCLASS()
			class AComponentVerifyClassEditorOnlyRootActor : AActor
			{
				#if EDITOR
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent EditorRoot;
				#endif
			}
			)AS")},
FCase{TEXT("Dev.ASComponentVerifyClassDeveloperOnlyBypass"),TEXT("AComponentVerifyClassDeveloperOnlyBypassActor"),TEXT("Editor-Only DefaultComponent EditorRoot cannot be the RootComponent of non-editor actor AComponentVerifyClassDeveloperOnlyBypassActor."),TEXT(R"AS(
			UCLASS()
			class AComponentVerifyClassDeveloperOnlyBypassActor : AActor
			{
				#if EDITOR
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent EditorRoot;
				#endif
			}
			)AS")}})
        {
            FCurrentComponentValidationRuntime Fixture(*TestRunner);auto* Owner=Fixture.Start();ASSERT_THAT(IsNotNull(Owner));
            FAngelscriptEngineScope Scope(*Owner);TGuardValue<bool> EditorScripts(Owner->bUseEditorScripts,true);
            FAngelscriptCompileTraceSummary Summary;
            ASSERT_THAT(IsFalse(CompileModuleWithSummary(&Fixture,ECompileType::FullReload,FName(Case.Module),FString(Case.Module)+TEXT(".as"),NormalizeInlineASSource(Case.Source),true,Summary,true)));
            ASSERT_THAT(IsTrue(Summary.Diagnostics.ContainsByPredicate([&](const auto& D){return D.bIsError&&D.Message.Contains(Case.Fragment);})));
            ASSERT_THAT(IsNull(Fixture.Runtime.CompiledOwner->FindScriptClass(Case.Class)));
            ASSERT_THAT(IsFalse(Owner->GetModuleByModuleName(Case.Module).IsValid()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.CompiledOwner->IsReady()));
            ASSERT_THAT(AreEqual(1,ExecuteValidationSeed(*TestRunner,*Owner)));
        }
    }
};
}
#endif
