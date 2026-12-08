#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "RuntimeStructMemberTestAccess.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptStructMemberAccess;

TEST_CLASS_WITH_FLAGS(UClassComponentCoverage, "Angelscript.UnitTest.Runtime",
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

	TEST_METHOD(UClassDefaultComponentTreeAndReferenceSurface)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_DefaultComponentTreeAndReferenceSurface"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassReferenceObject : UObject
			{
				UPROPERTY()
				int ObjectValue = 31;

				UFUNCTION()
				int ReadValue()
				{
					return ObjectValue;
				}
			}

			UCLASS()
			class UCoverageUClassReferenceComponent : UActorComponent
			{
				UPROPERTY()
				int ComponentValue = 41;

				UFUNCTION()
				int Multiply(int Factor)
				{
					return ComponentValue * Factor;
				}
			}

			UCLASS()
			class UCoverageUClassReferenceSceneComponent : USceneComponent
			{
				UPROPERTY()
				int SceneValue = 53;

				UFUNCTION()
				int ReadSceneValue()
				{
					return SceneValue;
				}
			}

			UCLASS()
			class ACoverageUClassReferenceActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="CoverageSocket")
				USceneComponent Child;

				UPROPERTY(DefaultComponent, Attach=Child, ShowOnActor, EditAnywhere, BlueprintReadOnly)
				UCoverageUClassReferenceSceneComponent VisibleGrandchild;

				UPROPERTY(DefaultComponent)
				UCoverageUClassReferenceComponent Logic;

				UPROPERTY()
				UCoverageUClassReferenceObject MemberObject;

				UPROPERTY()
				AActor ActorRef;

				UPROPERTY()
				UCoverageUClassReferenceComponent ComponentRef;

				UPROPERTY()
				TSubclassOf<AActor> ActorClass;

				UPROPERTY()
				bool RootValid = false;

				UPROPERTY()
				bool ChildAttached = false;

				UPROPERTY()
				bool GrandchildAttached = false;

				UPROPERTY()
				bool GrandchildReadable = false;

				UPROPERTY()
				bool LogicValid = false;

				UPROPERTY()
				bool ObjectReferenceValid = false;

				UPROPERTY()
				bool ActorReferenceValid = false;

				UPROPERTY()
				bool ComponentReferenceValid = false;

				UPROPERTY()
				bool ClassReferenceValid = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					MemberObject = Cast<UCoverageUClassReferenceObject>(
						NewObject(this, UCoverageUClassReferenceObject::StaticClass(), FName("CoverageUClassReferenceObject")));
					ActorRef = this;
					ComponentRef = Logic;
					ActorClass = ACoverageUClassReferenceActor::StaticClass();

					RootValid = Root != nullptr && Root.GetOwner() == this;
					ChildAttached = Child != nullptr && Root != nullptr &&
						Child.GetAttachParent() == Root &&
						Child.GetAttachSocketName() == FName("CoverageSocket");
					GrandchildAttached = VisibleGrandchild != nullptr && Child != nullptr &&
						VisibleGrandchild.GetAttachParent() == Child;
					GrandchildReadable = VisibleGrandchild != nullptr &&
						VisibleGrandchild.GetOwner() == this &&
						VisibleGrandchild.ReadSceneValue() == 53;
					LogicValid = Logic != nullptr &&
						Logic.GetOwner() == this &&
						Logic.ComponentValue == 41;
					ObjectReferenceValid = MemberObject != nullptr &&
						MemberObject.GetOuter() == this &&
						MemberObject.ReadValue() == 31;
					ActorReferenceValid = ActorRef == this;
					ComponentReferenceValid = ComponentRef == Logic &&
						ComponentRef.Multiply(2) == 82;
					ClassReferenceValid = ActorClass.Get() == ACoverageUClassReferenceActor::StaticClass() &&
						ActorClass.IsChildOf(AActor::StaticClass());
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassDefaultComponentTreeAndReferenceSurface.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* ReferenceObjectClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassReferenceObject"));
		UClass* ReferenceComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassReferenceComponent"));
		UClass* ReferenceSceneComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassReferenceSceneComponent"));
		UClass* ReferenceActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassReferenceActor"));
		ASSERT_THAT(IsNotNull(ReferenceObjectClass, TEXT("Referenced UObject class should be generated")));
		ASSERT_THAT(IsNotNull(ReferenceComponentClass, TEXT("Referenced component class should be generated")));
		ASSERT_THAT(IsNotNull(ReferenceSceneComponentClass, TEXT("Referenced scene component class should be generated")));
		ASSERT_THAT(IsNotNull(ReferenceActorClass, TEXT("Reference actor class should be generated")));
		if (ReferenceObjectClass == nullptr || ReferenceComponentClass == nullptr || ReferenceSceneComponentClass == nullptr || ReferenceActorClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ReferenceObjectClass->IsChildOf(UObject::StaticClass()), TEXT("Referenced object should inherit UObject")));
		ASSERT_THAT(IsTrue(ReferenceComponentClass->IsChildOf(UActorComponent::StaticClass()), TEXT("Referenced component should inherit UActorComponent")));
		ASSERT_THAT(IsTrue(ReferenceSceneComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Referenced scene component should inherit USceneComponent")));
		ASSERT_THAT(IsTrue(ReferenceActorClass->IsChildOf(AActor::StaticClass()), TEXT("Reference actor should inherit AActor")));

		FObjectPropertyBase* RootProperty = FindFProperty<FObjectPropertyBase>(ReferenceActorClass, TEXT("Root"));
		FObjectPropertyBase* ChildProperty = FindFProperty<FObjectPropertyBase>(ReferenceActorClass, TEXT("Child"));
		FObjectPropertyBase* VisibleGrandchildProperty = FindFProperty<FObjectPropertyBase>(ReferenceActorClass, TEXT("VisibleGrandchild"));
		FObjectPropertyBase* LogicProperty = FindFProperty<FObjectPropertyBase>(ReferenceActorClass, TEXT("Logic"));
		FObjectPropertyBase* MemberObjectProperty = FindFProperty<FObjectPropertyBase>(ReferenceActorClass, TEXT("MemberObject"));
		FObjectPropertyBase* ActorRefProperty = FindFProperty<FObjectPropertyBase>(ReferenceActorClass, TEXT("ActorRef"));
		FObjectPropertyBase* ComponentRefProperty = FindFProperty<FObjectPropertyBase>(ReferenceActorClass, TEXT("ComponentRef"));
		FClassProperty* ActorClassProperty = FindFProperty<FClassProperty>(ReferenceActorClass, TEXT("ActorClass"));
		ASSERT_THAT(IsNotNull(RootProperty, TEXT("Root DefaultComponent property should be reflected")));
		ASSERT_THAT(IsNotNull(ChildProperty, TEXT("Child DefaultComponent property should be reflected")));
		ASSERT_THAT(IsNotNull(VisibleGrandchildProperty, TEXT("VisibleGrandchild DefaultComponent property should be reflected")));
		ASSERT_THAT(IsNotNull(LogicProperty, TEXT("Logic DefaultComponent property should be reflected")));
		ASSERT_THAT(IsNotNull(MemberObjectProperty, TEXT("MemberObject reference property should be reflected")));
		ASSERT_THAT(IsNotNull(ActorRefProperty, TEXT("ActorRef property should be reflected")));
		ASSERT_THAT(IsNotNull(ComponentRefProperty, TEXT("ComponentRef property should be reflected")));
		ASSERT_THAT(IsNotNull(ActorClassProperty, TEXT("ActorClass TSubclassOf property should be reflected")));
		if (RootProperty == nullptr || ChildProperty == nullptr || VisibleGrandchildProperty == nullptr || LogicProperty == nullptr
			|| MemberObjectProperty == nullptr || ActorRefProperty == nullptr || ComponentRefProperty == nullptr || ActorClassProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(RootProperty->PropertyClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Root should be a scene component property")));
		ASSERT_THAT(IsTrue(ChildProperty->PropertyClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Child should be a scene component property")));
		ASSERT_THAT(AreEqual(ReferenceSceneComponentClass, VisibleGrandchildProperty->PropertyClass, TEXT("VisibleGrandchild should preserve the script scene component property class")));
		ASSERT_THAT(IsTrue(VisibleGrandchildProperty->HasAnyPropertyFlags(CPF_Edit), TEXT("ShowOnActor + EditAnywhere should make VisibleGrandchild editable")));
		ASSERT_THAT(IsTrue(VisibleGrandchildProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("ShowOnActor + BlueprintReadOnly should keep VisibleGrandchild Blueprint-visible")));
		ASSERT_THAT(IsTrue(VisibleGrandchildProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("BlueprintReadOnly should mark VisibleGrandchild read-only")));
		ASSERT_THAT(IsTrue(VisibleGrandchildProperty->HasMetaData(TEXT("EditInline")), TEXT("ShowOnActor should add EditInline metadata to VisibleGrandchild")));
		ASSERT_THAT(AreEqual(FString(TEXT("Child")), VisibleGrandchildProperty->GetMetaData(TEXT("Attach")), TEXT("VisibleGrandchild should attach to the Child default component")));
		ASSERT_THAT(AreEqual(ReferenceComponentClass, LogicProperty->PropertyClass, TEXT("Logic should preserve the script component property class")));
		ASSERT_THAT(AreEqual(ReferenceObjectClass, MemberObjectProperty->PropertyClass, TEXT("MemberObject should preserve the script UObject property class")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), ActorRefProperty->PropertyClass, TEXT("ActorRef should target AActor")));
		ASSERT_THAT(AreEqual(ReferenceComponentClass, ComponentRefProperty->PropertyClass, TEXT("ComponentRef should target the script component class")));
		ASSERT_THAT(IsTrue(ActorClassProperty->MetaClass != nullptr && ActorClassProperty->MetaClass->IsChildOf(AActor::StaticClass()), TEXT("ActorClass should constrain TSubclassOf to actors")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ReferenceActorClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Reference actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RootValid"), true, TEXT("Root DefaultComponent should be created and owned by the actor"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ChildAttached"), true, TEXT("Attach and AttachSocket should materialize on the child component"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GrandchildAttached"), true, TEXT("Nested Attach should materialize on the script scene component"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GrandchildReadable"), true, TEXT("Script scene component method should be callable from the owning actor"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LogicValid"), true, TEXT("Script component DefaultComponent should be created and owned by the actor"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectReferenceValid"), true, TEXT("UObject member reference should hold a NewObject instance"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ActorReferenceValid"), true, TEXT("Actor member reference should assign this"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ComponentReferenceValid"), true, TEXT("Component member reference should point at the script component"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ClassReferenceValid"), true, TEXT("TSubclassOf member should hold the generated actor class"))));

		UObject* RootObject = nullptr;
		UObject* ChildObject = nullptr;
		UObject* VisibleGrandchildObject = nullptr;
		UObject* LogicObject = nullptr;
		UObject* MemberObject = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("Root"), RootObject), TEXT("Root property should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("Child"), ChildObject), TEXT("Child property should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("VisibleGrandchild"), VisibleGrandchildObject), TEXT("VisibleGrandchild property should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("Logic"), LogicObject), TEXT("Logic property should be readable")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("MemberObject"), MemberObject), TEXT("MemberObject property should be readable")));

		USceneComponent* RootComponent = Cast<USceneComponent>(RootObject);
		USceneComponent* ChildComponent = Cast<USceneComponent>(ChildObject);
		USceneComponent* VisibleGrandchildComponent = Cast<USceneComponent>(VisibleGrandchildObject);
		UActorComponent* LogicComponent = Cast<UActorComponent>(LogicObject);
		ASSERT_THAT(IsNotNull(RootComponent, TEXT("Root property should store a USceneComponent instance")));
		ASSERT_THAT(IsNotNull(ChildComponent, TEXT("Child property should store a USceneComponent instance")));
		ASSERT_THAT(IsNotNull(VisibleGrandchildComponent, TEXT("VisibleGrandchild property should store a script USceneComponent instance")));
		ASSERT_THAT(IsNotNull(LogicComponent, TEXT("Logic property should store a UActorComponent instance")));
		ASSERT_THAT(IsNotNull(MemberObject, TEXT("MemberObject property should store a UObject instance")));
		if (RootComponent == nullptr || ChildComponent == nullptr || VisibleGrandchildComponent == nullptr || LogicComponent == nullptr || MemberObject == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor->GetRootComponent()), static_cast<UObject*>(RootComponent), TEXT("RootComponent specifier should assign the reflected Root as actor root")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(RootComponent), static_cast<UObject*>(ChildComponent->GetAttachParent()), TEXT("Attach specifier should attach Child to Root")));
		ASSERT_THAT(AreEqual(FName(TEXT("CoverageSocket")), ChildComponent->GetAttachSocketName(), TEXT("AttachSocket should persist on the runtime scene attachment")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(ChildComponent), static_cast<UObject*>(VisibleGrandchildComponent->GetAttachParent()), TEXT("Nested Attach specifier should attach VisibleGrandchild to Child")));
		ASSERT_THAT(AreEqual(Actor, LogicComponent->GetOwner(), TEXT("Script component DefaultComponent should be owned by the actor")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), MemberObject->GetOuter(), TEXT("UObject member reference should preserve the actor Outer")));
		ASSERT_THAT(AreEqual(4, CountActorComponentsByClass(Actor, UActorComponent::StaticClass()), TEXT("Actor should own exactly the four declared default components")));
	}

	TEST_METHOD(UClassComponentRuntimeOperationSurface)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_ComponentRuntimeOperationSurface"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassRuntimeSceneComponent : USceneComponent
			{
				UPROPERTY()
				int Marker = 17;
			}

			UCLASS()
			class UCoverageUClassRuntimeLogicComponent : UActorComponent
			{
				UPROPERTY()
				int Marker = 23;
			}

			UCLASS()
			class ACoverageUClassComponentRuntimeActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UCoverageUClassRuntimeSceneComponent DefaultScene;

				UPROPERTY(DefaultComponent)
				UCoverageUClassRuntimeLogicComponent DefaultLogic;

				UPROPERTY()
				UCoverageUClassRuntimeSceneComponent RuntimeScene;

				UPROPERTY()
				UCoverageUClassRuntimeLogicComponent RuntimeLogic;

				UPROPERTY()
				bool DefaultSceneFoundByClass = false;

				UPROPERTY()
				bool DefaultLogicFoundByClass = false;

				UPROPERTY()
				bool RuntimeSceneCreated = false;

				UPROPERTY()
				bool RuntimeLogicCreated = false;

				UPROPERTY()
				bool RuntimeSceneInitiallyDetached = false;

				UPROPERTY()
				bool RuntimeSceneAttached = false;

				UPROPERTY()
				bool RuntimeSceneDetached = false;

				UPROPERTY()
				bool RuntimeSceneRegistered = false;

				UPROPERTY()
				bool RuntimeSceneFoundByClass = false;

				UPROPERTY()
				bool RuntimeSceneIncludedInAllComponents = false;

				UPROPERTY()
				bool RuntimeLogicRegistered = false;

				UPROPERTY()
				bool RuntimeLogicFoundByClass = false;

				UPROPERTY()
				bool RuntimeLogicIncludedInAllComponents = false;

				UPROPERTY()
				bool RuntimeSceneDestroyed = false;

				UPROPERTY()
				bool RuntimeLogicDestroyed = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					DefaultSceneFoundByClass = Cast<UCoverageUClassRuntimeSceneComponent>(
						GetComponentByClass(UCoverageUClassRuntimeSceneComponent::StaticClass())) == DefaultScene;
					DefaultLogicFoundByClass = Cast<UCoverageUClassRuntimeLogicComponent>(
						GetComponentByClass(UCoverageUClassRuntimeLogicComponent::StaticClass())) == DefaultLogic;

					RuntimeScene = Cast<UCoverageUClassRuntimeSceneComponent>(
						NewObject(this, UCoverageUClassRuntimeSceneComponent::StaticClass(), FName("CoverageRuntimeScene"), true));
					RuntimeLogic = Cast<UCoverageUClassRuntimeLogicComponent>(
						NewObject(this, UCoverageUClassRuntimeLogicComponent::StaticClass(), FName("CoverageRuntimeLogic"), true));
					RuntimeSceneCreated = RuntimeScene != nullptr && RuntimeScene.GetOwner() == this && RuntimeScene.GetWorld() == GetWorld();
					RuntimeLogicCreated = RuntimeLogic != nullptr && RuntimeLogic.GetOwner() == this && RuntimeLogic.GetWorld() == GetWorld();
					if (RuntimeScene == nullptr || RuntimeLogic == nullptr)
					{
						return;
					}

					RuntimeSceneInitiallyDetached = !RuntimeScene.IsAttachedTo(Root);
					RuntimeScene.AttachToComponent(Root, FName("RuntimeSocket"),
						EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
					RuntimeSceneAttached = RuntimeScene.IsAttachedTo(Root) &&
						RuntimeScene.GetAttachSocketName() == FName("RuntimeSocket");

					RuntimeScene.DetachFromComponent(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, false);
					RuntimeSceneDetached = !RuntimeScene.IsAttachedTo(Root);

					RuntimeScene.AttachToComponent(Root, NAME_None,
						EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
					RuntimeSceneFoundByClass = Cast<UCoverageUClassRuntimeSceneComponent>(
						GetComponentByClass(UCoverageUClassRuntimeSceneComponent::StaticClass())) != nullptr;
					RuntimeLogicFoundByClass = Cast<UCoverageUClassRuntimeLogicComponent>(
						GetComponentByClass(UCoverageUClassRuntimeLogicComponent::StaticClass())) != nullptr;

					RuntimeScene.DestroyComponent();
					RuntimeLogic.DestroyComponent();
					RuntimeSceneDestroyed = RuntimeScene.IsBeingDestroyed();
					RuntimeLogicDestroyed = RuntimeLogic.IsBeingDestroyed();
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassComponentRuntimeOperationSurface.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* RuntimeSceneClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassRuntimeSceneComponent"));
		UClass* RuntimeLogicClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassRuntimeLogicComponent"));
		UClass* ActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassComponentRuntimeActor"));
		ASSERT_THAT(IsNotNull(RuntimeSceneClass, TEXT("Runtime scene component class should be generated")));
		ASSERT_THAT(IsNotNull(RuntimeLogicClass, TEXT("Runtime logic component class should be generated")));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("Component runtime operation actor should be generated")));
		if (RuntimeSceneClass == nullptr || RuntimeLogicClass == nullptr || ActorClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(RuntimeSceneClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Runtime scene component class should inherit USceneComponent")));
		ASSERT_THAT(IsTrue(RuntimeLogicClass->IsChildOf(UActorComponent::StaticClass()), TEXT("Runtime logic component class should inherit UActorComponent")));

		FObjectPropertyBase* RuntimeSceneProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("RuntimeScene"));
		FObjectPropertyBase* RuntimeLogicProperty = FindFProperty<FObjectPropertyBase>(ActorClass, TEXT("RuntimeLogic"));
		ASSERT_THAT(IsNotNull(RuntimeSceneProperty, TEXT("RuntimeScene property should be reflected")));
		ASSERT_THAT(IsNotNull(RuntimeLogicProperty, TEXT("RuntimeLogic property should be reflected")));
		if (RuntimeSceneProperty == nullptr || RuntimeLogicProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(RuntimeSceneClass, RuntimeSceneProperty->PropertyClass, TEXT("RuntimeScene should preserve the script scene component class")));
		ASSERT_THAT(AreEqual(RuntimeLogicClass, RuntimeLogicProperty->PropertyClass, TEXT("RuntimeLogic should preserve the script logic component class")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ActorClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component runtime operation actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DefaultSceneFoundByClass"), true, TEXT("GetComponentByClass should find the default scene component"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DefaultLogicFoundByClass"), true, TEXT("GetComponentByClass should find the default logic component"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeSceneCreated"), true, TEXT("NewObject should create an actor-owned scene component"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeLogicCreated"), true, TEXT("NewObject should create an actor-owned logic component"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeSceneInitiallyDetached"), true, TEXT("NewObject scene component should start detached"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeSceneAttached"), true, TEXT("AttachToComponent should attach the runtime scene component with a socket"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeSceneDetached"), true, TEXT("DetachFromComponent should detach the runtime scene component"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeSceneFoundByClass"), true, TEXT("GetComponentByClass should find the attached runtime scene component"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeLogicFoundByClass"), true, TEXT("GetComponentByClass should find the runtime logic component"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeSceneDestroyed"), true, TEXT("DestroyComponent should mark the runtime scene component as destroying"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeLogicDestroyed"), true, TEXT("DestroyComponent should mark the runtime logic component as destroying"))));

		UObject* RuntimeSceneObject = nullptr;
		UObject* RuntimeLogicObject = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("RuntimeScene"), RuntimeSceneObject), TEXT("RuntimeScene property should be readable after BeginPlay")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("RuntimeLogic"), RuntimeLogicObject), TEXT("RuntimeLogic property should be readable after BeginPlay")));
		UActorComponent* RuntimeSceneComponent = Cast<UActorComponent>(RuntimeSceneObject);
		UActorComponent* RuntimeLogicComponent = Cast<UActorComponent>(RuntimeLogicObject);
		ASSERT_THAT(IsNotNull(RuntimeSceneComponent, TEXT("RuntimeScene should store a runtime component instance")));
		ASSERT_THAT(IsNotNull(RuntimeLogicComponent, TEXT("RuntimeLogic should store a runtime component instance")));
		if (RuntimeSceneComponent == nullptr || RuntimeLogicComponent == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(Actor, RuntimeSceneComponent->GetOwner(), TEXT("RuntimeScene should keep the spawned actor as owner")));
		ASSERT_THAT(AreEqual(Actor, RuntimeLogicComponent->GetOwner(), TEXT("RuntimeLogic should keep the spawned actor as owner")));
		ASSERT_THAT(IsTrue(RuntimeSceneComponent->IsBeingDestroyed(), TEXT("RuntimeScene native component should be marked destroying after DestroyComponent")));
		ASSERT_THAT(IsTrue(RuntimeLogicComponent->IsBeingDestroyed(), TEXT("RuntimeLogic native component should be marked destroying after DestroyComponent")));
	}
};

#endif
