#include "RuntimeWidgetEventTestUtils.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/EditableText.h"
#include "Components/Slider.h"
#include "Components/ComboBoxString.h"
#include "UObject/Package.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetEventTests
{
TEST_CLASS_WITH_FLAGS(WidgetEvents,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(WidgetDynamicEventsInvokeScriptHandlers)
	{
		FEventRuntime Engine;

		UClass* HarnessClass = Engine.LoadClass(*TestRunner, TEXT(R"AS(
			UCLASS()
			class UCoverageWidgetEventHarness : UObject
			{
				UPROPERTY()
				int ClickCount = 0;

				UPROPERTY()
				int PressCount = 0;

				UPROPERTY()
				int ReleaseCount = 0;

				UPROPERTY()
				int HoverCount = 0;

				UPROPERTY()
				int UnhoverCount = 0;

				UPROPERTY()
				int CheckChangedCount = 0;

				UPROPERTY()
				int TextChangedCount = 0;

				UPROPERTY()
				bool bLastChecked = false;

				UPROPERTY()
				FString LastText;

				UFUNCTION()
				void Bind(UButton Button, UCheckBox CheckBox, UEditableText Editable)
				{
					Button.OnClicked.AddUFunction(this, FName("HandleClicked"));
					Button.OnPressed.AddUFunction(this, FName("HandlePressed"));
					Button.OnReleased.AddUFunction(this, FName("HandleReleased"));
					Button.OnHovered.AddUFunction(this, FName("HandleHovered"));
					Button.OnUnhovered.AddUFunction(this, FName("HandleUnhovered"));
					CheckBox.OnCheckStateChanged.AddUFunction(this, FName("HandleCheckStateChanged"));
					Editable.OnTextChanged.AddUFunction(this, FName("HandleTextChanged"));
				}

				UFUNCTION()
				void HandleClicked()
				{
					ClickCount += 1;
				}

				UFUNCTION()
				void HandlePressed()
				{
					PressCount += 1;
				}

				UFUNCTION()
				void HandleReleased()
				{
					ReleaseCount += 1;
				}

				UFUNCTION()
				void HandleHovered()
				{
					HoverCount += 1;
				}

				UFUNCTION()
				void HandleUnhovered()
				{
					UnhoverCount += 1;
				}

				UFUNCTION()
				void HandleCheckStateChanged(bool bChecked)
				{
					CheckChangedCount += 1;
					bLastChecked = bChecked;
				}

				UFUNCTION()
				void HandleTextChanged(const FText& Text)
				{
					TextChangedCount += 1;
					LastText = Text.ToString();
				}

			}
			)AS"), TEXT("UCoverageWidgetEventHarness"));
		ASSERT_THAT(IsNotNull(HarnessClass, TEXT("Widget dynamic event harness class should compile")));
		if (HarnessClass == nullptr)
		{
			return;
		}

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), HarnessClass);
		UButton* Button = NewObject<UButton>(GetTransientPackage());
		UCheckBox* CheckBox = NewObject<UCheckBox>(GetTransientPackage());
		UEditableText* Editable = NewObject<UEditableText>(GetTransientPackage());
		ASSERT_THAT(IsNotNull(Harness, TEXT("Widget dynamic event harness should be created")));
		ASSERT_THAT(IsNotNull(Button, TEXT("Button event fixture should be created")));
		ASSERT_THAT(IsNotNull(CheckBox, TEXT("CheckBox event fixture should be created")));
		ASSERT_THAT(IsNotNull(Editable, TEXT("EditableText event fixture should be created")));
		if (Harness == nullptr || Button == nullptr || CheckBox == nullptr || Editable == nullptr)
		{
			return;
		}

		TStrongObjectPtr<UObject> HarnessRoot(Harness);
		TStrongObjectPtr<UObject> ButtonRoot(Button);
		TStrongObjectPtr<UObject> CheckBoxRoot(CheckBox);
		TStrongObjectPtr<UObject> EditableRoot(Editable);

		FFunctionInvoker BindInvoker(*TestRunner, Harness, TEXT("Bind"));
		ASSERT_THAT(IsTrue(BindInvoker.IsValid(), TEXT("Widget event bind function should resolve")));
		if (!BindInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(
			BindInvoker.AddParam<UButton*>(Button).AddParam<UCheckBox*>(CheckBox).AddParam<UEditableText*>(Editable).Call(),
			TEXT("Widget event bind function should execute")));

		Button->OnClicked.Broadcast();
		Button->OnPressed.Broadcast();
		Button->OnReleased.Broadcast();
		Button->OnHovered.Broadcast();
		Button->OnUnhovered.Broadcast();
		CheckBox->OnCheckStateChanged.Broadcast(true);
		Editable->OnTextChanged.Broadcast(FText::FromString(TEXT("Changed")));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("ClickCount"), 1, TEXT("UButton OnClicked should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("PressCount"), 1, TEXT("UButton OnPressed should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("ReleaseCount"), 1, TEXT("UButton OnReleased should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("HoverCount"), 1, TEXT("UButton OnHovered should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("UnhoverCount"), 1, TEXT("UButton OnUnhovered should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("CheckChangedCount"), 1, TEXT("UCheckBox OnCheckStateChanged should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("bLastChecked"), true, TEXT("UCheckBox OnCheckStateChanged should pass the checked state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("TextChangedCount"), 1, TEXT("UEditableText OnTextChanged should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Harness, TEXT("LastText"), FString(TEXT("Changed")), TEXT("UEditableText OnTextChanged should pass changed text"))));
		TestRunner->AddInfo(TEXT("Retained Widget event scenario: WidgetDynamicEventsInvokeScriptHandlers assertions=16 scripts=1 nativeBroadcasts=7"));
	}


	TEST_METHOD(AdditionalWidgetDynamicEventsInvokeScriptHandlers)
	{
		FEventRuntime Engine;

		UClass* HarnessClass = Engine.LoadClass(*TestRunner, TEXT(R"AS(
			UCLASS()
			class UCoverageWidgetAdditionalEventHarness : UObject
			{
				UPROPERTY()
				int TextCommittedCount = 0;

				UPROPERTY()
				int SliderChangedCount = 0;

				UPROPERTY()
				int ComboSelectionChangedCount = 0;

				UPROPERTY()
				FString LastCommittedText;

				UPROPERTY()
				int LastCommitMethod = -1;

				UPROPERTY()
				float LastSliderValue = 0.0f;

				UPROPERTY()
				FString LastSelectedItem;

				UPROPERTY()
				int LastSelectionType = -1;

				UFUNCTION()
				void Bind(UEditableText Editable, USlider Slider, UComboBoxString Combo)
				{
					Editable.OnTextCommitted.AddUFunction(this, FName("HandleTextCommitted"));
					Slider.OnValueChanged.AddUFunction(this, FName("HandleSliderValueChanged"));
					Combo.OnSelectionChanged.AddUFunction(this, FName("HandleSelectionChanged"));
				}

				UFUNCTION()
				void HandleTextCommitted(const FText& Text, ETextCommit CommitMethod)
				{
					TextCommittedCount += 1;
					LastCommittedText = Text.ToString();
					LastCommitMethod = int(CommitMethod);
				}

				UFUNCTION()
				void HandleSliderValueChanged(float32 Value)
				{
					SliderChangedCount += 1;
					LastSliderValue = Value;
				}

				UFUNCTION()
				void HandleSelectionChanged(FString SelectedItem, ESelectInfo SelectionType)
				{
					ComboSelectionChangedCount += 1;
					LastSelectedItem = SelectedItem;
					LastSelectionType = int(SelectionType);
				}
			}
			)AS"), TEXT("UCoverageWidgetAdditionalEventHarness"));
		ASSERT_THAT(IsNotNull(HarnessClass, TEXT("Additional widget dynamic event harness class should compile")));
		if (HarnessClass == nullptr)
		{
			return;
		}

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), HarnessClass);
		UEditableText* Editable = NewObject<UEditableText>(GetTransientPackage());
		USlider* Slider = NewObject<USlider>(GetTransientPackage());
		UComboBoxString* Combo = NewObject<UComboBoxString>(GetTransientPackage());
		ASSERT_THAT(IsNotNull(Harness, TEXT("Additional widget dynamic event harness should be created")));
		ASSERT_THAT(IsNotNull(Editable, TEXT("EditableText committed event fixture should be created")));
		ASSERT_THAT(IsNotNull(Slider, TEXT("Slider value event fixture should be created")));
		ASSERT_THAT(IsNotNull(Combo, TEXT("ComboBoxString selection event fixture should be created")));
		if (Harness == nullptr || Editable == nullptr || Slider == nullptr || Combo == nullptr)
		{
			return;
		}

		TStrongObjectPtr<UObject> HarnessRoot(Harness);
		TStrongObjectPtr<UObject> EditableRoot(Editable);
		TStrongObjectPtr<UObject> SliderRoot(Slider);
		TStrongObjectPtr<UObject> ComboRoot(Combo);

		FFunctionInvoker BindInvoker(*TestRunner, Harness, TEXT("Bind"));
		ASSERT_THAT(IsTrue(BindInvoker.IsValid(), TEXT("Additional widget event bind function should resolve")));
		if (!BindInvoker.IsValid())
		{
			return;
		}
		const bool bBoundHandlers = BindInvoker
			.AddParam<UEditableText*>(Editable)
			.AddParam<USlider*>(Slider)
			.AddParam<UComboBoxString*>(Combo)
			.Call();
		ASSERT_THAT(IsTrue(bBoundHandlers, TEXT("Additional widget event bind function should execute")));
		if (!bBoundHandlers)
		{
			return;
		}

		Editable->OnTextCommitted.Broadcast(FText::FromString(TEXT("Committed")), ETextCommit::OnEnter);
		Slider->OnValueChanged.Broadcast(0.625f);
		Combo->OnSelectionChanged.Broadcast(FString(TEXT("High")), ESelectInfo::OnMouseClick);

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("TextCommittedCount"), 1, TEXT("UEditableText OnTextCommitted should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Harness, TEXT("LastCommittedText"), FString(TEXT("Committed")), TEXT("UEditableText OnTextCommitted should pass committed text"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("LastCommitMethod"), static_cast<int32>(ETextCommit::OnEnter), TEXT("UEditableText OnTextCommitted should pass commit method"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("SliderChangedCount"), 1, TEXT("USlider OnValueChanged should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Harness, TEXT("LastSliderValue"), 0.625, TEXT("USlider OnValueChanged should pass the changed value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("ComboSelectionChangedCount"), 1, TEXT("UComboBoxString OnSelectionChanged should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Harness, TEXT("LastSelectedItem"), FString(TEXT("High")), TEXT("UComboBoxString OnSelectionChanged should pass the selected item"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Harness, TEXT("LastSelectionType"), static_cast<int32>(ESelectInfo::OnMouseClick), TEXT("UComboBoxString OnSelectionChanged should pass the selection type"))));
		TestRunner->AddInfo(TEXT("Retained Widget event scenario: AdditionalWidgetDynamicEventsInvokeScriptHandlers assertions=15 scripts=1 nativeBroadcasts=3"));
	}


};
}
#endif
