#include "RuntimeWidgetCommonTestUtils.h"
#include "Components/TextBlock.h"
#include "Components/EditableText.h"
#include "Components/ProgressBar.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"
#include "Components/Image.h"
#include "Components/Button.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetCommonTests
{
    static const TCHAR* CommonFixtureClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
TEST_CLASS_WITH_FLAGS(WidgetCommon, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(CommonControlPropertyMethods)
	{
        FCommonRuntime Engine;
		const FString ScriptBody = TEXT(R"AS(
			int TextBlockControl()
			{
				UTextBlock Text = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("TextProbe")));
				if (Text == nullptr)
				{
					return 0;
				}

				Text.SetText(FText::FromString("Score 42"));
				FText CurrentText = Text.GetText();
				Text.SetColorAndOpacity(FSlateColor(FLinearColor(0.25f, 0.5f, 0.75f, 1.0f)));
				FSlateFontInfo Font;
				Text.SetFont(Font);
				Text.SetFontSize(24);
				Text.SetMinDesiredWidth(128.0f);
				Text.SetJustification(ETextJustify::Center);
				return 1;
			}

			int EditableTextControl()
			{
				UEditableText Editable = Cast<UEditableText>(MakeWidget(UEditableText::StaticClass(), FName("EditableProbe")));
				if (Editable == nullptr)
				{
					return 0;
				}

				Editable.SetText(FText::FromString("Player"));
				Editable.SetHintText(FText::FromString("Name"));
				Editable.SetIsReadOnly(true);
				Editable.SetJustification(ETextJustify::Right);
				FText CurrentText = Editable.GetText();
				return 1;
			}

			int ProgressBarControl()
			{
				UProgressBar Bar = Cast<UProgressBar>(MakeWidget(UProgressBar::StaticClass(), FName("ProgressProbe")));
				if (Bar == nullptr)
				{
					return 0;
				}

				Bar.SetPercent(0.75f);
				Bar.SetFillColorAndOpacity(FLinearColor(0.1f, 0.2f, 0.3f, 1.0f));
				return 1;
			}

			int SliderControl()
			{
				USlider Slider = Cast<USlider>(MakeWidget(USlider::StaticClass(), FName("SliderProbe")));
				if (Slider == nullptr)
				{
					return 0;
				}

				Slider.SetMinValue(-2.0f);
				Slider.SetMaxValue(2.0f);
				Slider.SetStepSize(0.25f);
				Slider.SetValue(1.5f);
				return Slider.GetValue() == 1.5f ? 1 : 10;
			}

			int CheckBoxControl()
			{
				UCheckBox CheckBox = Cast<UCheckBox>(MakeWidget(UCheckBox::StaticClass(), FName("CheckBoxProbe")));
				if (CheckBox == nullptr)
				{
					return 0;
				}

				CheckBox.SetIsChecked(true);
				if (!CheckBox.IsChecked())
				{
					return 10;
				}

				CheckBox.SetCheckedState(ECheckBoxState::Unchecked);
				if (CheckBox.IsChecked())
				{
					return 20;
				}

				CheckBox.SetIsChecked(true);
				return CheckBox.IsChecked() ? 1 : 30;
			}

			int ImageControl()
			{
				UImage Image = Cast<UImage>(MakeWidget(UImage::StaticClass(), FName("ImageProbe")));
				if (Image == nullptr)
				{
					return 0;
				}

				UTexture2D Texture = nullptr;
				UMaterialInterface Material = nullptr;
				Image.SetBrushFromTexture(Texture, false);
				Image.SetBrushFromMaterial(Material);
				Image.SetColorAndOpacity(FLinearColor(0.2f, 0.3f, 0.4f, 1.0f));
				Image.SetBrushTintColor(FSlateColor(FLinearColor(0.4f, 0.6f, 0.8f, 1.0f)));
				Image.SetDesiredSizeOverride(FVector2D(64.0f, 32.0f));
				return 1;
			}

			int ButtonControl()
			{
				UButton Button = Cast<UButton>(MakeWidget(UButton::StaticClass(), FName("ButtonProbe")));
				if (Button == nullptr)
				{
					return 0;
				}

				Button.SetIsEnabled(false);
				Button.SetColorAndOpacity(FLinearColor(0.3f, 0.2f, 0.1f, 1.0f));
				Button.SetBackgroundColor(FLinearColor(0.8f, 0.7f, 0.6f, 1.0f));
				return !Button.GetIsEnabled() ? 1 : 10;
			}
			)AS");
        if (!Engine.LoadFixtureProgram(*TestRunner, ScriptBody, CommonFixtureClassSource)) return;

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetControlFixture"));
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget control fixture should be created")));
		if (Widget == nullptr)
		{
			return;
		}
		FScopedRootedObject WidgetRoot(Widget);


		FCommonModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_CommonControls"),
			BuildScript(*Widget, ScriptBody));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Common widget control script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		const FExpectedInt Cases[] = {
			{ TEXT("int TextBlockControl()"), TEXT("UTextBlock setters should be callable from script"), 1 },
			{ TEXT("int EditableTextControl()"), TEXT("UEditableText setters/getters should be callable from script"), 1 },
			{ TEXT("int ProgressBarControl()"), TEXT("UProgressBar percent and fill color should be callable from script"), 1 },
			{ TEXT("int SliderControl()"), TEXT("USlider value/range/step methods should be callable from script"), 1 },
			{ TEXT("int CheckBoxControl()"), TEXT("UCheckBox checked state methods should be callable from script"), 1 },
			{ TEXT("int ImageControl()"), TEXT("UImage brush tint/texture/size methods should be callable from script"), 1 },
			{ TEXT("int ButtonControl()"), TEXT("UButton inherited enabled state and color methods should be callable from script"), 1 },
		};
		FCommonRuntime& Module = ModuleScope.GetModule();
		const bool bExecuted = ExecuteBatchAndExpectInt(*TestRunner, Engine, Module, Cases);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Common widget control cases should execute")));
		if (!bExecuted)
		{
			return;
		}

		UTextBlock* TextProbe = FindWidgetByName<UTextBlock>(*Widget, TEXT("TextProbe"));
		UEditableText* EditableProbe = FindWidgetByName<UEditableText>(*Widget, TEXT("EditableProbe"));
		UProgressBar* ProgressProbe = FindWidgetByName<UProgressBar>(*Widget, TEXT("ProgressProbe"));
		USlider* SliderProbe = FindWidgetByName<USlider>(*Widget, TEXT("SliderProbe"));
		UCheckBox* CheckBoxProbe = FindWidgetByName<UCheckBox>(*Widget, TEXT("CheckBoxProbe"));
		UImage* ImageProbe = FindWidgetByName<UImage>(*Widget, TEXT("ImageProbe"));
		UButton* ButtonProbe = FindWidgetByName<UButton>(*Widget, TEXT("ButtonProbe"));

		ASSERT_THAT(IsNotNull(TextProbe, TEXT("TextProbe should remain in the widget tree")));
		if (TextProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(FString(TEXT("Score 42")), TextProbe->GetText().ToString(), TEXT("TextProbe should keep script-assigned text")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(24.0f, TextProbe->GetFontSize()), TEXT("TextProbe should keep script-assigned font size")));
		ASSERT_THAT(IsNotNull(EditableProbe, TEXT("EditableProbe should remain in the widget tree")));
		if (EditableProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(FString(TEXT("Player")), EditableProbe->GetText().ToString(), TEXT("EditableProbe should keep script-assigned text")));
		ASSERT_THAT(AreEqual(FString(TEXT("Name")), EditableProbe->GetHintText().ToString(), TEXT("EditableProbe should keep script-assigned hint text")));
		ASSERT_THAT(IsTrue(EditableProbe->GetIsReadOnly(), TEXT("EditableProbe should keep script-assigned read-only state")));
		ASSERT_THAT(IsNotNull(ProgressProbe, TEXT("ProgressProbe should remain in the widget tree")));
		if (ProgressProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(0.75f, ProgressProbe->GetPercent()), TEXT("ProgressProbe should keep script-assigned percent")));
		ASSERT_THAT(IsNotNull(SliderProbe, TEXT("SliderProbe should remain in the widget tree")));
		if (SliderProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(1.5f, SliderProbe->GetValue()), TEXT("SliderProbe should keep script-assigned value")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(-2.0f, SliderProbe->GetMinValue()), TEXT("SliderProbe should keep script-assigned min value")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(2.0f, SliderProbe->GetMaxValue()), TEXT("SliderProbe should keep script-assigned max value")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(0.25f, SliderProbe->GetStepSize()), TEXT("SliderProbe should keep script-assigned step size")));
		ASSERT_THAT(IsNotNull(CheckBoxProbe, TEXT("CheckBoxProbe should remain in the widget tree")));
		if (CheckBoxProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(CheckBoxProbe->IsChecked(), TEXT("CheckBoxProbe should keep final script-assigned checked state")));
		ASSERT_THAT(IsNotNull(ImageProbe, TEXT("ImageProbe should remain in the widget tree")));
		if (ImageProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(
			ImageProbe->GetColorAndOpacity().Equals(FLinearColor(0.2f, 0.3f, 0.4f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("ImageProbe should keep script-assigned color and opacity")));
		ASSERT_THAT(IsTrue(
			ImageProbe->GetBrush().TintColor.GetSpecifiedColor().Equals(FLinearColor(0.4f, 0.6f, 0.8f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("ImageProbe should keep script-assigned brush tint color")));
		ASSERT_THAT(IsNull(ImageProbe->GetBrush().GetResourceObject(), TEXT("ImageProbe should keep typed null brush resource assignment")));
		ASSERT_THAT(IsNotNull(ButtonProbe, TEXT("ButtonProbe should remain in the widget tree")));
		if (ButtonProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(ButtonProbe->GetIsEnabled(), TEXT("ButtonProbe should keep final script-assigned disabled state")));
        TestRunner->AddInfo(TEXT("Retained Widget common controls: originalAssertions=25 globals=7 results=1,1,1,1,1,1,1 nativeControls=7 nativePostconditions=1"));
	}

};
}
#endif
