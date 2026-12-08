#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "RuntimeStructMemberTestAccess.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ArrowComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptStructMemberAccess;

TEST_CLASS_WITH_FLAGS(UClassComponentMatrixCoverage, "Angelscript.UnitTest.Runtime",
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

	TEST_METHOD(UClassNonActorComponentSpecifierMetadataBoundary)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_NonActorComponentSpecifierMetadataBoundary"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassNonActorSpecifierComponent : UActorComponent
			{
			}

			UCLASS()
			class UCoverageUClassNonActorComponentSpecifierBaseOwner : UObject
			{
				UPROPERTY(DefaultComponent, ShowOnActor)
				UCoverageUClassNonActorSpecifierComponent Logic;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassNonActorComponentSpecifierMetadataBoundary.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* ComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassNonActorSpecifierComponent"));
		UClass* BaseOwnerClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassNonActorComponentSpecifierBaseOwner"));
		ASSERT_THAT(IsNotNull(ComponentClass, TEXT("Non-actor component specifier component class should be generated")));
		ASSERT_THAT(IsNotNull(BaseOwnerClass, TEXT("Non-actor component specifier base owner class should be generated")));
		if (ComponentClass == nullptr || BaseOwnerClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(BaseOwnerClass->IsChildOf(AActor::StaticClass()), TEXT("Non-actor base owner should remain outside actor finalization")));
		ASSERT_THAT(IsFalse(BaseOwnerClass->HasAnyClassFlags(CLASS_HasInstancedReference), TEXT("DefaultComponent-style metadata on non-actor owners remains property-local in this fork")));

		FObjectPropertyBase* LogicProperty = FindFProperty<FObjectPropertyBase>(BaseOwnerClass, TEXT("Logic"));
		ASSERT_THAT(IsNotNull(LogicProperty, TEXT("DefaultComponent metadata property should be generated on non-actor owner")));
		if (LogicProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(ComponentClass, LogicProperty->PropertyClass, TEXT("Logic should preserve the component property type")));
		ASSERT_THAT(IsTrue(LogicProperty->HasMetaData(TEXT("DefaultComponent")), TEXT("DefaultComponent specifier should remain visible as property metadata")));
		ASSERT_THAT(IsTrue(LogicProperty->HasMetaData(TEXT("EditInline")), TEXT("ShowOnActor should emit EditInline metadata on non-actor properties")));
		ASSERT_THAT(IsTrue(LogicProperty->HasAnyPropertyFlags(CPF_InstancedReference), TEXT("DefaultComponent should still set instanced-reference property flags")));
		ASSERT_THAT(IsTrue(LogicProperty->HasAnyPropertyFlags(CPF_ExportObject), TEXT("DefaultComponent should still set export-object property flags")));
	}

	TEST_METHOD(UClassComponentDerivedTypeMatrix)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_ComponentDerivedTypeMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassDerivedStaticMeshComponent : UStaticMeshComponent
			{
			}

			UCLASS()
			class UCoverageUClassDerivedSkeletalMeshComponent : USkeletalMeshComponent
			{
			}

			UCLASS()
			class UCoverageUClassDerivedCapsuleComponent : UCapsuleComponent
			{
			}

			UCLASS()
			class UCoverageUClassDerivedBoxComponent : UBoxComponent
			{
			}

			UCLASS()
			class UCoverageUClassDerivedSphereComponent : USphereComponent
			{
			}

			UCLASS()
			class UCoverageUClassDerivedSpringArmComponent : USpringArmComponent
			{
			}

			UCLASS()
			class UCoverageUClassDerivedCameraComponent : UCameraComponent
			{
			}

			UCLASS()
			class UCoverageUClassDerivedPointLightComponent : UPointLightComponent
			{
			}

			UCLASS()
			class UCoverageUClassDerivedArrowComponent : UArrowComponent
			{
			}

			UCLASS()
			class UCoverageUClassDerivedCharacterMovementComponent : UCharacterMovementComponent
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassComponentDerivedTypeMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* StaticMeshComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDerivedStaticMeshComponent"));
		UClass* SkeletalMeshComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDerivedSkeletalMeshComponent"));
		UClass* CapsuleComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDerivedCapsuleComponent"));
		UClass* BoxComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDerivedBoxComponent"));
		UClass* SphereComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDerivedSphereComponent"));
		UClass* SpringArmComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDerivedSpringArmComponent"));
		UClass* CameraComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDerivedCameraComponent"));
		UClass* PointLightComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDerivedPointLightComponent"));
		UClass* ArrowComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDerivedArrowComponent"));
		UClass* CharacterMovementComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDerivedCharacterMovementComponent"));
		ASSERT_THAT(IsNotNull(StaticMeshComponentClass, TEXT("Static mesh component subclass should be generated")));
		ASSERT_THAT(IsNotNull(SkeletalMeshComponentClass, TEXT("Skeletal mesh component subclass should be generated")));
		ASSERT_THAT(IsNotNull(CapsuleComponentClass, TEXT("Capsule component subclass should be generated")));
		ASSERT_THAT(IsNotNull(BoxComponentClass, TEXT("Box component subclass should be generated")));
		ASSERT_THAT(IsNotNull(SphereComponentClass, TEXT("Sphere component subclass should be generated")));
		ASSERT_THAT(IsNotNull(SpringArmComponentClass, TEXT("Spring arm component subclass should be generated")));
		ASSERT_THAT(IsNotNull(CameraComponentClass, TEXT("Camera component subclass should be generated")));
		ASSERT_THAT(IsNotNull(PointLightComponentClass, TEXT("Point light component subclass should be generated")));
		ASSERT_THAT(IsNotNull(ArrowComponentClass, TEXT("Arrow component subclass should be generated")));
		ASSERT_THAT(IsNotNull(CharacterMovementComponentClass, TEXT("Character movement component subclass should be generated")));
		if (StaticMeshComponentClass == nullptr || SkeletalMeshComponentClass == nullptr || CapsuleComponentClass == nullptr
			|| BoxComponentClass == nullptr || SphereComponentClass == nullptr || SpringArmComponentClass == nullptr
			|| CameraComponentClass == nullptr || PointLightComponentClass == nullptr || ArrowComponentClass == nullptr
			|| CharacterMovementComponentClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(StaticMeshComponentClass->IsChildOf(UStaticMeshComponent::StaticClass()), TEXT("Static mesh component subclass should preserve its native base")));
		ASSERT_THAT(IsTrue(SkeletalMeshComponentClass->IsChildOf(USkeletalMeshComponent::StaticClass()), TEXT("Skeletal mesh component subclass should preserve its native base")));
		ASSERT_THAT(IsTrue(CapsuleComponentClass->IsChildOf(UCapsuleComponent::StaticClass()), TEXT("Capsule component subclass should preserve its native base")));
		ASSERT_THAT(IsTrue(BoxComponentClass->IsChildOf(UBoxComponent::StaticClass()), TEXT("Box component subclass should preserve its native base")));
		ASSERT_THAT(IsTrue(SphereComponentClass->IsChildOf(USphereComponent::StaticClass()), TEXT("Sphere component subclass should preserve its native base")));
		ASSERT_THAT(IsTrue(SpringArmComponentClass->IsChildOf(USpringArmComponent::StaticClass()), TEXT("Spring arm component subclass should preserve its native base")));
		ASSERT_THAT(IsTrue(CameraComponentClass->IsChildOf(UCameraComponent::StaticClass()), TEXT("Camera component subclass should preserve its native base")));
		ASSERT_THAT(IsTrue(PointLightComponentClass->IsChildOf(UPointLightComponent::StaticClass()), TEXT("Point light component subclass should preserve its native base")));
		ASSERT_THAT(IsTrue(ArrowComponentClass->IsChildOf(UArrowComponent::StaticClass()), TEXT("Arrow component subclass should preserve its native base")));
		ASSERT_THAT(IsTrue(CharacterMovementComponentClass->IsChildOf(UCharacterMovementComponent::StaticClass()), TEXT("Character movement component subclass should preserve its native base")));

		ASSERT_THAT(IsTrue(StaticMeshComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Static mesh component subclass should still be a scene component")));
		ASSERT_THAT(IsTrue(SkeletalMeshComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Skeletal mesh component subclass should still be a scene component")));
		ASSERT_THAT(IsTrue(CapsuleComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Capsule component subclass should still be a scene component")));
		ASSERT_THAT(IsTrue(BoxComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Box component subclass should still be a scene component")));
		ASSERT_THAT(IsTrue(SphereComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Sphere component subclass should still be a scene component")));
		ASSERT_THAT(IsTrue(SpringArmComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Spring arm component subclass should still be a scene component")));
		ASSERT_THAT(IsTrue(CameraComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Camera component subclass should still be a scene component")));
		ASSERT_THAT(IsTrue(PointLightComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Point light component subclass should still be a scene component")));
		ASSERT_THAT(IsTrue(ArrowComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Arrow component subclass should still be a scene component")));
		ASSERT_THAT(IsTrue(CharacterMovementComponentClass->IsChildOf(UActorComponent::StaticClass()), TEXT("Character movement component subclass should still be an actor component")));
		ASSERT_THAT(IsFalse(CharacterMovementComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Character movement component subclass should cover the non-scene component branch")));
	}

	TEST_METHOD(UClassDefaultComponentSpecifierPermutationMatrix)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_DefaultComponentSpecifierPermutationMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassPermutationSceneComponent : USceneComponent
			{
				UPROPERTY()
				int SceneMarker = 5;
			}

			UCLASS()
			class UCoverageUClassPermutationLogicComponent : UActorComponent
			{
				UPROPERTY()
				int LogicMarker = 7;
			}

			UCLASS()
			class ACoverageUClassDefaultComponentPermutationsActor : AActor
			{
				UPROPERTY(ShowOnActor, DefaultComponent, RootComponent, EditAnywhere, BlueprintReadOnly)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="MeshSocket")
				UStaticMeshComponent Mesh;

				UPROPERTY(DefaultComponent, Attach=Mesh)
				USkeletalMeshComponent Skeletal;

				UPROPERTY(DefaultComponent, Attach=Root)
				UCapsuleComponent Capsule;

				UPROPERTY(DefaultComponent, Attach=Capsule)
				UBoxComponent Box;

				UPROPERTY(DefaultComponent, Attach=Root)
				USphereComponent Sphere;

				UPROPERTY(DefaultComponent, Attach=Root)
				USpringArmComponent SpringArm;

				UPROPERTY(DefaultComponent, Attach=SpringArm)
				UCameraComponent Camera;

				UPROPERTY(DefaultComponent, Attach=Root)
				UPointLightComponent Light;

				UPROPERTY(DefaultComponent, Attach=Root)
				UArrowComponent Arrow;

				UPROPERTY(DefaultComponent)
				UCoverageUClassPermutationLogicComponent Logic;

				UPROPERTY(DefaultComponent, Attach=Root)
				UCoverageUClassPermutationSceneComponent ScriptScene;

				UPROPERTY()
				bool AllComponentsCreated = false;

				UPROPERTY()
				bool AttachmentPermutationValid = false;

				UPROPERTY()
				bool NonSceneComponentsValid = false;

				UPROPERTY()
				bool ScriptComponentsValid = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (Root == nullptr ||
						Mesh == nullptr ||
						Skeletal == nullptr ||
						Capsule == nullptr ||
						Box == nullptr ||
						Sphere == nullptr ||
						SpringArm == nullptr ||
						Camera == nullptr ||
						Light == nullptr ||
						Arrow == nullptr ||
						Logic == nullptr ||
						ScriptScene == nullptr)
					{
						return;
					}

					AllComponentsCreated =
						true;

					AttachmentPermutationValid =
						Mesh.GetAttachParent() == Root &&
						Mesh.GetAttachSocketName() == FName("MeshSocket") &&
						Skeletal.GetAttachParent() == Mesh &&
						Capsule.GetAttachParent() == Root &&
						Box.GetAttachParent() == Capsule &&
						Sphere.GetAttachParent() == Root &&
						SpringArm.GetAttachParent() == Root &&
						Camera.GetAttachParent() == SpringArm &&
						Light.GetAttachParent() == Root &&
						Arrow.GetAttachParent() == Root &&
						ScriptScene.GetAttachParent() == Root;

					NonSceneComponentsValid =
						Logic.GetOwner() == this &&
						Logic.LogicMarker == 7;

					ScriptComponentsValid =
						ScriptScene.GetOwner() == this &&
						ScriptScene.SceneMarker == 5;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassDefaultComponentSpecifierPermutationMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* SceneComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassPermutationSceneComponent"));
		UClass* LogicComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassPermutationLogicComponent"));
		UClass* ActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassDefaultComponentPermutationsActor"));
		ASSERT_THAT(IsNotNull(SceneComponentClass, TEXT("Script scene component permutation class should be generated")));
		ASSERT_THAT(IsNotNull(LogicComponentClass, TEXT("Script logic component permutation class should be generated")));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("Default component permutation actor should be generated")));
		if (SceneComponentClass == nullptr || LogicComponentClass == nullptr || ActorClass == nullptr)
		{
			return;
		}

		FObjectPropertyBase* RootProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("Root"));
		FObjectPropertyBase* MeshProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("Mesh"));
		FObjectPropertyBase* SkeletalProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("Skeletal"));
		FObjectPropertyBase* CapsuleProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("Capsule"));
		FObjectPropertyBase* BoxProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("Box"));
		FObjectPropertyBase* SphereProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("Sphere"));
		FObjectPropertyBase* SpringArmProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("SpringArm"));
		FObjectPropertyBase* CameraProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("Camera"));
		FObjectPropertyBase* LightProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("Light"));
		FObjectPropertyBase* ArrowProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("Arrow"));
		FObjectPropertyBase* LogicProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("Logic"));
		FObjectPropertyBase* ScriptSceneProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("ScriptScene"));
		ASSERT_THAT(IsNotNull(RootProperty, TEXT("Root default component property should be reflected")));
		ASSERT_THAT(IsNotNull(MeshProperty, TEXT("Mesh default component property should be reflected")));
		ASSERT_THAT(IsNotNull(SkeletalProperty, TEXT("Skeletal default component property should be reflected")));
		ASSERT_THAT(IsNotNull(CapsuleProperty, TEXT("Capsule default component property should be reflected")));
		ASSERT_THAT(IsNotNull(BoxProperty, TEXT("Box default component property should be reflected")));
		ASSERT_THAT(IsNotNull(SphereProperty, TEXT("Sphere default component property should be reflected")));
		ASSERT_THAT(IsNotNull(SpringArmProperty, TEXT("SpringArm default component property should be reflected")));
		ASSERT_THAT(IsNotNull(CameraProperty, TEXT("Camera default component property should be reflected")));
		ASSERT_THAT(IsNotNull(LightProperty, TEXT("Light default component property should be reflected")));
		ASSERT_THAT(IsNotNull(ArrowProperty, TEXT("Arrow default component property should be reflected")));
		ASSERT_THAT(IsNotNull(LogicProperty, TEXT("Logic default component property should be reflected")));
		ASSERT_THAT(IsNotNull(ScriptSceneProperty, TEXT("ScriptScene default component property should be reflected")));
		if (RootProperty == nullptr || MeshProperty == nullptr || SkeletalProperty == nullptr || CapsuleProperty == nullptr || BoxProperty == nullptr
			|| SphereProperty == nullptr || SpringArmProperty == nullptr || CameraProperty == nullptr || LightProperty == nullptr || ArrowProperty == nullptr
			|| LogicProperty == nullptr || ScriptSceneProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(USceneComponent::StaticClass(), RootProperty->PropertyClass, TEXT("Root should reflect a native scene component")));
		ASSERT_THAT(AreEqual(UStaticMeshComponent::StaticClass(), MeshProperty->PropertyClass, TEXT("Mesh should reflect UStaticMeshComponent")));
		ASSERT_THAT(AreEqual(USkeletalMeshComponent::StaticClass(), SkeletalProperty->PropertyClass, TEXT("Skeletal should reflect USkeletalMeshComponent")));
		ASSERT_THAT(AreEqual(UCapsuleComponent::StaticClass(), CapsuleProperty->PropertyClass, TEXT("Capsule should reflect UCapsuleComponent")));
		ASSERT_THAT(AreEqual(UBoxComponent::StaticClass(), BoxProperty->PropertyClass, TEXT("Box should reflect UBoxComponent")));
		ASSERT_THAT(AreEqual(USphereComponent::StaticClass(), SphereProperty->PropertyClass, TEXT("Sphere should reflect USphereComponent")));
		ASSERT_THAT(AreEqual(USpringArmComponent::StaticClass(), SpringArmProperty->PropertyClass, TEXT("SpringArm should reflect USpringArmComponent")));
		ASSERT_THAT(AreEqual(UCameraComponent::StaticClass(), CameraProperty->PropertyClass, TEXT("Camera should reflect UCameraComponent")));
		ASSERT_THAT(AreEqual(UPointLightComponent::StaticClass(), LightProperty->PropertyClass, TEXT("Light should reflect UPointLightComponent")));
		ASSERT_THAT(AreEqual(UArrowComponent::StaticClass(), ArrowProperty->PropertyClass, TEXT("Arrow should reflect UArrowComponent")));
		ASSERT_THAT(AreEqual(LogicComponentClass, LogicProperty->PropertyClass, TEXT("Logic should preserve the script component class")));
		ASSERT_THAT(AreEqual(SceneComponentClass, ScriptSceneProperty->PropertyClass, TEXT("ScriptScene should preserve the script scene component class")));

		ASSERT_THAT(IsTrue(RootProperty->HasAnyPropertyFlags(CPF_Edit), TEXT("ShowOnActor before DefaultComponent should keep Root editable")));
		ASSERT_THAT(IsTrue(RootProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("DefaultComponent + BlueprintReadOnly should keep Root Blueprint-visible")));
		ASSERT_THAT(IsTrue(RootProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("BlueprintReadOnly should mark Root read-only")));
		ASSERT_THAT(IsTrue(RootProperty->HasMetaData(TEXT("DefaultComponent")), TEXT("Root should keep DefaultComponent metadata despite specifier order")));
		ASSERT_THAT(IsTrue(RootProperty->HasMetaData(TEXT("RootComponent")), TEXT("Root should keep RootComponent metadata")));
		ASSERT_THAT(IsTrue(RootProperty->HasMetaData(TEXT("EditInline")), TEXT("ShowOnActor should add EditInline metadata even when it precedes DefaultComponent")));
		ASSERT_THAT(AreEqual(FString(TEXT("Root")), MeshProperty->GetMetaData(TEXT("Attach")), TEXT("Mesh should attach to Root in metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("MeshSocket")), MeshProperty->GetMetaData(TEXT("AttachSocket")), TEXT("Mesh should preserve AttachSocket metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Mesh")), SkeletalProperty->GetMetaData(TEXT("Attach")), TEXT("Skeletal should attach to Mesh in metadata")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ActorClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Default component permutation actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AllComponentsCreated"), true, TEXT("All declared default component permutations should be created"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AttachmentPermutationValid"), true, TEXT("DefaultComponent Attach and AttachSocket permutations should materialize"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NonSceneComponentsValid"), true, TEXT("Non-scene DefaultComponents should be owned by the actor without attachment metadata"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ScriptComponentsValid"), true, TEXT("Script-derived component default components should keep defaults and ownership"))));
		ASSERT_THAT(IsTrue(CountActorComponentsByClass(Actor, UActorComponent::StaticClass()) >= 12, TEXT("Actor should own at least the declared native and script default components; editor-only camera helper components may also be present")));
	}
};

#endif
