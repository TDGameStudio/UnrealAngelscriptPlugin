#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeExit.h"
#include "RuntimeNetworkWorldTestUtils.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;

TEST_CLASS_WITH_FLAGS(UClassObjectDefaultsCoverage, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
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
    template<typename Property, typename T>
    static bool SetByPath(FAutomationTestBase& Test, UObject* Object, const TCHAR* Path, const T& Value)
    { return AngelscriptTestPropertyPaths::WriteNativePropertyAtPath<Property, T>(Test, Object, Path, Value); }

	TEST_METHOD(UClassUObjectDefaultObjectAndMethodDispatch)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_UObjectDefaultObjectAndMethodDispatch"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(BlueprintType)
			class UCoverageUClassPlainDataObject : UObject
			{
				UPROPERTY()
				int Counter = 12;

				UPROPERTY()
				FString Label = "Seed";

				UFUNCTION()
				int AddCounter(int Value)
				{
					Counter += Value;
					return Counter;
				}

				UFUNCTION()
				FString BuildLabel(const FString& Suffix)
				{
					return Label + "_" + Suffix;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassUObjectDefaultObjectAndMethodDispatch.as"), ScriptSource)));

		UClass* DataObjectClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassPlainDataObject"));
		ASSERT_THAT(IsNotNull(DataObjectClass, TEXT("Plain UObject UCLASS should be generated")));
		if (DataObjectClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(DataObjectClass->IsChildOf(UObject::StaticClass()), TEXT("Plain data UCLASS should inherit UObject")));
		ASSERT_THAT(IsFalse(DataObjectClass->IsChildOf(AActor::StaticClass()), TEXT("Plain data UCLASS should not be actor-derived")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), DataObjectClass->GetMetaData(TEXT("BlueprintType")), TEXT("BlueprintType should round-trip on pure UObject classes")));

		UObject* DefaultObject = DataObjectClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(DefaultObject, TEXT("Plain UObject UCLASS should expose a CDO")));
		if (DefaultObject == nullptr)
		{
			return;
		}

		FIntProperty* CounterProperty = FindFProperty<FIntProperty>(DataObjectClass, TEXT("Counter"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(DataObjectClass, TEXT("Label"));
		ASSERT_THAT(IsNotNull(CounterProperty, TEXT("Counter property should be reflected on the UObject class")));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("Label property should be reflected on the UObject class")));
		if (CounterProperty == nullptr || LabelProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(12, CounterProperty->GetPropertyValue_InContainer(DefaultObject), TEXT("Counter default should propagate to the UObject CDO")));
		ASSERT_THAT(AreEqual(FString(TEXT("Seed")), LabelProperty->GetPropertyValue_InContainer(DefaultObject), TEXT("Label default should propagate to the UObject CDO")));

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), DataObjectClass, TEXT("CoverageUClassPlainDataObject"), RF_Transient);
		ASSERT_THAT(IsNotNull(Instance, TEXT("Plain UObject UCLASS should instantiate through NewObject")));
		if (Instance == nullptr)
		{
			return;
		}

		FFunctionInvoker AddCounterInvoker(*TestRunner, Instance, TEXT("AddCounter"));
		ASSERT_THAT(IsTrue(AddCounterInvoker.IsValid(), TEXT("AddCounter should be invokable on the UObject instance")));
		if (!AddCounterInvoker.IsValid())
		{
			return;
		}
		AddCounterInvoker.AddParam<int32>(8);
		ASSERT_THAT(AreEqual(20, AddCounterInvoker.CallAndReturn<int32>(INDEX_NONE), TEXT("UObject UFUNCTION should mutate and return reflected state")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Instance, TEXT("Counter"), 20, TEXT("UObject UFUNCTION should persist the mutated counter"))));

		FFunctionInvoker BuildLabelInvoker(*TestRunner, Instance, TEXT("BuildLabel"));
		ASSERT_THAT(IsTrue(BuildLabelInvoker.IsValid(), TEXT("BuildLabel should be invokable on the UObject instance")));
		if (!BuildLabelInvoker.IsValid())
		{
			return;
		}
		BuildLabelInvoker.AddParam<FString>(FString(TEXT("Done")));
		ASSERT_THAT(AreEqual(FString(TEXT("Seed_Done")), BuildLabelInvoker.CallAndReturn<FString>(FString()), TEXT("UObject FString return should round-trip through reflection")));
	}

	TEST_METHOD(UClassDefaultObjectAndInstanceStateIndependence)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_DefaultObjectInstanceIndependence"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(BlueprintType)
			class UCoverageUClassDefaultObjectProbe : UObject
			{
				UPROPERTY()
				int Counter = 12;

				UPROPERTY()
				FString Label = "Seed";
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassDefaultObjectInstanceIndependence.as"), ScriptSource)));

		UClass* ProbeClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDefaultObjectProbe"));
		ASSERT_THAT(IsNotNull(ProbeClass, TEXT("Default object probe class should be generated")));
		if (ProbeClass == nullptr)
		{
			return;
		}

		UObject* DefaultObject = ProbeClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(DefaultObject, TEXT("Default object probe should expose a CDO")));
		if (DefaultObject == nullptr)
		{
			return;
		}

		FIntProperty* CounterProperty = FindFProperty<FIntProperty>(ProbeClass, TEXT("Counter"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(ProbeClass, TEXT("Label"));
		ASSERT_THAT(IsNotNull(CounterProperty, TEXT("Counter property should be reflected on the default object probe")));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("Label property should be reflected on the default object probe")));
		if (CounterProperty == nullptr || LabelProperty == nullptr)
		{
			return;
		}

		UObject* ExistingInstance = NewObject<UObject>(GetTransientPackage(), ProbeClass, TEXT("CoverageUClassDefaultObjectExisting"), RF_Transient);
		ASSERT_THAT(IsNotNull(ExistingInstance, TEXT("Default object probe should instantiate before CDO mutation")));
		if (ExistingInstance == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, ExistingInstance, TEXT("Counter"), 12,
			TEXT("Initial instance should copy the script CDO int default"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, ExistingInstance, TEXT("Label"), FString(TEXT("Seed")),
			TEXT("Initial instance should copy the script CDO string default"))));

		CounterProperty->SetPropertyValue_InContainer(DefaultObject, 77);
		LabelProperty->SetPropertyValue_InContainer(DefaultObject, FString(TEXT("CDO")));

		UObject* InstanceAfterCDOMutation = NewObject<UObject>(GetTransientPackage(), ProbeClass, TEXT("CoverageUClassDefaultObjectAfterCDO"), RF_Transient);
		ASSERT_THAT(IsNotNull(InstanceAfterCDOMutation, TEXT("Default object probe should instantiate after CDO mutation")));
		if (InstanceAfterCDOMutation == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, InstanceAfterCDOMutation, TEXT("Counter"), 77,
			TEXT("New instances should copy the mutated CDO int value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, InstanceAfterCDOMutation, TEXT("Label"), FString(TEXT("CDO")),
			TEXT("New instances should copy the mutated CDO string value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, ExistingInstance, TEXT("Counter"), 12,
			TEXT("Existing instances should not be retroactively changed by CDO mutation"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, ExistingInstance, TEXT("Label"), FString(TEXT("Seed")),
			TEXT("Existing string defaults should not be retroactively changed by CDO mutation"))));

		ASSERT_THAT(IsTrue(SetByPath<FIntProperty, int32>(*TestRunner, InstanceAfterCDOMutation, TEXT("Counter"), 99)));
		ASSERT_THAT(IsTrue(SetByPath<FStrProperty, FString>(*TestRunner, InstanceAfterCDOMutation, TEXT("Label"), FString(TEXT("Instance")))));

		ASSERT_THAT(AreEqual(77, CounterProperty->GetPropertyValue_InContainer(DefaultObject),
			TEXT("Instance int mutation should not write back to the CDO")));
		ASSERT_THAT(AreEqual(FString(TEXT("CDO")), LabelProperty->GetPropertyValue_InContainer(DefaultObject),
			TEXT("Instance string mutation should not write back to the CDO")));

		UObject* InstanceAfterInstanceMutation = NewObject<UObject>(GetTransientPackage(), ProbeClass, TEXT("CoverageUClassDefaultObjectAfterInstance"), RF_Transient);
		ASSERT_THAT(IsNotNull(InstanceAfterInstanceMutation, TEXT("Default object probe should instantiate after instance mutation")));
		if (InstanceAfterInstanceMutation == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, InstanceAfterInstanceMutation, TEXT("Counter"), 77,
			TEXT("Later instances should continue copying the CDO int value, not a prior instance value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, InstanceAfterInstanceMutation, TEXT("Label"), FString(TEXT("CDO")),
			TEXT("Later instances should continue copying the CDO string value, not a prior instance value"))));
	}

	TEST_METHOD(LegacyClassBodyDefaultStatementIsRejected)
	{
		const auto PreviousVerbosity = Angelscript.GetVerbosity();
		UE_SET_LOG_VERBOSITY(Angelscript, Fatal);
		ON_SCOPE_EXIT
		{
			Angelscript.SetVerbosity(PreviousVerbosity);
		};

		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FString LegacySource = TEXT(R"AS(
			UCLASS()
			class ALegacyDefaultRejectedActor : AActor
			{
				default bReplicates = true;
			}
			)AS");

		const bool bCompiled = Runtime.Compile(
			TEXT("ASCoverageLegacyDefaultRejected"),
			TEXT("ASCoverageLegacyDefaultRejected.as"),
			LegacySource,
			Observation);

		ASSERT_THAT(IsFalse(bCompiled, TEXT("Legacy class-body default statement should fail to compile")));
		ASSERT_THAT(AreEqual(0, Observation.CompiledModuleCount, TEXT("Rejected legacy default statement should publish no modules")));
		ASSERT_THAT(IsNull(
			Runtime.CompiledOwner.IsValid() ? Runtime.CompiledOwner->FindScriptClass(TEXT("ALegacyDefaultRejectedActor")) : nullptr,
			TEXT("Rejected legacy default statement should publish no script class")));
	}

	TEST_METHOD(ConstructorConfiguresCdoSpawnedActorDefaultComponentAndSwitchDefault)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_ConstructorDefaultsAndSwitchDefault"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageConstructorDefaultsActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UStaticMeshComponent Mesh;

				ACoverageConstructorDefaultsActor()
				{
					SetReplicates(true);
					Tags.Add(FName("CtorTag"));
					Mesh.SetCastShadow(false);
				}

				UFUNCTION()
				int Classify(int X)
				{
					switch (X)
					{
						case 1:
							return 10;
						default:
							break;
					}
					return 99;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageUClassConstructorDefaultsAndSwitchDefault.as"),
			ScriptSource)));

		UClass* ActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageConstructorDefaultsActor"));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("Constructor-initialized actor UCLASS should be generated")));
		if (ActorClass == nullptr)
		{
			return;
		}

		FObjectProperty* MeshProperty = FindFProperty<FObjectProperty>(ActorClass, TEXT("Mesh"));
		ASSERT_THAT(IsNotNull(MeshProperty, TEXT("Mesh DefaultComponent property should be reflected")));
		if (MeshProperty == nullptr)
		{
			return;
		}

		AActor* Cdo = Cast<AActor>(ActorClass->GetDefaultObject());
		ASSERT_THAT(IsNotNull(Cdo, TEXT("Actor UCLASS should expose an AActor CDO")));
		if (Cdo == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(Cdo->GetIsReplicated(), TEXT("Constructor bReplicates = true should apply on the CDO")));
		ASSERT_THAT(IsTrue(Cdo->Tags.Contains(FName(TEXT("CtorTag"))), TEXT("Constructor Tags.Add should apply on the CDO")));
		UStaticMeshComponent* CdoMesh = Cast<UStaticMeshComponent>(MeshProperty->GetObjectPropertyValue_InContainer(Cdo));
		ASSERT_THAT(IsNotNull(CdoMesh, TEXT("CDO should expose its DefaultComponent Mesh")));
		if (CdoMesh != nullptr)
		{
			ASSERT_THAT(IsFalse(CdoMesh->CastShadow, TEXT("Constructor Mesh.SetCastShadow(false) should apply on the CDO")));
		}

		AngelscriptNetworkTestUtils::FScopedInactiveWorldCleanup InactiveWorldCleanup;
		InactiveWorldCleanup.Begin();
		TStrongObjectPtr<UGameInstance> GameInstance(NewObject<UGameInstance>(GEngine));
		ASSERT_THAT(IsNotNull(GameInstance.Get(), TEXT("Standalone GameInstance should be created for spawn verification")));
		if (!GameInstance.IsValid())
		{
			InactiveWorldCleanup.Cleanup();
			return;
		}
		GameInstance->InitializeStandalone(
			FName(*(TEXT("ASCtorDefaultsWorld_") + FGuid::NewGuid().ToString(EGuidFormats::Digits))),
			GetTransientPackage());
		UWorld* World = GameInstance->GetWorld();
		ON_SCOPE_EXIT
		{
			if (World != nullptr)
			{
				if (World->HasBegunPlay())
				{
					World->EndPlay(EEndPlayReason::Quit);
				}
				if (!World->bIsTearingDown)
				{
					World->BeginTearingDown();
				}
				GameInstance->Shutdown();
				GEngine->ShutdownWorldNetDriver(World);
				World->DestroyWorld(false);
				GEngine->DestroyWorldContext(World);
			}
			GameInstance.Reset();
			InactiveWorldCleanup.Cleanup();
		};

		ASSERT_THAT(IsNotNull(World, TEXT("Standalone GameInstance should provide a valid UWorld")));
		if (World == nullptr)
		{
			return;
		}
		FURL Url;
		Url.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
		ASSERT_THAT(IsTrue(World->SetGameMode(Url), TEXT("Standalone world should initialize GameMode")));
		World->InitializeActorsForPlay(Url);

		AActor* Spawned = World->SpawnActor<AActor>(ActorClass, FTransform::Identity);
		ASSERT_THAT(IsNotNull(Spawned, TEXT("Constructor-initialized actor should spawn in UWorld")));
		if (Spawned == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(Spawned->GetIsReplicated(), TEXT("Constructor bReplicates = true should apply on spawned instances")));
		ASSERT_THAT(IsTrue(Spawned->Tags.Contains(FName(TEXT("CtorTag"))), TEXT("Constructor Tags.Add should apply on spawned instances")));
		UStaticMeshComponent* SpawnedMesh = Cast<UStaticMeshComponent>(MeshProperty->GetObjectPropertyValue_InContainer(Spawned));
		ASSERT_THAT(IsNotNull(SpawnedMesh, TEXT("Spawned actor should expose its DefaultComponent Mesh")));
		if (SpawnedMesh != nullptr)
		{
			ASSERT_THAT(IsFalse(SpawnedMesh->CastShadow, TEXT("Constructor Mesh.SetCastShadow(false) should apply on spawned instances")));
		}

		FFunctionInvoker ClassifyCaseInvoker(*TestRunner, Spawned, TEXT("Classify"));
		ASSERT_THAT(IsTrue(ClassifyCaseInvoker.IsValid(), TEXT("Classify method with switch default: should be invokable")));
		if (ClassifyCaseInvoker.IsValid())
		{
			ClassifyCaseInvoker.AddParam<int32>(1);
			ASSERT_THAT(AreEqual(10, ClassifyCaseInvoker.CallAndReturn<int32>(INDEX_NONE), TEXT("switch case 1 should return 10")));
		}

		FFunctionInvoker ClassifyDefaultInvoker(*TestRunner, Spawned, TEXT("Classify"));
		if (ClassifyDefaultInvoker.IsValid())
		{
			ClassifyDefaultInvoker.AddParam<int32>(7);
			ASSERT_THAT(AreEqual(99, ClassifyDefaultInvoker.CallAndReturn<int32>(INDEX_NONE), TEXT("switch default: break should fall through and return 99")));
		}
	}
};

#endif
