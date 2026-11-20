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

TEST_CLASS_WITH_FLAGS(UClassLifecycleSurfaceCoverage, "Angelscript.UnitTest.Runtime",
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
	TEST_METHOD(UClassCommonLifecycleFunctionSurface)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_CommonLifecycleFunctionSurface"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassSurfaceHUD : AHUD
			{
				UFUNCTION(BlueprintOverride)
				void DrawHUD(int SizeX, int SizeY)
				{
				}
			}

			UCLASS()
			class UCoverageUClassSurfaceWidget : UUserWidget
			{
				UFUNCTION(BlueprintOverride)
				void OnInitialized()
				{
				}

				UFUNCTION(BlueprintOverride)
				void Construct()
				{
				}

				UFUNCTION(BlueprintOverride)
				void Destruct()
				{
				}

				UFUNCTION(BlueprintOverride)
				void Tick(FGeometry MyGeometry, float InDeltaTime)
				{
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassCommonLifecycleFunctionSurface.as"), ScriptSource)));

		UClass* HUDClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassSurfaceHUD"));
		UClass* WidgetClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassSurfaceWidget"));
		ASSERT_THAT(IsNotNull(HUDClass, TEXT("HUD lifecycle surface class should be generated")));
		ASSERT_THAT(IsNotNull(WidgetClass, TEXT("Widget lifecycle surface class should be generated")));
		if (HUDClass == nullptr || WidgetClass == nullptr)
		{
			return;
		}

		UFunction* DrawHUDFunction = HUDClass->FindFunctionByName(TEXT("ReceiveDrawHUD"));
		ASSERT_THAT(IsNotNull(DrawHUDFunction, TEXT("AHUD DrawHUD override should route through ReceiveDrawHUD")));
		if (DrawHUDFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(DrawHUDFunction, TEXT("SizeX")), TEXT("ReceiveDrawHUD should expose SizeX")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(DrawHUDFunction, TEXT("SizeY")), TEXT("ReceiveDrawHUD should expose SizeY")));
		ASSERT_THAT(AreEqual(2, CountNonReturnParameters(DrawHUDFunction), TEXT("ReceiveDrawHUD should expose SizeX and SizeY parameters")));

		UFunction* OnInitializedFunction = WidgetClass->FindFunctionByName(TEXT("OnInitialized"));
		UFunction* ConstructFunction = WidgetClass->FindFunctionByName(TEXT("Construct"));
		UFunction* DestructFunction = WidgetClass->FindFunctionByName(TEXT("Destruct"));
		UFunction* WidgetTickFunction = WidgetClass->FindFunctionByName(TEXT("Tick"));
		ASSERT_THAT(IsNotNull(OnInitializedFunction, TEXT("UUserWidget OnInitialized override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(ConstructFunction, TEXT("UUserWidget Construct override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(DestructFunction, TEXT("UUserWidget Destruct override should generate a UFunction")));
		ASSERT_THAT(IsNotNull(WidgetTickFunction, TEXT("UUserWidget Tick override should generate a UFunction")));
		if (OnInitializedFunction == nullptr || ConstructFunction == nullptr || DestructFunction == nullptr || WidgetTickFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(OnInitializedFunction), TEXT("OnInitialized should expose no parameters")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(ConstructFunction), TEXT("Construct should expose no parameters")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(DestructFunction), TEXT("Destruct should expose no parameters")));
		ASSERT_THAT(AreEqual(2, CountNonReturnParameters(WidgetTickFunction), TEXT("Widget Tick should expose geometry and delta-time parameters")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStructProperty>(WidgetTickFunction, TEXT("MyGeometry")), TEXT("Widget Tick should expose MyGeometry")));
		ASSERT_THAT(IsTrue(
			FindFProperty<FDoubleProperty>(WidgetTickFunction, TEXT("InDeltaTime")) != nullptr
			|| FindFProperty<FFloatProperty>(WidgetTickFunction, TEXT("InDeltaTime")) != nullptr,
			TEXT("Widget Tick should expose a float-backed delta-time parameter")));
	}

	TEST_METHOD(UClassSubsystemFunctionSurface)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_SubsystemFunctionSurface"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class UCoverageUClassSurfaceWorldSubsystem : UScriptWorldSubsystem
			{
				UFUNCTION(BlueprintOverride)
				bool ShouldCreateSubsystem(UObject Outer) const
				{
					return Outer != nullptr;
				}

				UFUNCTION(BlueprintOverride)
				void Initialize()
				{
				}

				UFUNCTION(BlueprintOverride)
				void Deinitialize()
				{
				}

				UFUNCTION(BlueprintOverride)
				void PostInitialize()
				{
				}

				UFUNCTION(BlueprintOverride)
				void OnWorldBeginPlay()
				{
				}

				UFUNCTION(BlueprintOverride)
				void OnWorldComponentsUpdated()
				{
				}

				UFUNCTION(BlueprintOverride)
				void UpdateStreamingState()
				{
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaTime)
				{
				}
			}

			UCLASS()
			class UCoverageUClassSurfaceGameInstanceSubsystem : UScriptGameInstanceSubsystem
			{
				UFUNCTION(BlueprintOverride)
				bool ShouldCreateSubsystem(UObject Outer) const
				{
					return Outer != nullptr;
				}

				UFUNCTION(BlueprintOverride)
				void Initialize()
				{
				}

				UFUNCTION(BlueprintOverride)
				void Deinitialize()
				{
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaTime)
				{
				}
			}

			UCLASS()
			class UCoverageUClassSurfaceLocalPlayerSubsystem : UScriptLocalPlayerSubsystem
			{
				UFUNCTION(BlueprintOverride)
				bool ShouldCreateSubsystem(UObject Outer) const
				{
					return Outer != nullptr;
				}

				UFUNCTION(BlueprintOverride)
				void Initialize()
				{
				}

				UFUNCTION(BlueprintOverride)
				void Deinitialize()
				{
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassSubsystemFunctionSurface.as"), ScriptSource)));

		UClass* WorldSubsystemClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassSurfaceWorldSubsystem"));
		UClass* GameInstanceSubsystemClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassSurfaceGameInstanceSubsystem"));
		UClass* LocalPlayerSubsystemClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassSurfaceLocalPlayerSubsystem"));
		ASSERT_THAT(IsNotNull(WorldSubsystemClass, TEXT("World subsystem function surface class should be generated")));
		ASSERT_THAT(IsNotNull(GameInstanceSubsystemClass, TEXT("Game-instance subsystem function surface class should be generated")));
		ASSERT_THAT(IsNotNull(LocalPlayerSubsystemClass, TEXT("Local-player subsystem function surface class should be generated")));
		if (WorldSubsystemClass == nullptr || GameInstanceSubsystemClass == nullptr || LocalPlayerSubsystemClass == nullptr)
		{
			return;
		}

		UFunction* WorldShouldCreateFunction = WorldSubsystemClass->FindFunctionByName(TEXT("BP_ShouldCreateSubsystem"));
		UFunction* WorldInitializeFunction = WorldSubsystemClass->FindFunctionByName(TEXT("BP_Initialize"));
		UFunction* WorldDeinitializeFunction = WorldSubsystemClass->FindFunctionByName(TEXT("BP_Deinitialize"));
		UFunction* WorldPostInitializeFunction = WorldSubsystemClass->FindFunctionByName(TEXT("BP_PostInitialize"));
		UFunction* WorldBeginPlayFunction = WorldSubsystemClass->FindFunctionByName(TEXT("BP_OnWorldBeginPlay"));
		UFunction* WorldComponentsUpdatedFunction = WorldSubsystemClass->FindFunctionByName(TEXT("BP_OnWorldComponentsUpdated"));
		UFunction* WorldUpdateStreamingFunction = WorldSubsystemClass->FindFunctionByName(TEXT("BP_UpdateStreamingState"));
		UFunction* WorldTickFunction = WorldSubsystemClass->FindFunctionByName(TEXT("BP_Tick"));
		ASSERT_THAT(IsNotNull(WorldShouldCreateFunction, TEXT("World subsystem ShouldCreateSubsystem should route to BP_ShouldCreateSubsystem")));
		ASSERT_THAT(IsNotNull(WorldInitializeFunction, TEXT("World subsystem Initialize should route to BP_Initialize")));
		ASSERT_THAT(IsNotNull(WorldDeinitializeFunction, TEXT("World subsystem Deinitialize should route to BP_Deinitialize")));
		ASSERT_THAT(IsNotNull(WorldPostInitializeFunction, TEXT("World subsystem PostInitialize should route to BP_PostInitialize")));
		ASSERT_THAT(IsNotNull(WorldBeginPlayFunction, TEXT("World subsystem OnWorldBeginPlay should route to BP_OnWorldBeginPlay")));
		ASSERT_THAT(IsNotNull(WorldComponentsUpdatedFunction, TEXT("World subsystem OnWorldComponentsUpdated should route to BP_OnWorldComponentsUpdated")));
		ASSERT_THAT(IsNotNull(WorldUpdateStreamingFunction, TEXT("World subsystem UpdateStreamingState should route to BP_UpdateStreamingState")));
		ASSERT_THAT(IsNotNull(WorldTickFunction, TEXT("World subsystem Tick should route to BP_Tick")));
		if (WorldShouldCreateFunction == nullptr || WorldInitializeFunction == nullptr || WorldDeinitializeFunction == nullptr
			|| WorldPostInitializeFunction == nullptr || WorldBeginPlayFunction == nullptr || WorldComponentsUpdatedFunction == nullptr
			|| WorldUpdateStreamingFunction == nullptr || WorldTickFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(1, CountNonReturnParameters(WorldShouldCreateFunction), TEXT("World ShouldCreateSubsystem should expose Outer")));
		ASSERT_THAT(IsNotNull(FindFProperty<FBoolProperty>(WorldShouldCreateFunction, TEXT("ReturnValue")), TEXT("World ShouldCreateSubsystem should return bool")));
		FObjectPropertyBase* WorldOuterParam = FindFProperty<FObjectPropertyBase>(WorldShouldCreateFunction, TEXT("Outer"));
		ASSERT_THAT(IsNotNull(WorldOuterParam, TEXT("World ShouldCreateSubsystem should expose UObject Outer")));
		if (WorldOuterParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(UObject::StaticClass(), WorldOuterParam->PropertyClass, TEXT("World ShouldCreateSubsystem Outer should target UObject")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(WorldInitializeFunction), TEXT("World Initialize should expose no parameters")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(WorldDeinitializeFunction), TEXT("World Deinitialize should expose no parameters")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(WorldPostInitializeFunction), TEXT("World PostInitialize should expose no parameters")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(WorldBeginPlayFunction), TEXT("World OnWorldBeginPlay should expose no parameters")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(WorldComponentsUpdatedFunction), TEXT("World OnWorldComponentsUpdated should expose no parameters")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(WorldUpdateStreamingFunction), TEXT("World UpdateStreamingState should expose no parameters")));
		ASSERT_THAT(AreEqual(1, CountNonReturnParameters(WorldTickFunction), TEXT("World Tick should expose DeltaTime")));
		ASSERT_THAT(IsTrue(
			FindFProperty<FDoubleProperty>(WorldTickFunction, TEXT("DeltaTime")) != nullptr
			|| FindFProperty<FFloatProperty>(WorldTickFunction, TEXT("DeltaTime")) != nullptr,
			TEXT("World Tick should expose DeltaTime")));

		UFunction* GameInstanceShouldCreateFunction = GameInstanceSubsystemClass->FindFunctionByName(TEXT("BP_ShouldCreateSubsystem"));
		UFunction* GameInstanceInitializeFunction = GameInstanceSubsystemClass->FindFunctionByName(TEXT("BP_Initialize"));
		UFunction* GameInstanceDeinitializeFunction = GameInstanceSubsystemClass->FindFunctionByName(TEXT("BP_Deinitialize"));
		UFunction* GameInstanceTickFunction = GameInstanceSubsystemClass->FindFunctionByName(TEXT("BP_Tick"));
		ASSERT_THAT(IsNotNull(GameInstanceShouldCreateFunction, TEXT("Game-instance subsystem ShouldCreateSubsystem should route to BP_ShouldCreateSubsystem")));
		ASSERT_THAT(IsNotNull(GameInstanceInitializeFunction, TEXT("Game-instance subsystem Initialize should route to BP_Initialize")));
		ASSERT_THAT(IsNotNull(GameInstanceDeinitializeFunction, TEXT("Game-instance subsystem Deinitialize should route to BP_Deinitialize")));
		ASSERT_THAT(IsNotNull(GameInstanceTickFunction, TEXT("Game-instance subsystem Tick should route to BP_Tick")));
		if (GameInstanceShouldCreateFunction == nullptr || GameInstanceInitializeFunction == nullptr
			|| GameInstanceDeinitializeFunction == nullptr || GameInstanceTickFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(1, CountNonReturnParameters(GameInstanceShouldCreateFunction), TEXT("Game-instance ShouldCreateSubsystem should expose Outer")));
		ASSERT_THAT(IsNotNull(FindFProperty<FBoolProperty>(GameInstanceShouldCreateFunction, TEXT("ReturnValue")), TEXT("Game-instance ShouldCreateSubsystem should return bool")));
		FObjectPropertyBase* GameInstanceOuterParam = FindFProperty<FObjectPropertyBase>(GameInstanceShouldCreateFunction, TEXT("Outer"));
		ASSERT_THAT(IsNotNull(GameInstanceOuterParam, TEXT("Game-instance ShouldCreateSubsystem should expose UObject Outer")));
		if (GameInstanceOuterParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(UObject::StaticClass(), GameInstanceOuterParam->PropertyClass, TEXT("Game-instance ShouldCreateSubsystem Outer should target UObject")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(GameInstanceInitializeFunction), TEXT("Game-instance Initialize should expose no parameters")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(GameInstanceDeinitializeFunction), TEXT("Game-instance Deinitialize should expose no parameters")));
		ASSERT_THAT(AreEqual(1, CountNonReturnParameters(GameInstanceTickFunction), TEXT("Game-instance Tick should expose DeltaTime")));
		ASSERT_THAT(IsTrue(
			FindFProperty<FDoubleProperty>(GameInstanceTickFunction, TEXT("DeltaTime")) != nullptr
			|| FindFProperty<FFloatProperty>(GameInstanceTickFunction, TEXT("DeltaTime")) != nullptr,
			TEXT("Game-instance Tick should expose DeltaTime")));

		UFunction* LocalPlayerShouldCreateFunction = LocalPlayerSubsystemClass->FindFunctionByName(TEXT("BP_ShouldCreateSubsystem"));
		UFunction* LocalPlayerInitializeFunction = LocalPlayerSubsystemClass->FindFunctionByName(TEXT("BP_Initialize"));
		UFunction* LocalPlayerDeinitializeFunction = LocalPlayerSubsystemClass->FindFunctionByName(TEXT("BP_Deinitialize"));
		ASSERT_THAT(IsNotNull(LocalPlayerShouldCreateFunction, TEXT("Local-player subsystem ShouldCreateSubsystem should route to BP_ShouldCreateSubsystem")));
		ASSERT_THAT(IsNotNull(LocalPlayerInitializeFunction, TEXT("Local-player subsystem Initialize should route to BP_Initialize")));
		ASSERT_THAT(IsNotNull(LocalPlayerDeinitializeFunction, TEXT("Local-player subsystem Deinitialize should route to BP_Deinitialize")));
		if (LocalPlayerShouldCreateFunction == nullptr || LocalPlayerInitializeFunction == nullptr || LocalPlayerDeinitializeFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(1, CountNonReturnParameters(LocalPlayerShouldCreateFunction), TEXT("Local-player ShouldCreateSubsystem should expose Outer")));
		ASSERT_THAT(IsNotNull(FindFProperty<FBoolProperty>(LocalPlayerShouldCreateFunction, TEXT("ReturnValue")), TEXT("Local-player ShouldCreateSubsystem should return bool")));
		FObjectPropertyBase* LocalPlayerOuterParam = FindFProperty<FObjectPropertyBase>(LocalPlayerShouldCreateFunction, TEXT("Outer"));
		ASSERT_THAT(IsNotNull(LocalPlayerOuterParam, TEXT("Local-player ShouldCreateSubsystem should expose UObject Outer")));
		if (LocalPlayerOuterParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(UObject::StaticClass(), LocalPlayerOuterParam->PropertyClass, TEXT("Local-player ShouldCreateSubsystem Outer should target UObject")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(LocalPlayerInitializeFunction), TEXT("Local-player Initialize should expose no parameters")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(LocalPlayerDeinitializeFunction), TEXT("Local-player Deinitialize should expose no parameters")));
	}

	TEST_METHOD(UClassGameFrameworkEventFunctionSurface)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_GameFrameworkEventFunctionSurface"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassEventCharacter : ACharacter
			{
				UFUNCTION(BlueprintOverride)
				void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
				{
				}

				UFUNCTION(BlueprintOverride)
				void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
				{
				}

				UFUNCTION(BlueprintOverride)
				void UpdateCustomMovement(float DeltaTime)
				{
				}
			}

			UCLASS()
			class ACoverageUClassEventGameMode : AGameModeBase
			{
				UFUNCTION(BlueprintOverride)
				void OnPostLogin(APlayerController NewPlayer)
				{
				}

				UFUNCTION(BlueprintOverride)
				void OnLogout(AController ExitingController)
				{
				}

				UFUNCTION(BlueprintOverride)
				void OnChangeName(AController Other, const FString&in NewName, bool bNameChange)
				{
				}

				UFUNCTION(BlueprintOverride)
				void OnRestartPlayer(AController NewPlayer)
				{
				}

				UFUNCTION(BlueprintOverride)
				void OnSwapPlayerControllers(APlayerController OldPC, APlayerController NewPC)
				{
				}
			}

			UCLASS()
			class ACoverageUClassEventPlayerState : APlayerState
			{
				UFUNCTION(BlueprintOverride)
				void OverrideWith(APlayerState OldPlayerState)
				{
				}

				UFUNCTION(BlueprintOverride)
				void CopyProperties(APlayerState NewPlayerState)
				{
				}
			}

			UCLASS()
			class ACoverageUClassEventGameState : AGameStateBase
			{
				UPROPERTY(ReplicatedUsing=OnRep_CoverageFlag)
				bool bCoverageFlag = false;

				UFUNCTION()
				void OnRep_CoverageFlag()
				{
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassGameFrameworkEventFunctionSurface.as"), ScriptSource)));

		UClass* CharacterClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassEventCharacter"));
		UClass* GameModeClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassEventGameMode"));
		UClass* PlayerStateClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassEventPlayerState"));
		UClass* GameStateClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassEventGameState"));
		ASSERT_THAT(IsNotNull(CharacterClass, TEXT("Character event surface class should be generated")));
		ASSERT_THAT(IsNotNull(GameModeClass, TEXT("GameMode event surface class should be generated")));
		ASSERT_THAT(IsNotNull(PlayerStateClass, TEXT("PlayerState event surface class should be generated")));
		ASSERT_THAT(IsNotNull(GameStateClass, TEXT("GameState event surface class should be generated")));
		if (CharacterClass == nullptr || GameModeClass == nullptr || PlayerStateClass == nullptr || GameStateClass == nullptr)
		{
			return;
		}

		UFunction* OnStartCrouchFunction = CharacterClass->FindFunctionByName(TEXT("K2_OnStartCrouch"));
		UFunction* OnEndCrouchFunction = CharacterClass->FindFunctionByName(TEXT("K2_OnEndCrouch"));
		UFunction* UpdateCustomMovementFunction = CharacterClass->FindFunctionByName(TEXT("K2_UpdateCustomMovement"));
		ASSERT_THAT(IsNotNull(OnStartCrouchFunction, TEXT("ACharacter OnStartCrouch ScriptName override should route through K2_OnStartCrouch")));
		ASSERT_THAT(IsNotNull(OnEndCrouchFunction, TEXT("ACharacter OnEndCrouch ScriptName override should route through K2_OnEndCrouch")));
		ASSERT_THAT(IsNotNull(UpdateCustomMovementFunction, TEXT("ACharacter UpdateCustomMovement ScriptName override should route through K2_UpdateCustomMovement")));
		if (OnStartCrouchFunction == nullptr || OnEndCrouchFunction == nullptr || UpdateCustomMovementFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(2, CountNonReturnParameters(OnStartCrouchFunction), TEXT("OnStartCrouch should expose two float parameters")));
		ASSERT_THAT(AreEqual(2, CountNonReturnParameters(OnEndCrouchFunction), TEXT("OnEndCrouch should expose two float parameters")));
		ASSERT_THAT(IsTrue(
			FindFProperty<FDoubleProperty>(OnStartCrouchFunction, TEXT("HalfHeightAdjust")) != nullptr
			|| FindFProperty<FFloatProperty>(OnStartCrouchFunction, TEXT("HalfHeightAdjust")) != nullptr,
			TEXT("OnStartCrouch should expose HalfHeightAdjust")));
		ASSERT_THAT(IsTrue(
			FindFProperty<FDoubleProperty>(OnStartCrouchFunction, TEXT("ScaledHalfHeightAdjust")) != nullptr
			|| FindFProperty<FFloatProperty>(OnStartCrouchFunction, TEXT("ScaledHalfHeightAdjust")) != nullptr,
			TEXT("OnStartCrouch should expose ScaledHalfHeightAdjust")));
		ASSERT_THAT(IsTrue(
			FindFProperty<FDoubleProperty>(OnEndCrouchFunction, TEXT("HalfHeightAdjust")) != nullptr
			|| FindFProperty<FFloatProperty>(OnEndCrouchFunction, TEXT("HalfHeightAdjust")) != nullptr,
			TEXT("OnEndCrouch should expose HalfHeightAdjust")));
		ASSERT_THAT(IsTrue(
			FindFProperty<FDoubleProperty>(OnEndCrouchFunction, TEXT("ScaledHalfHeightAdjust")) != nullptr
			|| FindFProperty<FFloatProperty>(OnEndCrouchFunction, TEXT("ScaledHalfHeightAdjust")) != nullptr,
			TEXT("OnEndCrouch should expose ScaledHalfHeightAdjust")));
		ASSERT_THAT(AreEqual(1, CountNonReturnParameters(UpdateCustomMovementFunction), TEXT("UpdateCustomMovement should expose one delta-time parameter")));
		ASSERT_THAT(IsTrue(
			FindFProperty<FDoubleProperty>(UpdateCustomMovementFunction, TEXT("DeltaTime")) != nullptr
			|| FindFProperty<FFloatProperty>(UpdateCustomMovementFunction, TEXT("DeltaTime")) != nullptr,
			TEXT("UpdateCustomMovement should expose DeltaTime")));

		UFunction* PostLoginFunction = GameModeClass->FindFunctionByName(TEXT("K2_PostLogin"));
		UFunction* LogoutFunction = GameModeClass->FindFunctionByName(TEXT("K2_OnLogout"));
		UFunction* ChangeNameFunction = GameModeClass->FindFunctionByName(TEXT("K2_OnChangeName"));
		UFunction* RestartPlayerFunction = GameModeClass->FindFunctionByName(TEXT("K2_OnRestartPlayer"));
		UFunction* SwapPlayerControllersFunction = GameModeClass->FindFunctionByName(TEXT("K2_OnSwapPlayerControllers"));
		ASSERT_THAT(IsNotNull(PostLoginFunction, TEXT("AGameModeBase OnPostLogin ScriptName override should route through K2_PostLogin")));
		ASSERT_THAT(IsNotNull(LogoutFunction, TEXT("AGameModeBase OnLogout ScriptName override should route through K2_OnLogout")));
		ASSERT_THAT(IsNotNull(ChangeNameFunction, TEXT("AGameModeBase OnChangeName ScriptName override should route through K2_OnChangeName")));
		ASSERT_THAT(IsNotNull(RestartPlayerFunction, TEXT("AGameModeBase OnRestartPlayer ScriptName override should route through K2_OnRestartPlayer")));
		ASSERT_THAT(IsNotNull(SwapPlayerControllersFunction, TEXT("AGameModeBase OnSwapPlayerControllers ScriptName override should route through K2_OnSwapPlayerControllers")));
		if (PostLoginFunction == nullptr || LogoutFunction == nullptr || ChangeNameFunction == nullptr || RestartPlayerFunction == nullptr || SwapPlayerControllersFunction == nullptr)
		{
			return;
		}

		FObjectPropertyBase* PostLoginPlayerParam = FindFProperty<FObjectPropertyBase>(PostLoginFunction, TEXT("NewPlayer"));
		FObjectPropertyBase* LogoutControllerParam = FindFProperty<FObjectPropertyBase>(LogoutFunction, TEXT("ExitingController"));
		FObjectPropertyBase* ChangeNameControllerParam = FindFProperty<FObjectPropertyBase>(ChangeNameFunction, TEXT("Other"));
		FStrProperty* ChangeNameParam = FindFProperty<FStrProperty>(ChangeNameFunction, TEXT("NewName"));
		FBoolProperty* NameChangeParam = FindFProperty<FBoolProperty>(ChangeNameFunction, TEXT("bNameChange"));
		FObjectPropertyBase* RestartControllerParam = FindFProperty<FObjectPropertyBase>(RestartPlayerFunction, TEXT("NewPlayer"));
		FObjectPropertyBase* SwapOldControllerParam = FindFProperty<FObjectPropertyBase>(SwapPlayerControllersFunction, TEXT("OldPC"));
		FObjectPropertyBase* SwapNewControllerParam = FindFProperty<FObjectPropertyBase>(SwapPlayerControllersFunction, TEXT("NewPC"));
		ASSERT_THAT(IsNotNull(PostLoginPlayerParam, TEXT("OnPostLogin should expose NewPlayer")));
		ASSERT_THAT(IsNotNull(LogoutControllerParam, TEXT("OnLogout should expose ExitingController")));
		ASSERT_THAT(IsNotNull(ChangeNameControllerParam, TEXT("OnChangeName should expose Other")));
		ASSERT_THAT(IsNotNull(ChangeNameParam, TEXT("OnChangeName should expose NewName")));
		ASSERT_THAT(IsNotNull(NameChangeParam, TEXT("OnChangeName should expose bNameChange")));
		ASSERT_THAT(IsNotNull(RestartControllerParam, TEXT("OnRestartPlayer should expose NewPlayer")));
		ASSERT_THAT(IsNotNull(SwapOldControllerParam, TEXT("OnSwapPlayerControllers should expose OldPC")));
		ASSERT_THAT(IsNotNull(SwapNewControllerParam, TEXT("OnSwapPlayerControllers should expose NewPC")));
		if (PostLoginPlayerParam == nullptr || LogoutControllerParam == nullptr || ChangeNameControllerParam == nullptr || ChangeNameParam == nullptr
			|| NameChangeParam == nullptr || RestartControllerParam == nullptr || SwapOldControllerParam == nullptr || SwapNewControllerParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(APlayerController::StaticClass(), PostLoginPlayerParam->PropertyClass, TEXT("OnPostLogin should preserve APlayerController parameter type")));
		ASSERT_THAT(AreEqual(AController::StaticClass(), LogoutControllerParam->PropertyClass, TEXT("OnLogout should preserve AController parameter type")));
		ASSERT_THAT(AreEqual(AController::StaticClass(), ChangeNameControllerParam->PropertyClass, TEXT("OnChangeName should preserve AController parameter type")));
		ASSERT_THAT(IsFalse(ChangeNameParam->HasAnyPropertyFlags(CPF_ConstParm), TEXT("OnChangeName NewName currently drops CPF_ConstParm on the generated UFunction")));
		ASSERT_THAT(IsFalse(ChangeNameParam->HasAnyPropertyFlags(CPF_OutParm | CPF_ReferenceParm), TEXT("OnChangeName NewName currently reflects as a by-value FString parameter boundary")));
		ASSERT_THAT(AreEqual(AController::StaticClass(), RestartControllerParam->PropertyClass, TEXT("OnRestartPlayer should preserve AController parameter type")));
		ASSERT_THAT(AreEqual(APlayerController::StaticClass(), SwapOldControllerParam->PropertyClass, TEXT("OnSwapPlayerControllers should preserve OldPC type")));
		ASSERT_THAT(AreEqual(APlayerController::StaticClass(), SwapNewControllerParam->PropertyClass, TEXT("OnSwapPlayerControllers should preserve NewPC type")));
		ASSERT_THAT(AreEqual(1, CountNonReturnParameters(PostLoginFunction), TEXT("OnPostLogin should expose one parameter")));
		ASSERT_THAT(AreEqual(1, CountNonReturnParameters(LogoutFunction), TEXT("OnLogout should expose one parameter")));
		ASSERT_THAT(AreEqual(3, CountNonReturnParameters(ChangeNameFunction), TEXT("OnChangeName should expose controller, name, and flag")));
		ASSERT_THAT(AreEqual(1, CountNonReturnParameters(RestartPlayerFunction), TEXT("OnRestartPlayer should expose one controller parameter")));
		ASSERT_THAT(AreEqual(2, CountNonReturnParameters(SwapPlayerControllersFunction), TEXT("OnSwapPlayerControllers should expose old and new controller parameters")));

		UFunction* OverrideWithFunction = PlayerStateClass->FindFunctionByName(TEXT("ReceiveOverrideWith"));
		UFunction* CopyPropertiesFunction = PlayerStateClass->FindFunctionByName(TEXT("ReceiveCopyProperties"));
		ASSERT_THAT(IsNotNull(OverrideWithFunction, TEXT("APlayerState OverrideWith display-name override should route through ReceiveOverrideWith")));
		ASSERT_THAT(IsNotNull(CopyPropertiesFunction, TEXT("APlayerState CopyProperties display-name override should route through ReceiveCopyProperties")));
		if (OverrideWithFunction == nullptr || CopyPropertiesFunction == nullptr)
		{
			return;
		}

		FObjectPropertyBase* OverrideWithParam = FindFProperty<FObjectPropertyBase>(OverrideWithFunction, TEXT("OldPlayerState"));
		FObjectPropertyBase* CopyPropertiesParam = FindFProperty<FObjectPropertyBase>(CopyPropertiesFunction, TEXT("NewPlayerState"));
		ASSERT_THAT(IsNotNull(OverrideWithParam, TEXT("OverrideWith should expose OldPlayerState")));
		ASSERT_THAT(IsNotNull(CopyPropertiesParam, TEXT("CopyProperties should expose NewPlayerState")));
		if (OverrideWithParam == nullptr || CopyPropertiesParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(APlayerState::StaticClass(), OverrideWithParam->PropertyClass, TEXT("OverrideWith should preserve APlayerState parameter type")));
		ASSERT_THAT(AreEqual(APlayerState::StaticClass(), CopyPropertiesParam->PropertyClass, TEXT("CopyProperties should preserve APlayerState parameter type")));
		ASSERT_THAT(AreEqual(1, CountNonReturnParameters(OverrideWithFunction), TEXT("OverrideWith should expose one player-state parameter")));
		ASSERT_THAT(AreEqual(1, CountNonReturnParameters(CopyPropertiesFunction), TEXT("CopyProperties should expose one player-state parameter")));

		FBoolProperty* CoverageFlagProperty = FindFProperty<FBoolProperty>(GameStateClass, TEXT("bCoverageFlag"));
		UFunction* RepNotifyFunction = GameStateClass->FindFunctionByName(TEXT("OnRep_CoverageFlag"));
		ASSERT_THAT(IsNotNull(CoverageFlagProperty, TEXT("GameState should reflect ReplicatedUsing flag property")));
		ASSERT_THAT(IsNotNull(RepNotifyFunction, TEXT("GameState should reflect RepNotify function")));
		if (CoverageFlagProperty == nullptr || RepNotifyFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(CoverageFlagProperty->HasAnyPropertyFlags(CPF_Net), TEXT("ReplicatedUsing should set CPF_Net on the GameState property")));
		ASSERT_THAT(AreEqual(FName(TEXT("OnRep_CoverageFlag")), CoverageFlagProperty->RepNotifyFunc, TEXT("ReplicatedUsing should bind the GameState notify function")));
		ASSERT_THAT(AreEqual(0, CountNonReturnParameters(RepNotifyFunction), TEXT("RepNotify function should expose no parameters")));
	}
};

#endif
