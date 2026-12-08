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
			if (Component != nullptr && !Component->IsVisualizationComponent() && Component->IsA(ComponentClass))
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
						DelayedChild.GetAttachSocketName() == FName("DelayedSocket");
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

	TEST_METHOD(UClassOverrideComponentSpecifierMatrix)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_OverrideComponentSpecifierMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassOverrideRootComponent : USceneComponent
			{
			}

			UCLASS()
			class UCoverageUClassOverrideBaseSceneComponent : USceneComponent
			{
			}

			UCLASS()
			class UCoverageUClassOverrideDerivedSceneComponent : UCoverageUClassOverrideBaseSceneComponent
			{
			}

			UCLASS()
			class UCoverageUClassOverrideBaseLogicComponent : UActorComponent
			{
			}

			UCLASS()
			class UCoverageUClassOverrideDerivedLogicComponent : UCoverageUClassOverrideBaseLogicComponent
			{
			}

			UCLASS()
			class ACoverageUClassOverrideBaseActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UCoverageUClassOverrideRootComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="BaseSocket")
				UCoverageUClassOverrideBaseSceneComponent BaseScene;

				UPROPERTY(DefaultComponent)
				UCoverageUClassOverrideBaseLogicComponent BaseLogic;
			}

			UCLASS()
			class ACoverageUClassOverrideChildActor : ACoverageUClassOverrideBaseActor
			{
				UPROPERTY(OverrideComponent=BaseScene)
				UCoverageUClassOverrideDerivedSceneComponent ReplacementScene;

				UPROPERTY(OverrideComponent=BaseLogic)
				UCoverageUClassOverrideDerivedLogicComponent ReplacementLogic;

				UPROPERTY(DefaultComponent)
				UCameraComponent Camera;

				UPROPERTY()
				bool ReplacementPropertiesAssigned = false;

				UPROPERTY()
				bool ReplacementAttachmentPreserved = false;

				UPROPERTY()
				bool ReplacementLogicAssigned = false;

				UPROPERTY()
				bool ChildDefaultAttachedToInheritedRoot = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (ReplacementScene == nullptr ||
						ReplacementLogic == nullptr ||
						Camera == nullptr ||
						Root == nullptr)
					{
						return;
					}

					ReplacementPropertiesAssigned = true;
					ReplacementAttachmentPreserved =
						ReplacementScene.GetAttachParent() == Root &&
						ReplacementScene.GetAttachSocketName() == FName("BaseSocket");
					ReplacementLogicAssigned =
						ReplacementLogic.GetOwner() == this;
					ChildDefaultAttachedToInheritedRoot =
						Camera.GetAttachParent() == Root;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassOverrideComponentSpecifierMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* BaseSceneClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassOverrideBaseSceneComponent"));
		UClass* DerivedSceneClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassOverrideDerivedSceneComponent"));
		UClass* BaseLogicClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassOverrideBaseLogicComponent"));
		UClass* DerivedLogicClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassOverrideDerivedLogicComponent"));
		UClass* ChildActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassOverrideChildActor"));
		ASSERT_THAT(IsNotNull(BaseSceneClass, TEXT("Override base scene component class should be generated")));
		ASSERT_THAT(IsNotNull(DerivedSceneClass, TEXT("Override derived scene component class should be generated")));
		ASSERT_THAT(IsNotNull(BaseLogicClass, TEXT("Override base logic component class should be generated")));
		ASSERT_THAT(IsNotNull(DerivedLogicClass, TEXT("Override derived logic component class should be generated")));
		ASSERT_THAT(IsNotNull(ChildActorClass, TEXT("Override child actor class should be generated")));
		if (BaseSceneClass == nullptr || DerivedSceneClass == nullptr || BaseLogicClass == nullptr || DerivedLogicClass == nullptr || ChildActorClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(DerivedSceneClass->IsChildOf(BaseSceneClass), TEXT("Scene replacement class should inherit the base scene component class")));
		ASSERT_THAT(IsTrue(DerivedLogicClass->IsChildOf(BaseLogicClass), TEXT("Logic replacement class should inherit the base logic component class")));

		FObjectPropertyBase* ReplacementSceneProperty = FindFProperty<FObjectPropertyBase>(ChildActorClass, TEXT("ReplacementScene"));
		FObjectPropertyBase* ReplacementLogicProperty = FindFProperty<FObjectPropertyBase>(ChildActorClass, TEXT("ReplacementLogic"));
		FObjectPropertyBase* CameraProperty = FindFProperty<FObjectPropertyBase>(ChildActorClass, TEXT("Camera"));
		ASSERT_THAT(IsNotNull(ReplacementSceneProperty, TEXT("ReplacementScene override component property should be reflected")));
		ASSERT_THAT(IsNotNull(ReplacementLogicProperty, TEXT("ReplacementLogic override component property should be reflected")));
		ASSERT_THAT(IsNotNull(CameraProperty, TEXT("Camera child default component property should be reflected")));
		if (ReplacementSceneProperty == nullptr || ReplacementLogicProperty == nullptr || CameraProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(DerivedSceneClass, ReplacementSceneProperty->PropertyClass, TEXT("ReplacementScene should preserve the derived script scene component type")));
		ASSERT_THAT(AreEqual(DerivedLogicClass, ReplacementLogicProperty->PropertyClass, TEXT("ReplacementLogic should preserve the derived script logic component type")));
		ASSERT_THAT(AreEqual(FString(TEXT("BaseScene")), ReplacementSceneProperty->GetMetaData(TEXT("OverrideComponent")), TEXT("ReplacementScene should target the base scene component by name")));
		ASSERT_THAT(AreEqual(FString(TEXT("BaseLogic")), ReplacementLogicProperty->GetMetaData(TEXT("OverrideComponent")), TEXT("ReplacementLogic should target the base logic component by name")));
		ASSERT_THAT(IsFalse(CameraProperty->HasMetaData(TEXT("Attach")), TEXT("New child default components should not need explicit inherited attach metadata")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ChildActorClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Override component actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ReplacementPropertiesAssigned"), true, TEXT("OverrideComponent properties should point at created replacement instances"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ReplacementAttachmentPreserved"), true, TEXT("OverrideComponent should preserve the base component attachment metadata"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ReplacementLogicAssigned"), true, TEXT("Non-scene OverrideComponent should be owned by the actor"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ChildDefaultAttachedToInheritedRoot"), true, TEXT("DefaultComponent should attach to an inherited default component while overrides are present"))));

		UObject* ReplacementSceneObject = nullptr;
		UObject* ReplacementLogicObject = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ReplacementScene"), ReplacementSceneObject), TEXT("ReplacementScene property should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("ReplacementLogic"), ReplacementLogicObject), TEXT("ReplacementLogic property should be readable")));
		UActorComponent* BaseSceneComponent = FindActorComponentByName(Actor, TEXT("BaseScene"));
		UActorComponent* BaseLogicComponent = FindActorComponentByName(Actor, TEXT("BaseLogic"));
		ASSERT_THAT(IsNotNull(BaseSceneComponent, TEXT("Overridden scene component should keep the base component object name")));
		ASSERT_THAT(IsNotNull(BaseLogicComponent, TEXT("Overridden logic component should keep the base component object name")));
		if (ReplacementSceneObject == nullptr || ReplacementLogicObject == nullptr || BaseSceneComponent == nullptr || BaseLogicComponent == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(static_cast<UObject*>(BaseSceneComponent), ReplacementSceneObject, TEXT("ReplacementScene property should point at the overridden BaseScene object")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(BaseLogicComponent), ReplacementLogicObject, TEXT("ReplacementLogic property should point at the overridden BaseLogic object")));
		ASSERT_THAT(IsTrue(BaseSceneComponent->IsA(DerivedSceneClass), TEXT("BaseScene object should materialize as the derived replacement scene component")));
		ASSERT_THAT(IsTrue(BaseLogicComponent->IsA(DerivedLogicClass), TEXT("BaseLogic object should materialize as the derived replacement logic component")));
		ASSERT_THAT(AreEqual(4, CountActorComponentsByClass(Actor, UActorComponent::StaticClass()), TEXT("Override actor should own root, two replacements, and the extra camera component")));
	}
};

#endif
