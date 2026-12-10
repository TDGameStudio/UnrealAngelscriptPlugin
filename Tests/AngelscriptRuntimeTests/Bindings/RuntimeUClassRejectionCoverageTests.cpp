#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeUClassRejectionCoverageTests_UClassRejectionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    static bool CompileUClassFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& ScriptSource)
    {
        FCompileObservation Observation;
        const FName ActualModuleName(*FPaths::GetBaseFilename(Filename));
        const bool bCompiled = Runtime.Compile(ActualModuleName, Filename, ScriptSource, Observation);
        return Test.TestTrue(*FString::Printf(TEXT("UCLASS coverage module '%s' should compile"), *OriginalModuleName.ToString()), bCompiled);
    }

    using FFunctionInvoker = AngelscriptBoundValueTest::FBoundValueUFunctionInvoker;

    static bool CompileUClassFixtureShouldFail(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& Source,
        TArrayView<const FString> ExpectedDiagnosticFragments)
    {
        Test.AddExpectedError(TEXT("An error was encountered during angelscript hot reload"), EAutomationExpectedErrorFlags::Contains, -1);
        FCompileObservation Observation;
        const bool Compiled = Runtime.Compile(FName(*FPaths::GetBaseFilename(Filename)), Filename, Source, Observation);
        bool Passed = Test.TestFalse(*FString::Printf(TEXT("UCLASS coverage module '%s' should fail compilation"),
            *OriginalModuleName.ToString()), Compiled);
        Passed &= Test.TestEqual(TEXT("Rejected UCLASS compile result should be Error"), Observation.CompileResult, ECompileResult::Error);
        Passed &= Test.TestEqual(TEXT("Rejected UCLASS publishes no module"), Observation.CompiledModuleCount, 0);
        for (const FString& Expected : ExpectedDiagnosticFragments)
        {
            const bool Found = Observation.Diagnostics.ContainsByPredicate([&](const FCompileDiagnosticObservation& Diagnostic)
            { return Diagnostic.bIsError && Diagnostic.Message.Contains(Expected); });
            Passed &= Test.TestTrue(*FString::Printf(TEXT("UCLASS '%s' diagnostics should contain '%s'"),
                *OriginalModuleName.ToString(), *Expected), Found);
        }
        if (Runtime.CompiledOwner)
        {
            Passed &= Test.TestFalse(TEXT("Rejected UCLASS leaves Runtime unready"), Runtime.CompiledOwner->IsReady());
            Passed &= Test.TestEqual(TEXT("Rejected UCLASS releases its owned SDK"),
                Runtime.CompiledOwner->GetNativeEngineReleaseCount(), Runtime.CompiledOwner->GetNativeEngineCreateCount());
        }
        Runtime.StopCompiled();
        return Passed;
    }

	void UClassComponentSpecifierInvalidCombinationBoundaries()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		TArray<FString> AttachWithoutDefaultDiagnostics;
		AttachWithoutDefaultDiagnostics.Add(TEXT("Attachments can only be specified on DefaultComponents"));

		const FString AttachWithoutDefaultSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassAttachWithoutDefaultActor : AActor
			{
				UPROPERTY(Attach=Root)
				USceneComponent Child;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_AttachWithoutDefault"),
			TEXT("ASCoverageUClassAttachWithoutDefault.as"),
			AttachWithoutDefaultSource,
			MakeArrayView(AttachWithoutDefaultDiagnostics))));

		TArray<FString> AttachSocketWithoutDefaultDiagnostics;
		AttachSocketWithoutDefaultDiagnostics.Add(TEXT("Attachments can only be specified on DefaultComponents"));

		const FString AttachSocketWithoutDefaultSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassAttachSocketWithoutDefaultActor : AActor
			{
				UPROPERTY(AttachSocket="LooseSocket")
				USceneComponent Child;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_AttachSocketWithoutDefault"),
			TEXT("ASCoverageUClassAttachSocketWithoutDefault.as"),
			AttachSocketWithoutDefaultSource,
			MakeArrayView(AttachSocketWithoutDefaultDiagnostics))));

		TArray<FString> RootWithoutDefaultDiagnostics;
		RootWithoutDefaultDiagnostics.Add(TEXT("RootComponent can only be specified on DefaultComponents"));

		const FString RootWithoutDefaultSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassRootWithoutDefaultActor : AActor
			{
				UPROPERTY(RootComponent)
				USceneComponent Root;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_RootWithoutDefault"),
			TEXT("ASCoverageUClassRootWithoutDefault.as"),
			RootWithoutDefaultSource,
			MakeArrayView(RootWithoutDefaultDiagnostics))));

		TArray<FString> ShowOnActorWithoutDefaultDiagnostics;
		ShowOnActorWithoutDefaultDiagnostics.Add(TEXT("ShowOnActor can only be used on default components in actors"));

		const FString ShowOnActorWithoutDefaultSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassShowOnActorWithoutDefaultActor : AActor
			{
				UPROPERTY(ShowOnActor)
				USceneComponent VisibleChild;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_ShowOnActorWithoutDefault"),
			TEXT("ASCoverageUClassShowOnActorWithoutDefault.as"),
			ShowOnActorWithoutDefaultSource,
			MakeArrayView(ShowOnActorWithoutDefaultDiagnostics))));

		TArray<FString> ShowOnActorWithInstancedObjectDiagnostics;
		ShowOnActorWithInstancedObjectDiagnostics.Add(TEXT("does not derive from UActorComponent"));

		const FString ShowOnActorWithInstancedObjectSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassShowOnActorPlainObject : UObject
			{
			}

			UCLASS()
			class ACoverageUClassShowOnActorInstancedObjectActor : AActor
			{
				UPROPERTY(DefaultComponent, ShowOnActor)
				UCoverageUClassShowOnActorPlainObject PlainObject;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_ShowOnActorWithInstancedObject"),
			TEXT("ASCoverageUClassShowOnActorWithInstancedObject.as"),
			ShowOnActorWithInstancedObjectSource,
			MakeArrayView(ShowOnActorWithInstancedObjectDiagnostics))));

		TArray<FString> OverrideAndDefaultDiagnostics;
		OverrideAndDefaultDiagnostics.Add(TEXT("OverrideComponent and DefaultComponent should not be used simultaneously"));

		const FString OverrideAndDefaultSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassOverrideAndDefaultActor : AActor
			{
				UPROPERTY(DefaultComponent, OverrideComponent=Root)
				USceneComponent Root;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_OverrideAndDefault"),
			TEXT("ASCoverageUClassOverrideAndDefault.as"),
			OverrideAndDefaultSource,
			MakeArrayView(OverrideAndDefaultDiagnostics))));

		TArray<FString> OverrideWithRootDiagnostics;
		OverrideWithRootDiagnostics.Add(TEXT("RootComponent can only be specified on DefaultComponents"));

		const FString OverrideWithRootSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassOverrideWithRootBaseActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;
			}

			UCLASS()
			class ACoverageUClassOverrideWithRootChildActor : ACoverageUClassOverrideWithRootBaseActor
			{
				UPROPERTY(OverrideComponent=Root, RootComponent)
				USceneComponent Replacement;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_OverrideWithRoot"),
			TEXT("ASCoverageUClassOverrideWithRoot.as"),
			OverrideWithRootSource,
			MakeArrayView(OverrideWithRootDiagnostics))));

		TArray<FString> OverrideWithAttachDiagnostics;
		OverrideWithAttachDiagnostics.Add(TEXT("Attachments can only be specified on DefaultComponents"));

		const FString OverrideWithAttachSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassOverrideWithAttachBaseActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				USceneComponent Child;
			}

			UCLASS()
			class ACoverageUClassOverrideWithAttachChildActor : ACoverageUClassOverrideWithAttachBaseActor
			{
				UPROPERTY(OverrideComponent=Child, Attach=Root)
				USceneComponent Replacement;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_OverrideWithAttach"),
			TEXT("ASCoverageUClassOverrideWithAttach.as"),
			OverrideWithAttachSource,
			MakeArrayView(OverrideWithAttachDiagnostics))));

		TArray<FString> NonComponentDefaultDiagnostics;
		NonComponentDefaultDiagnostics.Add(TEXT("does not derive from UActorComponent"));

		const FString NonComponentDefaultSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassPlainDefaultObject : UObject
			{
			}

			UCLASS()
			class ACoverageUClassNonComponentDefaultActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageUClassPlainDefaultObject PlainObject;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_NonComponentDefault"),
			TEXT("ASCoverageUClassNonComponentDefault.as"),
			NonComponentDefaultSource,
			MakeArrayView(NonComponentDefaultDiagnostics))));

		TArray<FString> NonSceneRootDiagnostics;
		NonSceneRootDiagnostics.Add(TEXT("has RootComponent set, but is not a type of scene component"));

		const FString NonSceneRootSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassPlainRootLogicComponent : UActorComponent
			{
			}

			UCLASS()
			class ACoverageUClassNonSceneRootActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UCoverageUClassPlainRootLogicComponent RootLogic;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_NonSceneRoot"),
			TEXT("ASCoverageUClassNonSceneRoot.as"),
			NonSceneRootSource,
			MakeArrayView(NonSceneRootDiagnostics))));

		TArray<FString> NonSceneAttachDiagnostics;
		NonSceneAttachDiagnostics.Add(TEXT("has a component attach set, but is not a type of scene component"));

		const FString NonSceneAttachSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassPlainAttachLogicComponent : UActorComponent
			{
			}

			UCLASS()
			class ACoverageUClassNonSceneAttachActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UCoverageUClassPlainAttachLogicComponent Logic;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_NonSceneAttach"),
			TEXT("ASCoverageUClassNonSceneAttach.as"),
			NonSceneAttachSource,
			MakeArrayView(NonSceneAttachDiagnostics))));

		TArray<FString> MissingAttachParentDiagnostics;
		MissingAttachParentDiagnostics.Add(TEXT("Attach parent MissingParent does not exist for DefaultComponent Child"));

		const FString MissingAttachParentSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassMissingAttachParentActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=MissingParent)
				USceneComponent Child;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_MissingAttachParent"),
			TEXT("ASCoverageUClassMissingAttachParent.as"),
			MissingAttachParentSource,
			MakeArrayView(MissingAttachParentDiagnostics))));

		TArray<FString> DuplicateRootDiagnostics;
		DuplicateRootDiagnostics.Add(TEXT("is RootComponent, but the actor already has root component Root"));

		const FString DuplicateRootSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassDuplicateRootActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent OtherRoot;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_DuplicateRoot"),
			TEXT("ASCoverageUClassDuplicateRoot.as"),
			DuplicateRootSource,
			MakeArrayView(DuplicateRootDiagnostics))));

		TArray<FString> MissingOverrideTargetDiagnostics;
		MissingOverrideTargetDiagnostics.Add(TEXT("could not find component MissingScene in base class to override"));

		const FString MissingOverrideTargetSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassMissingOverrideBaseActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;
			}

			UCLASS()
			class ACoverageUClassMissingOverrideChildActor : ACoverageUClassMissingOverrideBaseActor
			{
				UPROPERTY(OverrideComponent=MissingScene)
				USceneComponent Replacement;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_MissingOverrideTarget"),
			TEXT("ASCoverageUClassMissingOverrideTarget.as"),
			MissingOverrideTargetSource,
			MakeArrayView(MissingOverrideTargetDiagnostics))));

		TArray<FString> OverrideWrongTypeDiagnostics;
		OverrideWrongTypeDiagnostics.Add(TEXT("type does not inherit from the base class's"));

		const FString OverrideWrongTypeSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassOverrideWrongTypeBaseActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UStaticMeshComponent Mesh;
			}

			UCLASS()
			class ACoverageUClassOverrideWrongTypeChildActor : ACoverageUClassOverrideWrongTypeBaseActor
			{
				UPROPERTY(OverrideComponent=Mesh)
				USceneComponent Replacement;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_OverrideWrongType"),
			TEXT("ASCoverageUClassOverrideWrongType.as"),
			OverrideWrongTypeSource,
			MakeArrayView(OverrideWrongTypeDiagnostics))));

		TArray<FString> NonComponentOverrideDiagnostics;
		NonComponentOverrideDiagnostics.Add(TEXT("was marked as OverrideComponent, but is not a type of component"));

		const FString NonComponentOverrideSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassPlainOverrideObject : UObject
			{
			}

			UCLASS()
			class ACoverageUClassNonComponentOverrideBaseActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;
			}

			UCLASS()
			class ACoverageUClassNonComponentOverrideChildActor : ACoverageUClassNonComponentOverrideBaseActor
			{
				UPROPERTY(OverrideComponent=Root)
				UCoverageUClassPlainOverrideObject Replacement;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_NonComponentOverride"),
			TEXT("ASCoverageUClassNonComponentOverride.as"),
			NonComponentOverrideSource,
			MakeArrayView(NonComponentOverrideDiagnostics))));

		TArray<FString> AbstractOverrideComponentDiagnostics;
		AbstractOverrideComponentDiagnostics.Add(TEXT("was marked as OverrideComponent, but the component class is abstract and cannot be used"));

		const FString AbstractOverrideComponentSource = TEXT(R"AS(
			UCLASS(Abstract)
			class UCoverageUClassAbstractOverrideSceneComponent : USceneComponent
			{
			}

			UCLASS()
			class ACoverageUClassAbstractOverrideBaseActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;
			}

			UCLASS()
			class ACoverageUClassAbstractOverrideChildActor : ACoverageUClassAbstractOverrideBaseActor
			{
				UPROPERTY(OverrideComponent=Root)
				UCoverageUClassAbstractOverrideSceneComponent Replacement;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_AbstractOverrideComponent"),
			TEXT("ASCoverageUClassAbstractOverrideComponent.as"),
			AbstractOverrideComponentSource,
			MakeArrayView(AbstractOverrideComponentDiagnostics))));

		TArray<FString> AbstractDefaultComponentDiagnostics;
		AbstractDefaultComponentDiagnostics.Add(TEXT("was marked as DefaultComponent, but the component class is abstract and cannot be added"));

		const FString AbstractDefaultComponentSource = TEXT(R"AS(
			UCLASS(Abstract)
			class UCoverageUClassAbstractDefaultSceneComponent : USceneComponent
			{
			}

			UCLASS()
			class ACoverageUClassAbstractDefaultComponentActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageUClassAbstractDefaultSceneComponent AbstractComponent;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_AbstractDefaultComponent"),
			TEXT("ASCoverageUClassAbstractDefaultComponent.as"),
			AbstractDefaultComponentSource,
			MakeArrayView(AbstractDefaultComponentDiagnostics))));
	}

	void UClassUnsupportedSpecifierBoundaries()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		TArray<FString> NonTransientDiagnostics;
		NonTransientDiagnostics.Add(TEXT("Unknown class specifier NonTransient"));

		const FString NonTransientSource = TEXT(R"AS(
			UCLASS(NonTransient)
			class UCoverageUClassUnsupportedNonTransientObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedNonTransient"),
			TEXT("ASCoverageUClassUnsupportedNonTransient.as"),
			NonTransientSource,
			MakeArrayView(NonTransientDiagnostics))));

		TArray<FString> NotBlueprintTypeDiagnostics;
		NotBlueprintTypeDiagnostics.Add(TEXT("Unknown class specifier NotBlueprintType"));

		const FString NotBlueprintTypeSource = TEXT(R"AS(
			UCLASS(NotBlueprintType)
			class UCoverageUClassUnsupportedNotBlueprintTypeObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedNotBlueprintType"),
			TEXT("ASCoverageUClassUnsupportedNotBlueprintType.as"),
			NotBlueprintTypeSource,
			MakeArrayView(NotBlueprintTypeDiagnostics))));

		TArray<FString> ExplicitPlaceableDiagnostics;
		ExplicitPlaceableDiagnostics.Add(TEXT("Unknown class specifier Placeable"));

		const FString ExplicitPlaceableSource = TEXT(R"AS(
			UCLASS(Placeable)
			class ACoverageUClassUnsupportedExplicitPlaceableActor : AActor
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedExplicitPlaceable"),
			TEXT("ASCoverageUClassUnsupportedExplicitPlaceable.as"),
			ExplicitPlaceableSource,
			MakeArrayView(ExplicitPlaceableDiagnostics))));

		TArray<FString> GlobalUserConfigDiagnostics;
		GlobalUserConfigDiagnostics.Add(TEXT("Unknown class specifier GlobalUserConfig"));

		const FString GlobalUserConfigSource = TEXT(R"AS(
			UCLASS(GlobalUserConfig)
			class UCoverageUClassUnsupportedGlobalUserConfigObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedGlobalUserConfig"),
			TEXT("ASCoverageUClassUnsupportedGlobalUserConfig.as"),
			GlobalUserConfigSource,
			MakeArrayView(GlobalUserConfigDiagnostics))));

		TArray<FString> ProjectUserConfigDiagnostics;
		ProjectUserConfigDiagnostics.Add(TEXT("Unknown class specifier ProjectUserConfig"));

		const FString ProjectUserConfigSource = TEXT(R"AS(
			UCLASS(ProjectUserConfig)
			class UCoverageUClassUnsupportedProjectUserConfigObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedProjectUserConfig"),
			TEXT("ASCoverageUClassUnsupportedProjectUserConfig.as"),
			ProjectUserConfigSource,
			MakeArrayView(ProjectUserConfigDiagnostics))));

		TArray<FString> TopLevelShowCategoriesDiagnostics;
		TopLevelShowCategoriesDiagnostics.Add(TEXT("Unknown class specifier ShowCategories"));

		const FString TopLevelShowCategoriesSource = TEXT(R"AS(
			UCLASS(ShowCategories="Rendering")
			class UCoverageUClassUnsupportedShowCategoriesObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedTopLevelShowCategories"),
			TEXT("ASCoverageUClassUnsupportedTopLevelShowCategories.as"),
			TopLevelShowCategoriesSource,
			MakeArrayView(TopLevelShowCategoriesDiagnostics))));

		TArray<FString> TopLevelCollapseCategoriesDiagnostics;
		TopLevelCollapseCategoriesDiagnostics.Add(TEXT("Unknown class specifier CollapseCategories"));

		const FString TopLevelCollapseCategoriesSource = TEXT(R"AS(
			UCLASS(CollapseCategories)
			class UCoverageUClassUnsupportedCollapseCategoriesObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedTopLevelCollapseCategories"),
			TEXT("ASCoverageUClassUnsupportedCollapseCategories.as"),
			TopLevelCollapseCategoriesSource,
			MakeArrayView(TopLevelCollapseCategoriesDiagnostics))));

		TArray<FString> TopLevelDontCollapseCategoriesDiagnostics;
		TopLevelDontCollapseCategoriesDiagnostics.Add(TEXT("Unknown class specifier DontCollapseCategories"));

		const FString TopLevelDontCollapseCategoriesSource = TEXT(R"AS(
			UCLASS(DontCollapseCategories)
			class UCoverageUClassUnsupportedDontCollapseCategoriesObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedTopLevelDontCollapseCategories"),
			TEXT("ASCoverageUClassUnsupportedDontCollapseCategories.as"),
			TopLevelDontCollapseCategoriesSource,
			MakeArrayView(TopLevelDontCollapseCategoriesDiagnostics))));

		TArray<FString> TopLevelAutoExpandCategoriesDiagnostics;
		TopLevelAutoExpandCategoriesDiagnostics.Add(TEXT("Unknown class specifier AutoExpandCategories"));

		const FString TopLevelAutoExpandCategoriesSource = TEXT(R"AS(
			UCLASS(AutoExpandCategories="Coverage")
			class UCoverageUClassUnsupportedAutoExpandCategoriesObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedTopLevelAutoExpandCategories"),
			TEXT("ASCoverageUClassUnsupportedAutoExpandCategories.as"),
			TopLevelAutoExpandCategoriesSource,
			MakeArrayView(TopLevelAutoExpandCategoriesDiagnostics))));

		TArray<FString> TopLevelAutoCollapseCategoriesDiagnostics;
		TopLevelAutoCollapseCategoriesDiagnostics.Add(TEXT("Unknown class specifier AutoCollapseCategories"));

		const FString TopLevelAutoCollapseCategoriesSource = TEXT(R"AS(
			UCLASS(AutoCollapseCategories="Advanced")
			class UCoverageUClassUnsupportedAutoCollapseCategoriesObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedTopLevelAutoCollapseCategories"),
			TEXT("ASCoverageUClassUnsupportedAutoCollapseCategories.as"),
			TopLevelAutoCollapseCategoriesSource,
			MakeArrayView(TopLevelAutoCollapseCategoriesDiagnostics))));

		TArray<FString> TopLevelConversionRootDiagnostics;
		TopLevelConversionRootDiagnostics.Add(TEXT("Unknown class specifier ConversionRoot"));

		const FString TopLevelConversionRootSource = TEXT(R"AS(
			UCLASS(ConversionRoot)
			class UCoverageUClassUnsupportedConversionRootObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedTopLevelConversionRoot"),
			TEXT("ASCoverageUClassUnsupportedConversionRoot.as"),
			TopLevelConversionRootSource,
			MakeArrayView(TopLevelConversionRootDiagnostics))));

		TArray<FString> TopLevelHideFunctionsDiagnostics;
		TopLevelHideFunctionsDiagnostics.Add(TEXT("Unknown class specifier HideFunctions"));

		const FString TopLevelHideFunctionsSource = TEXT(R"AS(
			UCLASS(HideFunctions="HiddenA")
			class UCoverageUClassUnsupportedHideFunctionsObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedTopLevelHideFunctions"),
			TEXT("ASCoverageUClassUnsupportedHideFunctions.as"),
			TopLevelHideFunctionsSource,
			MakeArrayView(TopLevelHideFunctionsDiagnostics))));

		TArray<FString> TopLevelSparseClassDataTypesDiagnostics;
		TopLevelSparseClassDataTypesDiagnostics.Add(TEXT("Unknown class specifier SparseClassDataTypes"));

		const FString TopLevelSparseClassDataTypesSource = TEXT(R"AS(
			UCLASS(SparseClassDataTypes="SparseData")
			class UCoverageUClassUnsupportedSparseClassDataTypesObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixtureShouldFail(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageUClass_UnsupportedTopLevelSparseClassDataTypes"),
			TEXT("ASCoverageUClassUnsupportedSparseClassDataTypes.as"),
			TopLevelSparseClassDataTypesSource,
			MakeArrayView(TopLevelSparseClassDataTypesDiagnostics))));
	}
};

#if WITH_EDITOR
TEST_CASE("AngelscriptBind.Bindings.UClassRejectionCoverage.UClassComponentSpecifierInvalidCombinationBoundaries", "[Bindings][UClassRejectionCoverage]")
{
	FBindFixture_RuntimeUClassRejectionCoverageTests_UClassRejectionCoverage_0 FixtureInstance;
	FixtureInstance.UClassComponentSpecifierInvalidCombinationBoundaries();
}
#endif
TEST_CASE("AngelscriptBind.Bindings.UClassRejectionCoverage.UClassUnsupportedSpecifierBoundaries", "[Bindings][UClassRejectionCoverage]")
{
	FBindFixture_RuntimeUClassRejectionCoverageTests_UClassRejectionCoverage_0 FixtureInstance;
	FixtureInstance.UClassUnsupportedSpecifierBoundaries();
}


#endif
