#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Subsystem/ScriptGameInstanceSubsystem.h"
#include "Subsystem/ScriptLocalPlayerSubsystem.h"
#include "Subsystem/ScriptWorldSubsystem.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;

TEST_CLASS_WITH_FLAGS(UClassBaseTypesCoverage, "Angelscript.UnitTest.Runtime",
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

	static int32 CountNonReturnParameters(const UFunction* Function)
	{
		if (Function == nullptr)
		{
			return 0;
		}

		int32 Count = 0;
		for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
		{
			if (!ParamIt->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				++Count;
			}
		}
		return Count;
	}
	TEST_METHOD(UClassBaseTypeDeclarations)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_BaseTypeDeclarations"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassBaseObject : UObject
			{
			}

			UCLASS()
			class ACoverageUClassBaseActor : AActor
			{
			}

			UCLASS()
			class UCoverageUClassBaseActorComponent : UActorComponent
			{
			}

			UCLASS()
			class UCoverageUClassBaseSceneComponent : USceneComponent
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassBaseTypeDeclarations.as"), ScriptSource)));

		UClass* ObjectClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassBaseObject"));
		UClass* ActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassBaseActor"));
		UClass* ActorComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassBaseActorComponent"));
		UClass* SceneComponentClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassBaseSceneComponent"));
		ASSERT_THAT(IsNotNull(ObjectClass, TEXT("UObject-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("AActor-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(ActorComponentClass, TEXT("UActorComponent-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(SceneComponentClass, TEXT("USceneComponent-derived UCLASS should be generated")));
		if (ObjectClass == nullptr || ActorClass == nullptr || ActorComponentClass == nullptr || SceneComponentClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ObjectClass->IsChildOf(UObject::StaticClass()), TEXT("Generated object should inherit UObject")));
		ASSERT_THAT(IsTrue(ActorClass->IsChildOf(AActor::StaticClass()), TEXT("Generated actor should inherit AActor")));
		ASSERT_THAT(IsTrue(ActorComponentClass->IsChildOf(UActorComponent::StaticClass()), TEXT("Generated component should inherit UActorComponent")));
		ASSERT_THAT(IsTrue(SceneComponentClass->IsChildOf(USceneComponent::StaticClass()), TEXT("Generated scene component should inherit USceneComponent")));
	}

	TEST_METHOD(UClassCommonEngineBaseDeclarations)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_CommonEngineBaseDeclarations"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassPawn : APawn
			{
			}

			UCLASS()
			class ACoverageUClassCharacter : ACharacter
			{
			}

			UCLASS()
			class ACoverageUClassPlayerController : APlayerController
			{
			}

			UCLASS()
			class ACoverageUClassGameMode : AGameModeBase
			{
			}

			UCLASS()
			class ACoverageUClassGameState : AGameStateBase
			{
			}

			UCLASS()
			class ACoverageUClassPlayerState : APlayerState
			{
			}

			UCLASS()
			class ACoverageUClassHUD : AHUD
			{
			}

			UCLASS()
			class UCoverageUClassUserWidget : UUserWidget
			{
			}

			UCLASS()
			class UCoverageUClassWorldSubsystem : UScriptWorldSubsystem
			{
			}

			UCLASS()
			class UCoverageUClassGameInstanceSubsystem : UScriptGameInstanceSubsystem
			{
			}

			UCLASS()
			class UCoverageUClassLocalPlayerSubsystem : UScriptLocalPlayerSubsystem
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassCommonEngineBaseDeclarations.as"), ScriptSource)));

		UClass* PawnClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassPawn"));
		UClass* CharacterClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassCharacter"));
		UClass* PlayerControllerClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassPlayerController"));
		UClass* GameModeClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassGameMode"));
		UClass* GameStateClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassGameState"));
		UClass* PlayerStateClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassPlayerState"));
		UClass* HUDClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassHUD"));
		UClass* UserWidgetClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassUserWidget"));
		UClass* WorldSubsystemClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassWorldSubsystem"));
		UClass* GameInstanceSubsystemClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassGameInstanceSubsystem"));
		UClass* LocalPlayerSubsystemClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassLocalPlayerSubsystem"));
		ASSERT_THAT(IsNotNull(PawnClass, TEXT("APawn-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(CharacterClass, TEXT("ACharacter-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(PlayerControllerClass, TEXT("APlayerController-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(GameModeClass, TEXT("AGameModeBase-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(GameStateClass, TEXT("AGameStateBase-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(PlayerStateClass, TEXT("APlayerState-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(HUDClass, TEXT("AHUD-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(UserWidgetClass, TEXT("UUserWidget-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(WorldSubsystemClass, TEXT("UScriptWorldSubsystem-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(GameInstanceSubsystemClass, TEXT("UScriptGameInstanceSubsystem-derived UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(LocalPlayerSubsystemClass, TEXT("UScriptLocalPlayerSubsystem-derived UCLASS should be generated")));
		if (PawnClass == nullptr || CharacterClass == nullptr || PlayerControllerClass == nullptr || GameModeClass == nullptr
			|| GameStateClass == nullptr || PlayerStateClass == nullptr || HUDClass == nullptr || UserWidgetClass == nullptr
			|| WorldSubsystemClass == nullptr || GameInstanceSubsystemClass == nullptr || LocalPlayerSubsystemClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(PawnClass->IsChildOf(APawn::StaticClass()), TEXT("Generated pawn should inherit APawn")));
		ASSERT_THAT(IsTrue(CharacterClass->IsChildOf(ACharacter::StaticClass()), TEXT("Generated character should inherit ACharacter")));
		ASSERT_THAT(IsTrue(PlayerControllerClass->IsChildOf(APlayerController::StaticClass()), TEXT("Generated player controller should inherit APlayerController")));
		ASSERT_THAT(IsTrue(GameModeClass->IsChildOf(AGameModeBase::StaticClass()), TEXT("Generated game mode should inherit AGameModeBase")));
		ASSERT_THAT(IsTrue(GameStateClass->IsChildOf(AGameStateBase::StaticClass()), TEXT("Generated game state should inherit AGameStateBase")));
		ASSERT_THAT(IsTrue(PlayerStateClass->IsChildOf(APlayerState::StaticClass()), TEXT("Generated player state should inherit APlayerState")));
		ASSERT_THAT(IsTrue(HUDClass->IsChildOf(AHUD::StaticClass()), TEXT("Generated HUD should inherit AHUD")));
		ASSERT_THAT(IsTrue(UserWidgetClass->IsChildOf(UUserWidget::StaticClass()), TEXT("Generated widget should inherit UUserWidget")));
		ASSERT_THAT(IsTrue(WorldSubsystemClass->IsChildOf(UScriptWorldSubsystem::StaticClass()), TEXT("Generated world subsystem should inherit UScriptWorldSubsystem")));
		ASSERT_THAT(IsTrue(GameInstanceSubsystemClass->IsChildOf(UScriptGameInstanceSubsystem::StaticClass()), TEXT("Generated game-instance subsystem should inherit UScriptGameInstanceSubsystem")));
		ASSERT_THAT(IsTrue(LocalPlayerSubsystemClass->IsChildOf(UScriptLocalPlayerSubsystem::StaticClass()), TEXT("Generated local-player subsystem should inherit UScriptLocalPlayerSubsystem")));
	}

	TEST_METHOD(UClassGameFrameworkReferenceSurface)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_GameFrameworkReferenceSurface"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassFrameworkCharacter : ACharacter
			{
				UPROPERTY()
				int Health = 44;

				UFUNCTION()
				int ReadHealth()
				{
					return Health;
				}
			}

			UCLASS()
			class ACoverageUClassFrameworkPlayerState : APlayerState
			{
				UPROPERTY()
				FString PublicName = "CoveragePlayer";

				UFUNCTION()
				FString BuildPlayerLabel(const FString&in Suffix)
				{
					return PublicName + "_" + Suffix;
				}
			}

			UCLASS()
			class ACoverageUClassFrameworkController : APlayerController
			{
				UPROPERTY()
				ACoverageUClassFrameworkCharacter CharacterRef;

				UPROPERTY()
				APlayerState PlayerStateRef;

				UPROPERTY()
				TSubclassOf<ACharacter> CharacterClass = ACoverageUClassFrameworkCharacter::StaticClass();

				UFUNCTION()
				void AssignRefs(ACoverageUClassFrameworkCharacter InCharacter, APlayerState InPlayerState)
				{
					CharacterRef = InCharacter;
					PlayerStateRef = InPlayerState;
				}
			}

			UCLASS()
			class ACoverageUClassFrameworkGameMode : AGameModeBase
			{
				UPROPERTY()
				TSubclassOf<APawn> PawnClassRef = ACoverageUClassFrameworkCharacter::StaticClass();

				UFUNCTION()
				int RoutePlayers(APlayerController NewPlayer, AController LeavingController)
				{
					return (NewPlayer != nullptr ? 10 : 0) + (LeavingController != nullptr ? 1 : 0);
				}
			}

			UCLASS()
			class ACoverageUClassFrameworkGameState : AGameStateBase
			{
				UPROPERTY()
				TArray<APlayerState> ScriptPlayerStates;

				UFUNCTION()
				void AddScriptPlayerState(APlayerState State)
				{
					ScriptPlayerStates.Add(State);
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassGameFrameworkReferenceSurface.as"), ScriptSource)));

		UClass* CharacterClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassFrameworkCharacter"));
		UClass* PlayerStateClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassFrameworkPlayerState"));
		UClass* ControllerClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassFrameworkController"));
		UClass* GameModeClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassFrameworkGameMode"));
		UClass* GameStateClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassFrameworkGameState"));
		ASSERT_THAT(IsNotNull(CharacterClass, TEXT("Character reference class should be generated")));
		ASSERT_THAT(IsNotNull(PlayerStateClass, TEXT("PlayerState reference class should be generated")));
		ASSERT_THAT(IsNotNull(ControllerClass, TEXT("PlayerController reference class should be generated")));
		ASSERT_THAT(IsNotNull(GameModeClass, TEXT("GameMode reference class should be generated")));
		ASSERT_THAT(IsNotNull(GameStateClass, TEXT("GameState reference class should be generated")));
		if (CharacterClass == nullptr || PlayerStateClass == nullptr || ControllerClass == nullptr || GameModeClass == nullptr || GameStateClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(CharacterClass->IsChildOf(ACharacter::StaticClass()), TEXT("Framework character should inherit ACharacter")));
		ASSERT_THAT(IsTrue(PlayerStateClass->IsChildOf(APlayerState::StaticClass()), TEXT("Framework player state should inherit APlayerState")));
		ASSERT_THAT(IsTrue(ControllerClass->IsChildOf(APlayerController::StaticClass()), TEXT("Framework controller should inherit APlayerController")));
		ASSERT_THAT(IsTrue(GameModeClass->IsChildOf(AGameModeBase::StaticClass()), TEXT("Framework game mode should inherit AGameModeBase")));
		ASSERT_THAT(IsTrue(GameStateClass->IsChildOf(AGameStateBase::StaticClass()), TEXT("Framework game state should inherit AGameStateBase")));

		FObjectPropertyBase* CharacterRefProperty = FindFProperty<FObjectPropertyBase>(ControllerClass, TEXT("CharacterRef"));
		FObjectPropertyBase* PlayerStateRefProperty = FindFProperty<FObjectPropertyBase>(ControllerClass, TEXT("PlayerStateRef"));
		FClassProperty* CharacterClassProperty = FindFProperty<FClassProperty>(ControllerClass, TEXT("CharacterClass"));
		ASSERT_THAT(IsNotNull(CharacterRefProperty, TEXT("Controller should reflect script character references")));
		ASSERT_THAT(IsNotNull(PlayerStateRefProperty, TEXT("Controller should reflect native player-state references")));
		ASSERT_THAT(IsNotNull(CharacterClassProperty, TEXT("Controller should reflect TSubclassOf<ACharacter>")));
		if (CharacterRefProperty == nullptr || PlayerStateRefProperty == nullptr || CharacterClassProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(CharacterClass, CharacterRefProperty->PropertyClass, TEXT("CharacterRef should preserve the script character class")));
		ASSERT_THAT(AreEqual(APlayerState::StaticClass(), PlayerStateRefProperty->PropertyClass, TEXT("PlayerStateRef should target native APlayerState")));
		ASSERT_THAT(IsTrue(CharacterClassProperty->MetaClass != nullptr && CharacterClassProperty->MetaClass->IsChildOf(ACharacter::StaticClass()), TEXT("CharacterClass should constrain TSubclassOf to ACharacter")));
		UObject* ControllerDefaultObject = ControllerClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(ControllerDefaultObject, TEXT("Controller CDO should exist")));
		if (ControllerDefaultObject == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(CharacterClass, CharacterClassProperty->GetPropertyValue_InContainer(ControllerDefaultObject), TEXT("TSubclassOf default should store the script character class")));

		UFunction* AssignRefsFunction = ControllerClass->FindFunctionByName(TEXT("AssignRefs"));
		ASSERT_THAT(IsNotNull(AssignRefsFunction, TEXT("Controller AssignRefs UFUNCTION should be generated")));
		if (AssignRefsFunction == nullptr)
		{
			return;
		}
		FObjectPropertyBase* InCharacterParam = FindFProperty<FObjectPropertyBase>(AssignRefsFunction, TEXT("InCharacter"));
		FObjectPropertyBase* InPlayerStateParam = FindFProperty<FObjectPropertyBase>(AssignRefsFunction, TEXT("InPlayerState"));
		ASSERT_THAT(IsNotNull(InCharacterParam, TEXT("AssignRefs should expose InCharacter")));
		ASSERT_THAT(IsNotNull(InPlayerStateParam, TEXT("AssignRefs should expose InPlayerState")));
		if (InCharacterParam == nullptr || InPlayerStateParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(CharacterClass, InCharacterParam->PropertyClass, TEXT("AssignRefs should preserve script character parameter type")));
		ASSERT_THAT(AreEqual(APlayerState::StaticClass(), InPlayerStateParam->PropertyClass, TEXT("AssignRefs should preserve native player-state parameter type")));
		ASSERT_THAT(AreEqual(2, CountNonReturnParameters(AssignRefsFunction), TEXT("AssignRefs should expose two object parameters")));

		FClassProperty* PawnClassProperty = FindFProperty<FClassProperty>(GameModeClass, TEXT("PawnClassRef"));
		UFunction* RoutePlayersFunction = GameModeClass->FindFunctionByName(TEXT("RoutePlayers"));
		ASSERT_THAT(IsNotNull(PawnClassProperty, TEXT("GameMode should reflect TSubclassOf<APawn>")));
		ASSERT_THAT(IsNotNull(RoutePlayersFunction, TEXT("GameMode RoutePlayers UFUNCTION should be generated")));
		if (PawnClassProperty == nullptr || RoutePlayersFunction == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(PawnClassProperty->MetaClass != nullptr && PawnClassProperty->MetaClass->IsChildOf(APawn::StaticClass()), TEXT("PawnClassRef should constrain TSubclassOf to APawn")));
		ASSERT_THAT(AreEqual(CharacterClass, PawnClassProperty->GetPropertyValue_InContainer(GameModeClass->GetDefaultObject()), TEXT("PawnClassRef default should accept a script ACharacter class")));
		FObjectPropertyBase* NewPlayerParam = FindFProperty<FObjectPropertyBase>(RoutePlayersFunction, TEXT("NewPlayer"));
		FObjectPropertyBase* LeavingControllerParam = FindFProperty<FObjectPropertyBase>(RoutePlayersFunction, TEXT("LeavingController"));
		ASSERT_THAT(IsNotNull(NewPlayerParam, TEXT("RoutePlayers should expose NewPlayer")));
		ASSERT_THAT(IsNotNull(LeavingControllerParam, TEXT("RoutePlayers should expose LeavingController")));
		if (NewPlayerParam == nullptr || LeavingControllerParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(APlayerController::StaticClass(), NewPlayerParam->PropertyClass, TEXT("RoutePlayers should preserve APlayerController parameter type")));
		ASSERT_THAT(AreEqual(AController::StaticClass(), LeavingControllerParam->PropertyClass, TEXT("RoutePlayers should preserve AController parameter type")));

		FArrayProperty* PlayerStatesProperty = FindFProperty<FArrayProperty>(GameStateClass, TEXT("ScriptPlayerStates"));
		UFunction* AddScriptPlayerStateFunction = GameStateClass->FindFunctionByName(TEXT("AddScriptPlayerState"));
		ASSERT_THAT(IsNotNull(PlayerStatesProperty, TEXT("GameState should reflect TArray<APlayerState>")));
		ASSERT_THAT(IsNotNull(AddScriptPlayerStateFunction, TEXT("GameState AddScriptPlayerState UFUNCTION should be generated")));
		if (PlayerStatesProperty == nullptr || AddScriptPlayerStateFunction == nullptr)
		{
			return;
		}
		FObjectPropertyBase* PlayerStateInnerProperty = CastField<FObjectPropertyBase>(PlayerStatesProperty->Inner);
		ASSERT_THAT(IsNotNull(PlayerStateInnerProperty, TEXT("ScriptPlayerStates inner should be an object property")));
		if (PlayerStateInnerProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(APlayerState::StaticClass(), PlayerStateInnerProperty->PropertyClass, TEXT("ScriptPlayerStates should contain APlayerState entries")));
		FObjectPropertyBase* AddStateParam = FindFProperty<FObjectPropertyBase>(AddScriptPlayerStateFunction, TEXT("State"));
		ASSERT_THAT(IsNotNull(AddStateParam, TEXT("AddScriptPlayerState should expose State")));
		if (AddStateParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(APlayerState::StaticClass(), AddStateParam->PropertyClass, TEXT("AddScriptPlayerState should preserve APlayerState parameter type")));
	}
};

#endif
