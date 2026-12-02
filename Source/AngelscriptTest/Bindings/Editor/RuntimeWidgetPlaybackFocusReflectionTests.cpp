#include "CQTest.h"
#include "Animation/WidgetAnimation.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Widget.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetPlaybackFocusReflectionTests
{
TEST_CLASS_WITH_FLAGS(WidgetPlaybackFocusReflection,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(WidgetAnimationPlaybackReflectionSurfaces)
	{
		auto CountParameters = [](const UFunction* Function) -> int32
		{
			int32 Count = 0;
			for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				if (!ParamIt->HasAnyPropertyFlags(CPF_ReturnParm))
				{
					++Count;
				}
			}
			return Count;
		};
		auto HasWidgetAnimationParameter = [](const UFunction* Function) -> bool
		{
			for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				const FObjectProperty* ObjectParam = CastField<FObjectProperty>(*ParamIt);
				if (ObjectParam != nullptr
					&& ObjectParam->PropertyClass != nullptr
					&& ObjectParam->PropertyClass->IsChildOf(UWidgetAnimation::StaticClass()))
				{
					return true;
				}
			}
			return false;
		};
		auto HasBoolReturn = [](const UFunction* Function) -> bool
		{
			for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				if (ParamIt->HasAnyPropertyFlags(CPF_ReturnParm) && ParamIt->IsA<FBoolProperty>())
				{
					return true;
				}
			}
			return false;
		};

		UClass* UserWidgetClass = UUserWidget::StaticClass();
		UFunction* PlayAnimationFunction = UserWidgetClass->FindFunctionByName(TEXT("PlayAnimation"));
		UFunction* StopAnimationFunction = UserWidgetClass->FindFunctionByName(TEXT("StopAnimation"));
		UFunction* PauseAnimationFunction = UserWidgetClass->FindFunctionByName(TEXT("PauseAnimation"));
		UFunction* ReverseAnimationFunction = UserWidgetClass->FindFunctionByName(TEXT("ReverseAnimation"));
		UFunction* IsAnimationPlayingFunction = UserWidgetClass->FindFunctionByName(TEXT("IsAnimationPlaying"));
		UFunction* GetAnimationCurrentTimeFunction = UserWidgetClass->FindFunctionByName(TEXT("GetAnimationCurrentTime"));
		UFunction* SetAnimationCurrentTimeFunction = UserWidgetClass->FindFunctionByName(TEXT("SetAnimationCurrentTime"));
		UFunction* SetNumLoopsToPlayFunction = UserWidgetClass->FindFunctionByName(TEXT("SetNumLoopsToPlay"));
		UFunction* SetPlaybackSpeedFunction = UserWidgetClass->FindFunctionByName(TEXT("SetPlaybackSpeed"));
		UFunction* IsAnimationPlayingForwardFunction = UserWidgetClass->FindFunctionByName(TEXT("IsAnimationPlayingForward"));
		UFunction* BindStartedFunction = UserWidgetClass->FindFunctionByName(TEXT("BindToAnimationStarted"));
		UFunction* BindFinishedFunction = UserWidgetClass->FindFunctionByName(TEXT("BindToAnimationFinished"));
		ASSERT_THAT(IsNotNull(PlayAnimationFunction, TEXT("UUserWidget.PlayAnimation should remain reflected")));
		ASSERT_THAT(IsNotNull(StopAnimationFunction, TEXT("UUserWidget.StopAnimation should remain reflected")));
		ASSERT_THAT(IsNotNull(PauseAnimationFunction, TEXT("UUserWidget.PauseAnimation should remain reflected")));
		ASSERT_THAT(IsNotNull(ReverseAnimationFunction, TEXT("UUserWidget.ReverseAnimation should remain reflected")));
		ASSERT_THAT(IsNotNull(IsAnimationPlayingFunction, TEXT("UUserWidget.IsAnimationPlaying should remain reflected")));
		ASSERT_THAT(IsNotNull(GetAnimationCurrentTimeFunction, TEXT("UUserWidget.GetAnimationCurrentTime should remain reflected")));
		ASSERT_THAT(IsNotNull(SetAnimationCurrentTimeFunction, TEXT("UUserWidget.SetAnimationCurrentTime should remain reflected")));
		ASSERT_THAT(IsNotNull(SetNumLoopsToPlayFunction, TEXT("UUserWidget.SetNumLoopsToPlay should remain reflected")));
		ASSERT_THAT(IsNotNull(SetPlaybackSpeedFunction, TEXT("UUserWidget.SetPlaybackSpeed should remain reflected")));
		ASSERT_THAT(IsNotNull(IsAnimationPlayingForwardFunction, TEXT("UUserWidget.IsAnimationPlayingForward should remain reflected")));
		ASSERT_THAT(IsNotNull(BindStartedFunction, TEXT("UUserWidget.BindToAnimationStarted should remain reflected")));
		ASSERT_THAT(IsNotNull(BindFinishedFunction, TEXT("UUserWidget.BindToAnimationFinished should remain reflected")));
		if (PlayAnimationFunction == nullptr
			|| StopAnimationFunction == nullptr
			|| PauseAnimationFunction == nullptr
			|| ReverseAnimationFunction == nullptr
			|| IsAnimationPlayingFunction == nullptr
			|| GetAnimationCurrentTimeFunction == nullptr
			|| SetAnimationCurrentTimeFunction == nullptr
			|| SetNumLoopsToPlayFunction == nullptr
			|| SetPlaybackSpeedFunction == nullptr
			|| IsAnimationPlayingForwardFunction == nullptr
			|| BindStartedFunction == nullptr
			|| BindFinishedFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(PlayAnimationFunction), TEXT("PlayAnimation should accept UWidgetAnimation")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(StopAnimationFunction), TEXT("StopAnimation should accept UWidgetAnimation")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(PauseAnimationFunction), TEXT("PauseAnimation should accept UWidgetAnimation")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(ReverseAnimationFunction), TEXT("ReverseAnimation should accept UWidgetAnimation")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(IsAnimationPlayingFunction), TEXT("IsAnimationPlaying should accept UWidgetAnimation")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(GetAnimationCurrentTimeFunction), TEXT("GetAnimationCurrentTime should accept UWidgetAnimation")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(SetAnimationCurrentTimeFunction), TEXT("SetAnimationCurrentTime should accept UWidgetAnimation")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(SetNumLoopsToPlayFunction), TEXT("SetNumLoopsToPlay should accept UWidgetAnimation")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(SetPlaybackSpeedFunction), TEXT("SetPlaybackSpeed should accept UWidgetAnimation")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(IsAnimationPlayingForwardFunction), TEXT("IsAnimationPlayingForward should accept UWidgetAnimation")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(BindStartedFunction), TEXT("BindToAnimationStarted should accept UWidgetAnimation")));
		ASSERT_THAT(IsTrue(HasWidgetAnimationParameter(BindFinishedFunction), TEXT("BindToAnimationFinished should accept UWidgetAnimation")));

		ASSERT_THAT(IsTrue(CountParameters(PlayAnimationFunction) >= 1, TEXT("PlayAnimation should expose animation plus optional playback parameters")));
		ASSERT_THAT(IsTrue(CountParameters(BindStartedFunction) >= 2, TEXT("BindToAnimationStarted should expose animation and delegate parameters")));
		ASSERT_THAT(IsTrue(CountParameters(BindFinishedFunction) >= 2, TEXT("BindToAnimationFinished should expose animation and delegate parameters")));
		ASSERT_THAT(IsTrue(HasBoolReturn(IsAnimationPlayingFunction), TEXT("IsAnimationPlaying should return a bool")));
		TestRunner->AddInfo(TEXT("Retained Widget playback/focus reflection: WidgetAnimationPlaybackReflectionSurfaces assertions=28 nativeOnly=1"));
	}


	TEST_METHOD(WidgetFocusAndInputModeReflectionSurfaces)
	{
		auto CountParameters = [](const UFunction* Function) -> int32
		{
			int32 Count = 0;
			for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				if (!ParamIt->HasAnyPropertyFlags(CPF_ReturnParm))
				{
					++Count;
				}
			}
			return Count;
		};
		auto HasBoolReturn = [](const UFunction* Function) -> bool
		{
			for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				if (ParamIt->HasAnyPropertyFlags(CPF_ReturnParm) && ParamIt->IsA<FBoolProperty>())
				{
					return true;
				}
			}
			return false;
		};
		auto HasObjectParameter = [](const UFunction* Function, UClass* ExpectedClass) -> bool
		{
			for (TFieldIterator<FProperty> ParamIt(Function); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				if (ParamIt->HasAnyPropertyFlags(CPF_ReturnParm))
				{
					continue;
				}

				const FObjectPropertyBase* ObjectParam = CastField<FObjectPropertyBase>(*ParamIt);
				if (ObjectParam != nullptr
					&& ObjectParam->PropertyClass != nullptr
					&& ObjectParam->PropertyClass->IsChildOf(ExpectedClass))
				{
					return true;
				}
			}
			return false;
		};

		UClass* WidgetClass = UWidget::StaticClass();
		UFunction* SetKeyboardFocusFunction = WidgetClass->FindFunctionByName(TEXT("SetKeyboardFocus"));
		UFunction* HasKeyboardFocusFunction = WidgetClass->FindFunctionByName(TEXT("HasKeyboardFocus"));
		UFunction* SetUserFocusFunction = WidgetClass->FindFunctionByName(TEXT("SetUserFocus"));
		ASSERT_THAT(IsNotNull(SetKeyboardFocusFunction, TEXT("UWidget.SetKeyboardFocus should remain reflected")));
		ASSERT_THAT(IsNotNull(HasKeyboardFocusFunction, TEXT("UWidget.HasKeyboardFocus should remain reflected")));
		ASSERT_THAT(IsNotNull(SetUserFocusFunction, TEXT("UWidget.SetUserFocus should remain reflected")));
		if (SetKeyboardFocusFunction == nullptr
			|| HasKeyboardFocusFunction == nullptr
			|| SetUserFocusFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(0, CountParameters(SetKeyboardFocusFunction), TEXT("SetKeyboardFocus should not require payload parameters")));
		ASSERT_THAT(AreEqual(0, CountParameters(HasKeyboardFocusFunction), TEXT("HasKeyboardFocus should not require payload parameters")));
		ASSERT_THAT(IsTrue(HasBoolReturn(HasKeyboardFocusFunction), TEXT("HasKeyboardFocus should return a bool")));
		ASSERT_THAT(AreEqual(1, CountParameters(SetUserFocusFunction), TEXT("SetUserFocus should expose the player controller parameter")));
		UClass* PlayerControllerClass = APlayerController::StaticClass();
		ASSERT_THAT(IsNotNull(PlayerControllerClass, TEXT("PlayerController class should remain reflected")));
		if (PlayerControllerClass == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(HasObjectParameter(SetUserFocusFunction, PlayerControllerClass), TEXT("SetUserFocus should accept APlayerController")));

		UClass* WidgetBlueprintLibraryClass = UWidgetBlueprintLibrary::StaticClass();
		ASSERT_THAT(IsNotNull(WidgetBlueprintLibraryClass, TEXT("WidgetBlueprintLibrary class should remain reflected")));
		if (WidgetBlueprintLibraryClass == nullptr)
		{
			return;
		}

		UFunction* SetInputModeUIOnlyFunction = WidgetBlueprintLibraryClass->FindFunctionByName(TEXT("SetInputMode_UIOnlyEx"));
		UFunction* SetInputModeGameAndUIFunction = WidgetBlueprintLibraryClass->FindFunctionByName(TEXT("SetInputMode_GameAndUIEx"));
		UFunction* SetInputModeGameOnlyFunction = WidgetBlueprintLibraryClass->FindFunctionByName(TEXT("SetInputMode_GameOnly"));
		ASSERT_THAT(IsNotNull(SetInputModeUIOnlyFunction, TEXT("WidgetBlueprintLibrary.SetInputMode_UIOnlyEx should remain reflected")));
		ASSERT_THAT(IsNotNull(SetInputModeGameAndUIFunction, TEXT("WidgetBlueprintLibrary.SetInputMode_GameAndUIEx should remain reflected")));
		ASSERT_THAT(IsNotNull(SetInputModeGameOnlyFunction, TEXT("WidgetBlueprintLibrary.SetInputMode_GameOnly should remain reflected")));
		if (SetInputModeUIOnlyFunction == nullptr
			|| SetInputModeGameAndUIFunction == nullptr
			|| SetInputModeGameOnlyFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(HasObjectParameter(SetInputModeUIOnlyFunction, PlayerControllerClass), TEXT("SetInputMode_UIOnlyEx should accept APlayerController")));
		ASSERT_THAT(IsTrue(HasObjectParameter(SetInputModeUIOnlyFunction, UWidget::StaticClass()), TEXT("SetInputMode_UIOnlyEx should accept a widget focus target")));
		ASSERT_THAT(IsTrue(HasObjectParameter(SetInputModeGameAndUIFunction, PlayerControllerClass), TEXT("SetInputMode_GameAndUIEx should accept APlayerController")));
		ASSERT_THAT(IsTrue(HasObjectParameter(SetInputModeGameAndUIFunction, UWidget::StaticClass()), TEXT("SetInputMode_GameAndUIEx should accept a widget focus target")));
		ASSERT_THAT(IsTrue(HasObjectParameter(SetInputModeGameOnlyFunction, PlayerControllerClass), TEXT("SetInputMode_GameOnly should accept APlayerController")));
		ASSERT_THAT(IsTrue(CountParameters(SetInputModeUIOnlyFunction) >= 3, TEXT("SetInputMode_UIOnlyEx should expose controller, focus widget and mouse lock parameters")));
		ASSERT_THAT(IsTrue(CountParameters(SetInputModeGameAndUIFunction) >= 4, TEXT("SetInputMode_GameAndUIEx should expose controller, focus widget, mouse lock and cursor capture parameters")));
		ASSERT_THAT(IsTrue(CountParameters(SetInputModeGameOnlyFunction) >= 1, TEXT("SetInputMode_GameOnly should expose at least the controller parameter")));
		TestRunner->AddInfo(TEXT("Retained Widget playback/focus reflection: WidgetFocusAndInputModeReflectionSurfaces assertions=21 nativeOnly=1"));
	}


};
}
#endif
