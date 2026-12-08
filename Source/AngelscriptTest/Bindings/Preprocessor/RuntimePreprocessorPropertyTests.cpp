#include "RuntimePreprocessorTestUtils.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptPropertyMacroFile
{
using namespace AngelscriptPreprocessorTestUtils;

PreprocessorTestHelpers::FSession RunPreprocessSession(FAngelscriptEngine& Engine, const PreprocessorTestHelpers::FFixtureFile& File)
{
    PreprocessorTestHelpers::FSession Session;
    Engine.ResetDiagnostics();
    TArray<TPair<FString, FString>> FilePairs;
    FilePairs.Emplace(File.RelativePath, File.AbsolutePath);
    TArray<FAngelscriptEngine::FDiagnostic> LowerDiagnostics;
    Session.Result.bSuccess = PreprocessorTestHelpers::RunSinglePassOnFiles(
        &Engine,
        FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext(),
        FilePairs,
        Session.Result.Modules,
        &LowerDiagnostics,
        nullptr,
        &Session.Builders);
    for (const auto& Pair : Engine.Diagnostics) Session.Result.AllDiagnostics.Append(Pair.Value.Diagnostics);
    if (Session.Result.AllDiagnostics.IsEmpty()) Session.Result.AllDiagnostics.Append(LowerDiagnostics);
    for (const auto& Diagnostic : Session.Result.AllDiagnostics) if (Diagnostic.bIsError) ++Session.Result.ErrorCount;
    return Session;
}

PreprocessorTestHelpers::FResult RunPreprocess(FAngelscriptEngine& Engine, const PreprocessorTestHelpers::FFixtureFile& File)
{
    return RunPreprocessSession(Engine, File).Result;
}

struct FVerifyBlueprintDefaultRestored
{
    FAutomationTestBase& Test;
    UAngelscriptSettings& Settings;
    EAngelscriptPropertyBlueprintSpecifier Previous;
    ~FVerifyBlueprintDefaultRestored()
    {
        if (Test.TestTrue(TEXT("Original Blueprint property default restored"), Settings.DefaultPropertyBlueprintSpecifier == Previous))
            Test.AddInfo(TEXT("PropertyMacroSettings Restored=1"));
    }
};

bool CompileOriginal(FRuntimeLiteralFixture& Fixture, const PreprocessorTestHelpers::FFixtureFile& File)
{
    FString Source;
    if (!Fixture.Test.TestTrue(TEXT("Original property source is readable"), FFileHelper::LoadFileToString(Source, *File.AbsolutePath))) return false;
    FCompileObservation Observation;
    FString ModuleName = File.RelativePath;
    ModuleName.RemoveFromEnd(TEXT(".as"));
    ModuleName.ReplaceInline(TEXT("/"), TEXT("."));
    return Fixture.Test.TestTrue(TEXT("Original property source reaches new Runtime Ready"), Fixture.Compile(FName(*ModuleName), File.RelativePath, Source, Observation));
}

void VerifyBlueprintAccessRuntime(FRuntimeLiteralFixture& Fixture, const PreprocessorTestHelpers::FFixtureFile& File)
{
    if (!CompileOriginal(Fixture, File)) return;
    FAutomationTestBase& Test = Fixture.Test;
    UClass* Class = Fixture.CompiledOwner->FindScriptClass(TEXT("UBlueprintAccessDefaultSpecifierCarrier"));
    if (!Test.TestNotNull(TEXT("Original Blueprint access class is published"), Class)) return;
    FIntProperty* Implicit = FindFProperty<FIntProperty>(Class, TEXT("ImplicitAccess"));
    FIntProperty* Explicit = FindFProperty<FIntProperty>(Class, TEXT("ExplicitAccess"));
    if (!Test.TestNotNull(TEXT("Implicit property is published"), Implicit) || !Test.TestNotNull(TEXT("Explicit property is published"), Explicit)) return;
    bool Good = Test.TestTrue(TEXT("Implicit property has CPF_BlueprintVisible and CPF_BlueprintReadOnly"), Implicit->HasAllPropertyFlags(CPF_BlueprintVisible | CPF_BlueprintReadOnly));
    Good &= Test.TestTrue(TEXT("Explicit property has CPF_BlueprintVisible"), Explicit->HasAnyPropertyFlags(CPF_BlueprintVisible));
    Good &= Test.TestFalse(TEXT("Explicit property has no CPF_BlueprintReadOnly"), Explicit->HasAnyPropertyFlags(CPF_BlueprintReadOnly));
    Good &= Test.TestNotNull(TEXT("Original Blueprint access class has real CDO"), Class->GetDefaultObject());
    if (Good) Test.AddInfo(TEXT("PropertyMacroBlueprintRuntime ImplicitReadOnly=1 ExplicitReadWrite=1"));
}

void VerifyShowOnActorRuntime(FRuntimeLiteralFixture& Fixture, const PreprocessorTestHelpers::FFixtureFile& File)
{
    if (!CompileOriginal(Fixture, File)) return;
    FAutomationTestBase& Test = Fixture.Test;
    UClass* Class = Fixture.CompiledOwner->FindScriptClass(TEXT("AShowOnActorValidCarrier"));
    if (!Test.TestNotNull(TEXT("Original ShowOnActor class is published"), Class)) return;
    FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Class, TEXT("RootScene"));
    if (!Test.TestNotNull(TEXT("Original RootScene property is published"), Property)) return;
    bool Good = Test.TestTrue(TEXT("RootScene is an editable instanced exported Blueprint reference"), Property->HasAllPropertyFlags(CPF_Edit | CPF_InstancedReference | CPF_ExportObject | CPF_BlueprintVisible));
    Good &= Test.TestFalse(TEXT("ShowOnActor is not disabled on instances"), Property->HasAnyPropertyFlags(CPF_DisableEditOnInstance));
    Good &= Test.TestTrue(TEXT("Default component keeps its reference read-only in the editor"), Property->HasAnyPropertyFlags(CPF_EditConst));
    Good &= Test.TestTrue(TEXT("ShowOnActor publishes EditInline metadata"), Property->HasMetaData(TEXT("EditInline")));
    AActor* CDO = Cast<AActor>(Class->GetDefaultObject());
    if (!Test.TestNotNull(TEXT("Original ShowOnActor class has Actor CDO"), CDO)) return;
    USceneComponent* Root = Cast<USceneComponent>(Property->GetObjectPropertyValue_InContainer(CDO));
    if (!Test.TestNotNull(TEXT("Original default component exists in CDO"), Root)) return;
    Good &= Test.TestTrue(TEXT("RootComponent metadata installs actual Actor root"), CDO->GetRootComponent() == Root);
    Good &= Test.TestTrue(TEXT("RootScene is owned by its Actor CDO"), Root->GetOuter() == CDO);
    Good &= Test.TestTrue(TEXT("RootScene is an actual default subobject"), Root->HasAnyFlags(RF_DefaultSubObject));
    if (Good) Test.AddInfo(TEXT("PropertyMacroShowOnActorRuntime Flags=1 EditInline=1 CdoRoot=1 OwnedDefaultSubobject=1"));
}

TEST_CLASS_WITH_FLAGS(PropertyMacros, "Angelscript.UnitTest.Runtime", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(InvalidCallbackAndRemovedAccessorSpecifiersReportDiagnostics)
	{
		using namespace PreprocessorTestHelpers;


		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		struct FPropertyErrorCase
		{
			const TCHAR* Label;
			const TCHAR* RelativePath;
			const TCHAR* Source;
			const TCHAR* ExpectedMessage;
			int32 ExpectedRow;
			int32 ExpectedColumn;
		};

		const TArray<FPropertyErrorCase> Cases = {
			{
				TEXT("ReplicatedUsing without callback"),
				TEXT("Tests/Preprocessor/PropertyMacros/InvalidReplicatedUsingSpecifier.as"),
				TEXT("UCLASS()\nclass UBadPropertyCarrier : UObject\n{\n    UPROPERTY(ReplicatedUsing)\n    int TrackedValue;\n}\n"),
				TEXT("No function specified for ReplicatedUsing on property UBadPropertyCarrier::TrackedValue."),
				4,
				15
			},
			{
				TEXT("BlueprintSetter without callback"),
				TEXT("Tests/Preprocessor/PropertyMacros/InvalidBlueprintSetterSpecifier.as"),
				TEXT("UCLASS()\nclass UBadPropertyCarrier : UObject\n{\n    UPROPERTY(BlueprintSetter)\n    int TrackedValue;\n}\n"),
				TEXT("No function specified for BlueprintSetter on property UBadPropertyCarrier::TrackedValue."),
				4,
				15
			},
			{
				TEXT("BlueprintGetter without callback"),
				TEXT("Tests/Preprocessor/PropertyMacros/InvalidBlueprintGetterSpecifier.as"),
				TEXT("UCLASS()\nclass UBadPropertyCarrier : UObject\n{\n    UPROPERTY(BlueprintGetter)\n    int TrackedValue;\n}\n"),
				TEXT("No function specified for BlueprintGetter on property UBadPropertyCarrier::TrackedValue."),
				4,
				15
			},
			{
				TEXT("Unknown property specifier"),
				TEXT("Tests/Preprocessor/PropertyMacros/InvalidUnknownPropertySpecifier.as"),
				TEXT("UCLASS()\nclass UBadPropertyCarrier : UObject\n{\n    UPROPERTY(DefinitelyUnknownSpecifier)\n    int TrackedValue;\n}\n"),
				TEXT("Unknown property specifier DefinitelyUnknownSpecifier on property UBadPropertyCarrier::TrackedValue."),
				4,
				15
			}
		};

		for (const FPropertyErrorCase& Case : Cases)
		{
			Engine.ResetDiagnostics();
			Engine.LastEmittedDiagnostics.Empty();

			FFixtureFile File(Case.RelativePath, Case.Source);
			auto Result = RunPreprocess(Engine, File);

            // The retained table keeps the old missing-callback messages as provenance.
            // Current AS policy rejects accessor metadata before callback validation.
            FString ExpectedMessage = Case.ExpectedMessage;
            for (const TCHAR* Accessor : {TEXT("BlueprintSetter"), TEXT("BlueprintGetter")})
                if (FString(Case.Source).Contains(Accessor))
                    ExpectedMessage = TEXT("blueprint-accessor-metadata-removed");
            for (const auto& Diagnostic : Result.AllDiagnostics)
                TestRunner->AddInfo(FString::Printf(TEXT("PropertyMacroDiagnostic Input=%s Message=%s"), Case.Label, *Diagnostic.Message));


			ASSERT_THAT(IsFalse(
				Result.bSuccess,
				FString::Printf(TEXT("%s should fail preprocessing"), Case.Label)));
			AssertErrorCount(*TestRunner, Result, 1);
			AssertDiagnosticContains(*TestRunner, Result, ExpectedMessage);
			AssertDiagnosticAt(*TestRunner, Result, ExpectedMessage, Case.ExpectedRow, Case.ExpectedColumn);
		}

		TestRunner->AddInfo(TEXT("PropertyMacroInvalidMatrix SupportedErrors=2 RemovedAccessors=2 ExactPolicyDiagnostics=1"));
		}
	}

	TEST_METHOD(UnknownReplicationConditionReportsDiagnostic)
	{
		using namespace PreprocessorTestHelpers;


		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		Engine.ResetDiagnostics();
		Engine.LastEmittedDiagnostics.Empty();

		FFixtureFile File(TEXT("Tests/Preprocessor/PropertyMacros/InvalidUnknownReplicationConditionSpecifier.as"), TEXT(R"(
UCLASS()
class UBadPropertyCarrier : UObject
{
    UPROPERTY(Replicated, ReplicationCondition=DefinitelyUnknown)
    int TrackedValue;
}
)"));

		auto Result = RunPreprocess(Engine, File);

		AssertPreprocessFailed(*TestRunner, Result);
		AssertErrorCount(*TestRunner, Result, 1);
		AssertDiagnosticContains(*TestRunner, Result,
			TEXT("Unknown ReplicationCondition DefinitelyUnknown on property UBadPropertyCarrier::TrackedValue."));
		AssertDiagnosticAt(*TestRunner, Result,
			TEXT("Unknown ReplicationCondition"), 4, 27);

		}
	}

	TEST_METHOD(DefaultBlueprintAccessUsesSettings)
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
		ASSERT_THAT(IsNotNull(Settings, TEXT("Should access mutable settings")));
		if (!Settings) return;

		const EAngelscriptPropertyBlueprintSpecifier PreviousSpecifier =
			Settings->DefaultPropertyBlueprintSpecifier;
		FVerifyBlueprintDefaultRestored VerifySettings{*TestRunner, *Settings, PreviousSpecifier};
		ON_SCOPE_EXIT { Settings->DefaultPropertyBlueprintSpecifier = PreviousSpecifier; };

		Settings->DefaultPropertyBlueprintSpecifier = EAngelscriptPropertyBlueprintSpecifier::BlueprintReadOnly;

		FFixtureFile File(TEXT("Tests/Preprocessor/Properties/DefaultBlueprintAccessUsesSettings.as"), TEXT(R"(
UCLASS()
class UBlueprintAccessDefaultSpecifierCarrier : UObject
{
    UPROPERTY() int ImplicitAccess;
    UPROPERTY(BlueprintReadWrite) int ExplicitAccess;
}
)"));

		auto Session = RunPreprocessSession(Engine, File);

		AssertPreprocessSucceeded(*TestRunner, Session.Result);
		AssertErrorCount(*TestRunner, Session.Result, 0);
		AssertNoDiagnostics(*TestRunner, Session.Result);
		AssertModuleCount(*TestRunner, Session.Result, 1);

		FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Session.Result,
			TEXT("Tests.Preprocessor.Properties.DefaultBlueprintAccessUsesSettings"));
		if (Module == nullptr)
		{
			return;
		}

		// Find class and properties
		const TSharedPtr<FAngelscriptClassDesc> ClassDesc = Module->GetClass(TEXT("UBlueprintAccessDefaultSpecifierCarrier"));
		ASSERT_THAT(IsTrue(ClassDesc.IsValid(), TEXT("Should find class descriptor")));
		if (!ClassDesc.IsValid()) return;

		const TSharedPtr<FAngelscriptPropertyDesc> ImplicitProp = ClassDesc->GetProperty(TEXT("ImplicitAccess"));
		const TSharedPtr<FAngelscriptPropertyDesc> ExplicitProp = ClassDesc->GetProperty(TEXT("ExplicitAccess"));
		ASSERT_THAT(IsTrue(ImplicitProp.IsValid(), TEXT("Should find implicit property")));
		ASSERT_THAT(IsTrue(ExplicitProp.IsValid(), TEXT("Should find explicit property")));
		if (!ImplicitProp.IsValid() || !ExplicitProp.IsValid()) return;

		// Implicit: should follow settings (BlueprintReadOnly)
		ASSERT_THAT(IsTrue(ImplicitProp->bBlueprintReadable, TEXT("Implicit property should be blueprint-readable")));
		ASSERT_THAT(IsFalse(ImplicitProp->bBlueprintWritable, TEXT("Implicit property should not be blueprint-writable")));

		// Explicit: should follow explicit specifier (BlueprintReadWrite)
		ASSERT_THAT(IsTrue(ExplicitProp->bBlueprintReadable, TEXT("Explicit property should be blueprint-readable")));
		ASSERT_THAT(IsTrue(ExplicitProp->bBlueprintWritable, TEXT("Explicit property should be blueprint-writable")));

		VerifyBlueprintAccessRuntime(RuntimeOwner, File);
		TestRunner->AddInfo(TEXT("PropertyMacroBlueprintDescriptors ImplicitReadOnly=1 ExplicitReadWrite=1"));
		}
	}

	TEST_METHOD(ShowOnActorRequiresDefaultComponent)
	{
		using namespace PreprocessorTestHelpers;


		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		// Invalid case: ShowOnActor without DefaultComponent
		{
			Engine.ResetDiagnostics();
			Engine.LastEmittedDiagnostics.Empty();

			FFixtureFile File(TEXT("Tests/Preprocessor/Components/ShowOnActorRequiresDefaultComponent_Invalid.as"), TEXT(R"(
UCLASS()
class AShowOnActorInvalidCarrier : AActor
{
    UPROPERTY(ShowOnActor)
    int PlainValue;
}
)"));

			auto Result = RunPreprocess(Engine, File);

			ASSERT_THAT(IsFalse(Result.bSuccess, TEXT("ShowOnActor without DefaultComponent should fail")));
			AssertErrorCount(*TestRunner, Result, 1);
			AssertDiagnosticContains(*TestRunner, Result,
				TEXT("ShowOnActor can only be used on default components in actors"));
			AssertDiagnosticAt(*TestRunner, Result,
				TEXT("ShowOnActor can only be used"), 4, 5);
		}

		// Valid case: ShowOnActor with DefaultComponent
		{
			Engine.ResetDiagnostics();
			Engine.LastEmittedDiagnostics.Empty();

			FFixtureFile File(TEXT("Tests/Preprocessor/Components/ShowOnActorRequiresDefaultComponent_Valid.as"), TEXT(R"(
UCLASS()
class AShowOnActorValidCarrier : AActor
{
    UPROPERTY(DefaultComponent, ShowOnActor, RootComponent)
    USceneComponent RootScene;
}
)"));

			auto Session = RunPreprocessSession(Engine, File);

			AssertPreprocessSucceeded(*TestRunner, Session.Result);
			AssertErrorCount(*TestRunner, Session.Result, 0);
			AssertNoDiagnostics(*TestRunner, Session.Result);

			FAngelscriptModuleDesc* Module = Session.Result.FindModule(
				TEXT("Tests.Preprocessor.Components.ShowOnActorRequiresDefaultComponent_Valid"));
			TestRunner->TestNotNull(TEXT("Original ShowOnActor module is present"), Module);
			if (Module != nullptr)
			{
				const TSharedPtr<FAngelscriptClassDesc> ClassDesc = Module->GetClass(TEXT("AShowOnActorValidCarrier"));
				if (this->Assert.IsTrue(ClassDesc.IsValid(), TEXT("Should find valid carrier class")))
				{
					const TSharedPtr<FAngelscriptPropertyDesc> Prop = ClassDesc->GetProperty(TEXT("RootScene"));
					if (this->Assert.IsTrue(Prop.IsValid(), TEXT("Should find RootScene property")))
					{
						ASSERT_THAT(IsTrue(Prop->bInstancedReference, TEXT("Should be instanced reference")));
						ASSERT_THAT(IsTrue(Prop->bEditableOnDefaults, TEXT("Should be editable on defaults")));
						ASSERT_THAT(IsTrue(Prop->bEditableOnInstance, TEXT("Should be editable on instances")));
						ASSERT_THAT(IsTrue(Prop->bBlueprintReadable, TEXT("Should be blueprint-readable")));

						// Check metadata
						const FString* DefaultComponentMeta = Prop->Meta.Find(FName(TEXT("DefaultComponent")));
						ASSERT_THAT(IsNotNull(DefaultComponentMeta, TEXT("Should have DefaultComponent metadata")));
						ASSERT_THAT(IsTrue(
							Prop->Meta.Contains(FName(TEXT("RootComponent"))),
							TEXT("Should have RootComponent metadata")));
					}
				}
			}
			VerifyShowOnActorRuntime(RuntimeOwner, File);
			TestRunner->AddInfo(TEXT("PropertyMacroShowOnActorDescriptors Invalid=1 Valid=1"));
		}

		}
	}

};
}
#endif
