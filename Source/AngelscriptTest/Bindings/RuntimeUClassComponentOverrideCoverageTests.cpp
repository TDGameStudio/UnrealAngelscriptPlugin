#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "RuntimeStructMemberTestAccess.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptStructMemberAccess;

TEST_CLASS_WITH_FLAGS(UClassComponentOverrideCoverage, "Angelscript.UnitTest.Runtime",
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

	inline void BeginPlayActor(FAngelscriptEngine& Engine, AActor& Actor)
	{
		FAngelscriptEngineScope ActorScope(Engine, &Actor);

		if (!Actor.HasActorBegunPlay())
		{
			Actor.DispatchBeginPlay();
		}
	}

	template <typename ActorType = AActor>
	inline ActorType* SpawnScriptActor(
		FAutomationTestBase& Test,
		FActorTestSpawner& Spawner,
		UClass* ScriptClass,
		const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters(),
		const FVector& Location = FVector::ZeroVector,
		const FRotator& Rotation = FRotator::ZeroRotator)
	{
		if (!Test.TestNotNull(TEXT("Test actor class should be valid for spawning"), ScriptClass))
		{
			return nullptr;
		}

		return &Spawner.SpawnActorAt<ActorType>(Location, Rotation, SpawnParameters, ScriptClass);
	}

	static int32 CountActorComponentsByClass(const AActor* Actor, const UClass* ComponentClass)
	{
		if (Actor == nullptr || ComponentClass == nullptr)
		{
			return 0;
		}

		int32 Count = 0;
		for (UActorComponent* Component : Actor->GetComponents())
		{
			if (Component != nullptr && Component->IsA(ComponentClass))
			{
				++Count;
			}
		}
		return Count;
	}

	static UActorComponent* FindActorComponentByName(const AActor* Actor, FName ComponentName)
	{
		if (Actor == nullptr)
		{
			return nullptr;
		}

		for (UActorComponent* Component : Actor->GetComponents())
		{
			if (Component != nullptr && Component->GetFName() == ComponentName)
			{
				return Component;
			}
		}
		return nullptr;
	}

	TEST_METHOD(UClassDefaultComponentImplicitRootPermutation)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_DefaultComponentImplicitRootPermutation"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassImplicitLogicComponent : UActorComponent
			{
			}

			UCLASS()
			class ACoverageUClassImplicitDefaultComponentActor : AActor
			{
				UPROPERTY(DefaultComponent)
				USceneComponent FirstScene;

				UPROPERTY(DefaultComponent)
				USceneComponent SecondScene;

				UPROPERTY(DefaultComponent)
				UCoverageUClassImplicitLogicComponent Logic;

				UPROPERTY(DefaultComponent, Attach=SecondScene, AttachSocket="DelayedSocket")
				USceneComponent DelayedChild;

				UPROPERTY()
				bool FirstSceneBecameRoot = false;

				UPROPERTY()
				bool SecondSceneAttachedToRoot = false;

				UPROPERTY()
				bool LogicHasNoSceneAttachment = false;

				UPROPERTY()
				bool DelayedAttachResolved = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (FirstScene == nullptr ||
						SecondScene == nullptr ||
						Logic == nullptr ||
						DelayedChild == nullptr)
					{
						return;
					}

					FirstSceneBecameRoot =
						FirstScene.GetAttachParent() == nullptr;
					SecondSceneAttachedToRoot =
						SecondScene.GetAttachParent() == FirstScene;
					LogicHasNoSceneAttachment =
						Logic.GetOwner() == this;
					DelayedAttachResolved =
						DelayedChild.GetAttachParent() == SecondScene &&
						DelayedChild.GetAttachSocketName() == n"DelayedSocket";
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassDefaultComponentImplicitRootPermutation.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* ActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassImplicitDefaultComponentActor"));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("Implicit default component actor should be generated")));
		if (ActorClass == nullptr)
		{
			return;
		}

		FObjectPropertyBase* FirstSceneProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("FirstScene"));
		FObjectPropertyBase* SecondSceneProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("SecondScene"));
		FObjectPropertyBase* LogicProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("Logic"));
		FObjectPropertyBase* DelayedChildProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("DelayedChild"));
		ASSERT_THAT(IsNotNull(FirstSceneProperty, TEXT("FirstScene property should be reflected")));
		ASSERT_THAT(IsNotNull(SecondSceneProperty, TEXT("SecondScene property should be reflected")));
		ASSERT_THAT(IsNotNull(LogicProperty, TEXT("Logic property should be reflected")));
		ASSERT_THAT(IsNotNull(DelayedChildProperty, TEXT("DelayedChild property should be reflected")));
		if (FirstSceneProperty == nullptr || SecondSceneProperty == nullptr || LogicProperty == nullptr || DelayedChildProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(FirstSceneProperty->HasMetaData(TEXT("DefaultComponent")), TEXT("FirstScene should keep DefaultComponent metadata")));
		ASSERT_THAT(IsFalse(FirstSceneProperty->HasMetaData(TEXT("RootComponent")), TEXT("FirstScene should cover implicit root without RootComponent metadata")));
		ASSERT_THAT(IsFalse(SecondSceneProperty->HasMetaData(TEXT("Attach")), TEXT("SecondScene should cover implicit attachment without Attach metadata")));
		ASSERT_THAT(IsFalse(LogicProperty->HasMetaData(TEXT("Attach")), TEXT("Non-scene default component should carry no implicit attachment metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("SecondScene")), DelayedChildProperty->GetMetaData(TEXT("Attach")), TEXT("DelayedChild should preserve a forward attach target")));
		ASSERT_THAT(AreEqual(FString(TEXT("DelayedSocket")), DelayedChildProperty->GetMetaData(TEXT("AttachSocket")), TEXT("DelayedChild should preserve AttachSocket metadata")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ActorClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Implicit component actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FirstSceneBecameRoot"), true, TEXT("First DefaultComponent scene should become root when no root is declared"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SecondSceneAttachedToRoot"), true, TEXT("Second DefaultComponent scene should attach to the implicit root"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LogicHasNoSceneAttachment"), true, TEXT("Non-scene DefaultComponent should still be actor-owned"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DelayedAttachResolved"), true, TEXT("Delayed Attach target declared later should resolve at runtime"))));
		UObject* FirstSceneObject = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("FirstScene"), FirstSceneObject), TEXT("FirstScene property should be readable")));
		ASSERT_THAT(AreEqual(FirstSceneObject, static_cast<UObject*>(Actor->GetRootComponent()), TEXT("First DefaultComponent scene should be actor root in C++")));
		ASSERT_THAT(AreEqual(4, CountActorComponentsByClass(Actor, UActorComponent::StaticClass()), TEXT("Implicit component actor should own exactly four declared default components")));
	}



	TEST_METHOD(UClassNativeParentOverrideComponentMatrix)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_NativeParentOverrideComponentMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassOverrideCapsuleComponent : UCapsuleComponent
			{
			}

			UCLASS()
			class UCoverageUClassOverrideMeshComponent : USkeletalMeshComponent
			{
			}

			UCLASS()
			class ACoverageUClassNativeOverrideCharacter : ACharacter
			{
				UPROPERTY(OverrideComponent=CollisionCylinder)
				UCoverageUClassOverrideCapsuleComponent ReplacementCapsule;

				UPROPERTY(OverrideComponent=CharacterMesh0)
				UCoverageUClassOverrideMeshComponent ReplacementMesh;

				UPROPERTY()
				bool NativeOverridePropertiesAssigned = false;

				UPROPERTY()
				bool NativeOverrideTypesMaterialized = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					NativeOverridePropertiesAssigned =
						ReplacementCapsule != nullptr &&
						ReplacementMesh != nullptr;
					NativeOverrideTypesMaterialized =
						NativeOverridePropertiesAssigned;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassNativeParentOverrideComponentMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* CapsuleClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassOverrideCapsuleComponent"));
		UClass* MeshClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassOverrideMeshComponent"));
		UClass* CharacterClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassNativeOverrideCharacter"));
		ASSERT_THAT(IsNotNull(CapsuleClass, TEXT("Native override capsule replacement class should be generated")));
		ASSERT_THAT(IsNotNull(MeshClass, TEXT("Native override mesh replacement class should be generated")));
		ASSERT_THAT(IsNotNull(CharacterClass, TEXT("Native override character class should be generated")));
		if (CapsuleClass == nullptr || MeshClass == nullptr || CharacterClass == nullptr)
		{
			return;
		}

		FObjectPropertyBase* ReplacementCapsuleProperty = FindFProperty<FObjectPropertyBase>(CharacterClass, TEXT("ReplacementCapsule"));
		FObjectPropertyBase* ReplacementMeshProperty = FindFProperty<FObjectPropertyBase>(CharacterClass, TEXT("ReplacementMesh"));
		ASSERT_THAT(IsNotNull(ReplacementCapsuleProperty, TEXT("ReplacementCapsule property should be reflected")));
		ASSERT_THAT(IsNotNull(ReplacementMeshProperty, TEXT("ReplacementMesh property should be reflected")));
		if (ReplacementCapsuleProperty == nullptr || ReplacementMeshProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(CapsuleClass, ReplacementCapsuleProperty->PropertyClass, TEXT("ReplacementCapsule should preserve the script capsule subclass")));
		ASSERT_THAT(AreEqual(MeshClass, ReplacementMeshProperty->PropertyClass, TEXT("ReplacementMesh should preserve the script mesh subclass")));
		ASSERT_THAT(AreEqual(ACharacter::CapsuleComponentName.ToString(), ReplacementCapsuleProperty->GetMetaData(TEXT("OverrideComponent")), TEXT("ReplacementCapsule should target ACharacter's native capsule component")));
		ASSERT_THAT(AreEqual(ACharacter::MeshComponentName.ToString(), ReplacementMeshProperty->GetMetaData(TEXT("OverrideComponent")), TEXT("ReplacementMesh should target ACharacter's native mesh component")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, CharacterClass);
		ACharacter* Character = Cast<ACharacter>(Actor);
		ASSERT_THAT(IsNotNull(Character, TEXT("Native override character should spawn as ACharacter")));
		if (Character == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Character);
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Character, TEXT("NativeOverridePropertiesAssigned"), true, TEXT("OverrideComponent properties should be assigned for native parent components"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Character, TEXT("NativeOverrideTypesMaterialized"), true, TEXT("Native parent component accessors should see the script replacement classes"))));
		ASSERT_THAT(IsTrue(Character->GetCapsuleComponent()->IsA(CapsuleClass), TEXT("ACharacter capsule component should materialize as the script replacement class")));
		ASSERT_THAT(IsTrue(Character->GetMesh()->IsA(MeshClass), TEXT("ACharacter mesh component should materialize as the script replacement class")));
	}
};

#endif
