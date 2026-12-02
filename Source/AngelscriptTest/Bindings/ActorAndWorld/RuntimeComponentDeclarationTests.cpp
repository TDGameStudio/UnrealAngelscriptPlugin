#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Components/ActorComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptComponentDeclarationTests
{
    struct FComponentDeclarationFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-component-declarations")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASComponentDeclarations_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASComponentDeclarations_")+Id)),GetTransientPackage());
            World=Instance->GetWorld();if(!World){Error=TEXT("Missing initialized World");return false;}
            FURL URL;URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){Error=TEXT("Could not set component World GameMode");return false;}
            World->InitializeActorsForPlay(URL);return World->AreActorsInitialized();
        }
        AActor* Spawn(UClass* Class)
        {return Class&&CreateWorld()?World->SpawnActor<AActor>(Class,FTransform::Identity):nullptr;}
        void BeginPlay(){if(World&&!World->HasBegunPlay())World->BeginPlay();}
        ~FComponentDeclarationFixture()
        {
            if(!World)return;
            if(World->HasBegunPlay())World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown)World->BeginTearingDown();
            if(Instance)Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World);World->DestroyWorld(false);GEngine->DestroyWorldContext(World);
        }
    };
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,const ValueType& Expected,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),FName(*FString(Path))):nullptr;
        return Test.TestNotNull(Message,Property)&&Test.TestEqual(Message,Property->GetPropertyValue_InContainer(Object),Expected);
    }
    bool ExpectBoolByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,bool Expected,const TCHAR* Message)
    {return VerifyByPath<FBoolProperty,bool>(Test,Object,Path,Expected,Message);}
    bool ExpectIntByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,int32 Expected,const TCHAR* Message)
    {return VerifyByPath<FIntProperty,int32>(Test,Object,Path,Expected,Message);}
    bool ReadObjectByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,UObject*& Out,const TCHAR* Message)
    {
        Out=nullptr;
        const auto* Property=Object?FindFProperty<FObjectPropertyBase>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property))return false;
        Out=Property->GetObjectPropertyValue_InContainer(Object);return true;
    }
    bool ExpectComponentRegisteredByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,bool Expected,const TCHAR* Message)
    {
        UObject* Value=nullptr;if(!ReadObjectByPath(Test,Object,Path,Value,Message))return false;
        UActorComponent* Component=Cast<UActorComponent>(Value);
        return Test.TestNotNull(*FString::Printf(TEXT("Property '%.*s' should contain an actor component"),Path.Len(),Path.GetData()),Component)&&Test.TestEqual(Message,Component->IsRegistered(),Expected);
    }
TEST_CLASS_WITH_FLAGS(ComponentDeclarations,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ComponentBasicDeclaration)
	{

        FComponentDeclarationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageBasicLogicComponent : UActorComponent
			{
			}

			UCLASS()
			class ACoverageComponentBasicActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				USceneComponent Child;

				UPROPERTY(DefaultComponent)
				UCoverageBasicLogicComponent LogicComponent;

				UPROPERTY()
				bool RootIsValid = false;

				UPROPERTY()
				bool ChildIsValid = false;

				UPROPERTY()
				bool ChildIsAttached = false;

				UPROPERTY()
				bool LogicComponentIsValid = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					RootIsValid = (Root != nullptr);
					ChildIsValid = (Child != nullptr);
					LogicComponentIsValid = (LogicComponent != nullptr);

					if (Child != nullptr && Root != nullptr)
					{
						ChildIsAttached = Child.IsAttachedTo(Root);
					}
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentBasicDeclaration.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentBasicActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component basic declaration actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component basic declaration actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RootIsValid"), true, TEXT("Root component should be created"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ChildIsValid"), true, TEXT("Child component should be created"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LogicComponentIsValid"), true, TEXT("Logic component should be created"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ChildIsAttached"), true, TEXT("Child should be attached to Root"))));

		UObject* RootObject = nullptr;
		ASSERT_THAT(IsTrue(ReadObjectByPath(*TestRunner, Actor, TEXT("Root"), RootObject, TEXT("Root property should be readable"))));
		USceneComponent* RootComponent = Cast<USceneComponent>(RootObject);
		ASSERT_THAT(IsNotNull(RootComponent, TEXT("Root property should contain a scene component")));
		if (RootComponent == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor->GetRootComponent()), static_cast<UObject*>(RootComponent), TEXT("RootComponent specifier should assign the AS Root property as the actor root")));
	}

	TEST_METHOD(ComponentSpecialTypeDeclarations)
	{

        FComponentDeclarationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageComponentSpecialTypeActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UArrowComponent Arrow;

				UPROPERTY(DefaultComponent, Attach=Root)
				UAudioComponent Audio;

				UPROPERTY(DefaultComponent)
				UInputComponent Input;

				UPROPERTY()
				bool ArrowValid = false;

				UPROPERTY()
				bool AudioValid = false;

				UPROPERTY()
				bool InputValid = false;

				UPROPERTY()
				bool SceneTypesAttached = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ArrowValid = Arrow != nullptr;
					AudioValid = Audio != nullptr;
					InputValid = Input != nullptr;
					SceneTypesAttached = ArrowValid && AudioValid && Arrow.IsAttachedTo(Root) && Audio.IsAttachedTo(Root);
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentSpecialTypeDeclarations.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentSpecialTypeActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special component type actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FObjectProperty* ArrowProperty = CastField<FObjectProperty>(ScriptClass->FindPropertyByName(TEXT("Arrow")));
		FObjectProperty* AudioProperty = CastField<FObjectProperty>(ScriptClass->FindPropertyByName(TEXT("Audio")));
		FObjectProperty* InputProperty = CastField<FObjectProperty>(ScriptClass->FindPropertyByName(TEXT("Input")));
		ASSERT_THAT(IsNotNull(ArrowProperty, TEXT("Arrow property should exist")));
		ASSERT_THAT(IsNotNull(AudioProperty, TEXT("Audio property should exist")));
		ASSERT_THAT(IsNotNull(InputProperty, TEXT("Input property should exist")));
		if (ArrowProperty == nullptr || AudioProperty == nullptr || InputProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ArrowProperty->PropertyClass->IsChildOf(UArrowComponent::StaticClass()), TEXT("Arrow property should use UArrowComponent")));
		ASSERT_THAT(IsTrue(AudioProperty->PropertyClass->IsChildOf(UAudioComponent::StaticClass()), TEXT("Audio property should use UAudioComponent")));
		ASSERT_THAT(IsTrue(InputProperty->PropertyClass->IsChildOf(UInputComponent::StaticClass()), TEXT("Input property should use UInputComponent")));

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special component type actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ArrowValid"), true, TEXT("UArrowComponent default component should be created"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("AudioValid"), true, TEXT("UAudioComponent default component should be created"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("InputValid"), true, TEXT("UInputComponent default component should be created"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("SceneTypesAttached"), true, TEXT("Arrow and Audio scene components should attach to Root"))));
	}

	TEST_METHOD(ComponentPropertySpecifiers)
	{

        FComponentDeclarationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageInstancedLogicObject : UObject
			{
				UPROPERTY()
				int Value = 19;
			}

			UCLASS()
			class ACoverageComponentPropertySpecifierActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root, ShowOnActor, EditAnywhere, BlueprintReadOnly)
				USceneComponent VisibleChild;

				UPROPERTY(Instanced)
				UCoverageInstancedLogicObject InlineObject;

				UPROPERTY()
				bool VisibleChildValid = false;

				UPROPERTY()
				bool InlineObjectAssigned = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					VisibleChildValid = VisibleChild != nullptr;
					InlineObject = Cast<UCoverageInstancedLogicObject>(NewObject(this, UCoverageInstancedLogicObject::StaticClass()));
					InlineObjectAssigned = InlineObject != nullptr && InlineObject.Value == 19;
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentPropertySpecifiers.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentPropertySpecifierActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component property specifier actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FProperty* VisibleChildProperty = ScriptClass->FindPropertyByName(TEXT("VisibleChild"));
		ASSERT_THAT(IsNotNull(VisibleChildProperty, TEXT("Default component property should exist")));
		if (VisibleChildProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(VisibleChildProperty->HasAnyPropertyFlags(CPF_Edit), TEXT("EditAnywhere/ShowOnActor should make the component property editable")));
		ASSERT_THAT(IsTrue(VisibleChildProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("BlueprintReadOnly should make the component property Blueprint visible")));
		ASSERT_THAT(IsTrue(VisibleChildProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("BlueprintReadOnly should set CPF_BlueprintReadOnly")));
		ASSERT_THAT(IsTrue(VisibleChildProperty->HasAnyPropertyFlags(CPF_InstancedReference | CPF_ExportObject), TEXT("DefaultComponent should be an instanced exported reference")));
		ASSERT_THAT(IsTrue(VisibleChildProperty->HasMetaData(TEXT("EditInline")), TEXT("ShowOnActor should add EditInline metadata")));

		FProperty* InlineObjectProperty = ScriptClass->FindPropertyByName(TEXT("InlineObject"));
		ASSERT_THAT(IsNotNull(InlineObjectProperty, TEXT("Instanced object property should exist")));
		if (InlineObjectProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(InlineObjectProperty->HasAnyPropertyFlags(CPF_PersistentInstance), TEXT("UPROPERTY(Instanced) should set persistent instance flags")));

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component property specifier actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("VisibleChildValid"), true, TEXT("Default component specifier property should create a component"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("InlineObjectAssigned"), true, TEXT("Instanced property should accept a runtime inline object"))));
	}

	TEST_METHOD(CustomScriptComponent)
	{

        FComponentDeclarationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCustomLogicComponent : UActorComponent
			{
				UPROPERTY()
				int CustomValue = 42;

				UPROPERTY()
				FString CustomName = "TestComponent";

				UFUNCTION()
				int GetDoubledValue()
				{
					return CustomValue * 2;
				}
			}

			UCLASS()
			class ACoverageComponentCustomScriptActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCustomLogicComponent CustomComp;

				UPROPERTY()
				int RetrievedValue = 0;

				UPROPERTY()
				FString RetrievedName;

				UPROPERTY()
				int DoubledValue = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (CustomComp != nullptr)
					{
						RetrievedValue = CustomComp.CustomValue;
						RetrievedName = CustomComp.CustomName;
						DoubledValue = CustomComp.GetDoubledValue();
					}
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentCustomScript.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentCustomScriptActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Custom script component actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Custom script component actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("RetrievedValue"), 42, TEXT("Should retrieve custom value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("RetrievedName"), FString(TEXT("TestComponent")), TEXT("Should retrieve custom name"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("DoubledValue"), 84, TEXT("Should calculate doubled value"))));
	}

	TEST_METHOD(CustomComponentReuseInheritanceAndInstantiation)
	{

        FComponentDeclarationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageReusableBaseComponent : UActorComponent
			{
				UPROPERTY()
				int BaseValue = 10;

				UFUNCTION()
				int ComputeValue()
				{
					return BaseValue;
				}
			}

			UCLASS()
			class UCoverageReusableDerivedComponent : UCoverageReusableBaseComponent
			{
				UPROPERTY()
				int DerivedValue = 5;

				UFUNCTION()
				int ComputeDerivedValue()
				{
					return ComputeValue() + DerivedValue;
				}
			}

			UCLASS()
			class ACoverageComponentReusableActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageReusableDerivedComponent DefaultReusable;

				UPROPERTY()
				UCoverageReusableDerivedComponent DynamicReusable;

				UPROPERTY()
				bool DefaultComponentValid = false;

				UPROPERTY()
				bool DynamicComponentValid = false;

				UPROPERTY()
				int CombinedValue = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					DynamicReusable = UCoverageReusableDerivedComponent::Create(this, n"DynamicReusable");

					DefaultComponentValid = DefaultReusable != nullptr;
					DynamicComponentValid = DynamicReusable != nullptr && DynamicReusable != DefaultReusable;

					if (DefaultReusable != nullptr && DynamicReusable != nullptr)
					{
						DefaultReusable.DerivedValue = 5;
						DynamicReusable.DerivedValue = 5;
						CombinedValue = DefaultReusable.ComputeDerivedValue() + DynamicReusable.ComputeDerivedValue();
					}
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentCustomReuseInheritance.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentReusableActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Reusable component actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* FirstActor = Fixture.Spawn(ScriptClass);
		AActor* SecondActor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(FirstActor, TEXT("First reusable component actor should spawn")));
		ASSERT_THAT(IsNotNull(SecondActor, TEXT("Second reusable component actor should spawn")));
		if (FirstActor == nullptr || SecondActor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, FirstActor, TEXT("DefaultComponentValid"), true, TEXT("First actor should receive reusable default component"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, FirstActor, TEXT("DynamicComponentValid"), true, TEXT("First actor should create a distinct reusable runtime component"))));
		ASSERT_THAT(IsTrue(ExpectComponentRegisteredByPath(*TestRunner, FirstActor, TEXT("DynamicReusable"), true, TEXT("First actor runtime component should register"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, FirstActor, TEXT("CombinedValue"), 30, TEXT("Component inheritance methods should work on first actor"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, SecondActor, TEXT("DefaultComponentValid"), true, TEXT("Second actor should receive reusable default component"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, SecondActor, TEXT("CombinedValue"), 30, TEXT("Component class should be reusable across actor instances"))));

		UObject* FirstDefaultObject = nullptr;
		UObject* SecondDefaultObject = nullptr;
		ASSERT_THAT(IsTrue(ReadObjectByPath(*TestRunner, FirstActor, TEXT("DefaultReusable"), FirstDefaultObject, TEXT("First default component should be readable"))));
		ASSERT_THAT(IsTrue(ReadObjectByPath(*TestRunner, SecondActor, TEXT("DefaultReusable"), SecondDefaultObject, TEXT("Second default component should be readable"))));
		ASSERT_THAT(IsTrue(FirstDefaultObject != nullptr && SecondDefaultObject != nullptr && FirstDefaultObject != SecondDefaultObject, TEXT("Reusable component instances should be distinct per actor")));
		if (FirstDefaultObject == nullptr || SecondDefaultObject == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(FirstDefaultObject->GetClass() == SecondDefaultObject->GetClass(), TEXT("Reusable component instances should share the generated component class")));
	}

};
}
#endif
