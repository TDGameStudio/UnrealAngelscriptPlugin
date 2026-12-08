#include "RuntimeWidgetCommonTestUtils.h"
#include "Components/TextBlock.h"
#include "Components/EditableText.h"
#include "Components/ProgressBar.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"
#include "Components/Image.h"
#include "Components/Button.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SButton.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetCommonTests
{
    static const TCHAR* CommonControlClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
    static const TCHAR* OriginalCommonSource = TEXT(R"AS(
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
    static const TCHAR* AdditionalCommonSource = TEXT(R"AS(int UpdateCommonControls(UTextBlock Text, UEditableText Editable, UProgressBar Bar,
    USlider Slider, UCheckBox CheckBox, UImage Image, UButton Button, bool Alternate)
{
    FSlateFontInfo Font;
    Text.SetFont(Font);
    Text.SetFontSize(Alternate ? 30.0f : 18.0f);
    Text.SetMinDesiredWidth(Alternate ? 192.0f : 80.0f);
    Text.SetJustification(Alternate ? ETextJustify::Right : ETextJustify::Left);
    Editable.SetText(FText::FromString(Alternate ? "Alternate player" : "Initial player"));
    Editable.SetHintText(FText::FromString(Alternate ? "Alternate hint" : "Initial hint"));
    Editable.SetIsReadOnly(Alternate);
    Editable.SetJustification(Alternate ? ETextJustify::Center : ETextJustify::Left);
    Bar.SetPercent(Alternate ? 0.6f : 0.2f);
    Bar.SetFillColorAndOpacity(Alternate ? FLinearColor(0.8f, 0.6f, 0.4f, 0.5f) : FLinearColor(0.2f, 0.4f, 0.6f, 0.9f));
    Slider.SetMinValue(Alternate ? -5.0f : -1.0f);
    Slider.SetMaxValue(Alternate ? 5.0f : 1.0f);
    Slider.SetStepSize(Alternate ? 0.5f : 0.125f);
    Slider.SetValue(Alternate ? 2.5f : -0.5f);
    CheckBox.SetCheckedState(Alternate ? ECheckBoxState::Undetermined : ECheckBoxState::Unchecked);
    UTexture2D Texture = nullptr;
    UMaterialInterface Material = nullptr;
    Image.SetBrushFromTexture(Texture, false);
    Image.SetBrushFromMaterial(Material);
    Image.SetColorAndOpacity(Alternate ? FLinearColor(0.7f, 0.5f, 0.3f, 0.8f) : FLinearColor(0.1f, 0.3f, 0.5f, 0.6f));
    Image.SetBrushTintColor(FSlateColor(Alternate ? FLinearColor(0.9f, 0.7f, 0.5f, 0.4f) : FLinearColor(0.3f, 0.5f, 0.7f, 0.8f)));
    Image.SetDesiredSizeOverride(Alternate ? FVector2D(96.0f, 48.0f) : FVector2D(40.0f, 20.0f));
    Button.SetIsEnabled(Alternate);
    Button.SetColorAndOpacity(Alternate ? FLinearColor(0.6f, 0.4f, 0.2f, 0.7f) : FLinearColor(0.2f, 0.4f, 0.6f, 0.9f));
    Button.SetBackgroundColor(Alternate ? FLinearColor(0.1f, 0.5f, 0.9f, 0.8f) : FLinearColor(0.9f, 0.5f, 0.1f, 0.6f));
    return Slider.GetValue() == (Alternate ? 2.5f : -0.5f)
        && !CheckBox.IsChecked() && Button.GetIsEnabled() == Alternate ? 1 : 0;
}
)AS");
    static const FExpectedInt OriginalCases[] = {
        {TEXT("int TextBlockControl()"), TEXT("UTextBlock setters should be callable from script"), 1},
        {TEXT("int EditableTextControl()"), TEXT("UEditableText setters/getters should be callable from script"), 1},
        {TEXT("int ProgressBarControl()"), TEXT("UProgressBar percent and fill color should be callable from script"), 1},
        {TEXT("int SliderControl()"), TEXT("USlider value/range/step methods should be callable from script"), 1},
        {TEXT("int CheckBoxControl()"), TEXT("UCheckBox checked state methods should be callable from script"), 1},
        {TEXT("int ImageControl()"), TEXT("UImage brush tint/texture/size methods should be callable from script"), 1},
        {TEXT("int ButtonControl()"), TEXT("UButton inherited enabled state and color methods should be callable from script"), 1},
    };
    struct FCommonFixture
    {
        FCommonRuntime Program;
        TStrongObjectPtr<UUserWidget> Widget;
        TArray<TStrongObjectPtr<UWidget>> Roots;
        TArray<TSharedPtr<SWidget>> Slate;
        UTextBlock* Text = nullptr;
        UEditableText* Editable = nullptr;
        UProgressBar* Bar = nullptr;
        USlider* Slider = nullptr;
        UCheckBox* CheckBox = nullptr;
        UImage* Image = nullptr;
        UButton* Button = nullptr;
        TArray<UWidget*> Controls() const { return {Text, Editable, Bar, Slider, CheckBox, Image, Button}; }
        bool Load(FAutomationTestBase& Test)
        {
            if (!Program.LoadFixtureProgram(Test, FString(OriginalCommonSource) + AdditionalCommonSource, CommonControlClassSource)) return false;
            Widget.Reset(CreateWidgetFixture(Test, Program, TEXT("CommonControlFixture")));
            if (!Test.TestNotNull(TEXT("Common native fixture"), Widget.Get())) return false;
            if (!ExecuteBatchAndExpectInt(Test, Program, Program, MakeArrayView(OriginalCases))) return false;
            Text = FindWidgetByName<UTextBlock>(*Widget, TEXT("TextProbe"));
            Editable = FindWidgetByName<UEditableText>(*Widget, TEXT("EditableProbe"));
            Bar = FindWidgetByName<UProgressBar>(*Widget, TEXT("ProgressProbe"));
            Slider = FindWidgetByName<USlider>(*Widget, TEXT("SliderProbe"));
            CheckBox = FindWidgetByName<UCheckBox>(*Widget, TEXT("CheckBoxProbe"));
            Image = FindWidgetByName<UImage>(*Widget, TEXT("ImageProbe"));
            Button = FindWidgetByName<UButton>(*Widget, TEXT("ButtonProbe"));
            for (UWidget* Control : Controls())
            {
                if (!Test.TestNotNull(TEXT("Each original common control is a real native object"), Control)) return false;
                Roots.Emplace(Control);
            }
            return true;
        }
        bool BuildSlate(FAutomationTestBase& Test)
        {
            Slate.Reset();
            static const TCHAR* Names[] = {TEXT("STextBlock"), TEXT("SEditableText"), TEXT("SProgressBar"), TEXT("SSlider"), TEXT("SCheckBox"), TEXT("SImage"), TEXT("SButton")};
            const TArray<UWidget*> Native = Controls();
            for (int32 Index = 0; Index < Native.Num(); ++Index)
            {
                if (!Test.TestNotNull(TEXT("Control exists before Slate creation"), Native[Index])) return false;
                const TSharedRef<SWidget> Built = Native[Index]->TakeWidget();
                if (!Test.TestTrue(TEXT("Exact native Slate control type"), Built->GetType() == FName(Names[Index]))) return false;
                Slate.Add(Built);
            }
            return true;
        }
        bool Update(FAutomationTestBase& Test, bool Alternate)
        {
            static const TCHAR* Types[] = {TEXT("UTextBlock"), TEXT("UEditableText"), TEXT("UProgressBar"), TEXT("USlider"), TEXT("UCheckBox"), TEXT("UImage"), TEXT("UButton"), TEXT("bool")};
            int32 Result = INDEX_NONE;
            return Execute(Test, Program, FindGlobal(Test, Program, TEXT("UpdateCommonControls"), MakeArrayView(Types)),
                [&](asIScriptContext& Context)
                {
                    const TArray<UWidget*> Native = Controls();
                    for (int32 Index = 0; Index < Native.Num(); ++Index)
                        if (!Test.TestEqual(TEXT("Pass exact original native common control"), Context.SetArgObject(Index, Native[Index]), int(asSUCCESS))) return false;
                    return Test.TestEqual(TEXT("Pass readonly alternate-state scalar"), Context.SetArgByte(7, Alternate ? 1 : 0), int(asSUCCESS));
                }, Result) && Test.TestEqual(TEXT("Script common control readback"), Result, 1);
        }
        bool Verify(FAutomationTestBase& Test, bool Alternate, bool ImageOverrideExpected)
        {
            if (!Test.TestEqual(TEXT("Seven actual Slate resources"), Slate.Num(), 7)) return false;
            bool Passed = true;
            for (UWidget* Control : Controls())
            {
                if (!Test.TestTrue(TEXT("Every native common control remains valid"), IsValid(Control))) return false;
            }
            const auto EqualFloat = [&](const TCHAR* Label, float A, float B) { Passed = Test.TestTrue(Label, FMath::IsNearlyEqual(A, B, KINDA_SMALL_NUMBER)) && Passed; };
            const auto EqualColor = [&](const TCHAR* Label, const FLinearColor& A, const FLinearColor& B) { Passed = Test.TestTrue(Label, A.Equals(B, KINDA_SMALL_NUMBER)) && Passed; };
            const TSharedPtr<STextBlock> SText = StaticCastSharedPtr<STextBlock>(Slate[0]);
            const TSharedPtr<SEditableText> SEditable = StaticCastSharedPtr<SEditableText>(Slate[1]);
            const TSharedPtr<SSlider> SRange = StaticCastSharedPtr<SSlider>(Slate[3]);
            const TSharedPtr<SCheckBox> SCheck = StaticCastSharedPtr<SCheckBox>(Slate[4]);
            const TSharedPtr<SButton> SClick = StaticCastSharedPtr<SButton>(Slate[6]);
            EqualFloat(TEXT("Native text display font size"), Text->GetFontSize(), Alternate ? 30.0f : 18.0f);
            EqualFloat(TEXT("Actual Slate uses native DPI-converted font size"), SText->GetFont().Size, Text->GetFont().Size);
            EqualFloat(TEXT("Native text minimum width"), Text->GetMinDesiredWidth(), Alternate ? 192.0f : 80.0f);
            EqualFloat(TEXT("Actual Slate text minimum width"), SText->GetMinDesiredWidth(), Alternate ? 192.0f : 80.0f);
            Passed = Test.TestEqual(TEXT("Actual editable text"), SEditable->GetText().ToString(), FString(Alternate ? TEXT("Alternate player") : TEXT("Initial player"))) && Passed;
            Passed = Test.TestEqual(TEXT("Actual editable hint"), SEditable->GetHintText().ToString(), FString(Alternate ? TEXT("Alternate hint") : TEXT("Initial hint"))) && Passed;
            Passed = Test.TestEqual(TEXT("Actual editable readonly flag"), SEditable->IsTextReadOnly(), Alternate) && Passed;
            Passed = Test.TestTrue(TEXT("Native editable justification"), Editable->GetJustification() == (Alternate ? ETextJustify::Center : ETextJustify::Left)) && Passed;
            EqualFloat(TEXT("Native progress percent"), Bar->GetPercent(), Alternate ? 0.6f : 0.2f);
            EqualColor(TEXT("Native progress RGBA"), Bar->GetFillColorAndOpacity(), Alternate ? FLinearColor(0.8f, 0.6f, 0.4f, 0.5f) : FLinearColor(0.2f, 0.4f, 0.6f, 0.9f));
            EqualFloat(TEXT("Actual Slate slider minimum"), SRange->GetMinValue(), Alternate ? -5.0f : -1.0f);
            EqualFloat(TEXT("Actual Slate slider maximum"), SRange->GetMaxValue(), Alternate ? 5.0f : 1.0f);
            EqualFloat(TEXT("Actual Slate slider step"), SRange->GetStepSize(), Alternate ? 0.5f : 0.125f);
            EqualFloat(TEXT("Actual Slate slider value"), SRange->GetValue(), Alternate ? 2.5f : -0.5f);
            Passed = Test.TestTrue(TEXT("Actual Slate checkbox state"), SCheck->GetCheckedState() == (Alternate ? ECheckBoxState::Undetermined : ECheckBoxState::Unchecked)) && Passed;
            EqualColor(TEXT("Native image color"), Image->GetColorAndOpacity(), Alternate ? FLinearColor(0.7f, 0.5f, 0.3f, 0.8f) : FLinearColor(0.1f, 0.3f, 0.5f, 0.6f));
            EqualColor(TEXT("Native image brush tint"), Image->GetBrush().TintColor.GetSpecifiedColor(), Alternate ? FLinearColor(0.9f, 0.7f, 0.5f, 0.4f) : FLinearColor(0.3f, 0.5f, 0.7f, 0.8f));
            Passed = Test.TestNull(TEXT("Typed null image resource remains null"), Image->GetBrush().GetResourceObject()) && Passed;
            if (ImageOverrideExpected)
            {
                Slate[5]->SlatePrepass();
                Passed = Test.TestTrue(TEXT("Actual SImage desired size override"), Slate[5]->GetDesiredSize().Equals(Alternate ? FVector2D(96.0f, 48.0f) : FVector2D(40.0f, 20.0f), KINDA_SMALL_NUMBER)) && Passed;
            }
            EqualColor(TEXT("Actual Slate button content color"), SClick->GetColorAndOpacity(), Alternate ? FLinearColor(0.6f, 0.4f, 0.2f, 0.7f) : FLinearColor(0.2f, 0.4f, 0.6f, 0.9f));
            EqualColor(TEXT("Actual Slate button background color"), SClick->GetBorderBackgroundColor().GetSpecifiedColor(), Alternate ? FLinearColor(0.1f, 0.5f, 0.9f, 0.8f) : FLinearColor(0.9f, 0.5f, 0.1f, 0.6f));
            Passed = Test.TestEqual(TEXT("Actual Slate inherited enabled state"), SClick->IsEnabled(), Alternate) && Passed;
            return Passed;
        }
    };

TEST_CLASS_WITH_FLAGS(WidgetCommonControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(SevenNativeControlsUpdateActualSlateAndNativeState)
    {
        FCommonFixture Fixture;
        if (!Fixture.Load(*TestRunner) || !Fixture.BuildSlate(*TestRunner)) return;
        if (!Fixture.Update(*TestRunner, false) || !Fixture.Verify(*TestRunner, false, true)) return;
        if (!Fixture.Update(*TestRunner, true) || !Fixture.Verify(*TestRunner, true, true)) return;
        TestRunner->AddInfo(TEXT("Widget common live state: controls=7 exactSlateTypes=1 fontDpi=1 editableTextHintReadonly=1 sliderRangeValueStep=1 checkState=1 imageSize=1 nativeProgress=1 buttonColors=1 twoUpdates=1"));
    }

    TEST_METHOD(SevenControlsReleaseAndRebuildWithNativeStoredState)
    {
        FCommonFixture Fixture;
        if (!Fixture.Load(*TestRunner)) return;
        for (UWidget* Widget : Fixture.Controls())
            TestRunner->TestFalse(TEXT("Old common control calls do not implicitly create Slate"), Widget->GetCachedWidget().IsValid());
        if (!Fixture.BuildSlate(*TestRunner) || !Fixture.Update(*TestRunner, true) || !Fixture.Verify(*TestRunner, true, true)) return;
        TArray<TWeakPtr<SWidget>> Released;
        for (const TSharedPtr<SWidget>& Slate : Fixture.Slate) Released.Add(Slate);
        for (UWidget* Widget : Fixture.Controls()) Widget->ReleaseSlateResources(true);
        Fixture.Slate.Reset();
        for (int32 Index = 0; Index < Released.Num(); ++Index)
        {
            TestRunner->TestFalse(TEXT("Every released common Slate resource expires"), Released[Index].IsValid());
            TestRunner->TestFalse(TEXT("Every native common control clears cached Slate"), Fixture.Controls()[Index]->GetCachedWidget().IsValid());
        }
        if (!Fixture.BuildSlate(*TestRunner) || !Fixture.Verify(*TestRunner, true, false)) return;
        const TSharedPtr<SWidget> ImageSlate = Fixture.Slate[5];
        ImageSlate->SlatePrepass();
        TestRunner->TestTrue(TEXT("Image rebuild drops transient desired-size override as native UE does"), ImageSlate->GetDesiredSize().Equals(Fixture.Image->GetBrush().ImageSize, KINDA_SMALL_NUMBER));
        if (!Fixture.Update(*TestRunner, false) || !Fixture.Verify(*TestRunner, false, true)) return;
        TestRunner->AddInfo(TEXT("Widget common resources: controls=7 noImplicitSlate=1 released=7 rebuilt=7 storedStatePreserved=1 imageTransientSizeReset=1 laterLiveUpdate=1"));
    }

    TEST_METHOD(TwoRuntimeControlSetsSurviveGcAndOneRetirement)
    {
        FCommonFixture First;
        FCommonFixture Second;
        if (!First.Load(*TestRunner) || !Second.Load(*TestRunner)
            || !First.BuildSlate(*TestRunner) || !Second.BuildSlate(*TestRunner)) return;
        if (!First.Update(*TestRunner, false) || !Second.Update(*TestRunner, true)) return;
        TArray<TWeakObjectPtr<UWidget>> WeakFirst, WeakSecond;
        for (UWidget* Widget : First.Controls()) WeakFirst.Add(Widget);
        for (UWidget* Widget : Second.Controls()) WeakSecond.Add(Widget);
        CollectGarbage(RF_NoFlags);
        for (int32 Index = 0; Index < WeakFirst.Num(); ++Index)
        {
            TestRunner->TestTrue(TEXT("Two native rooted fixtures retain all control objects across GC"), WeakFirst[Index].IsValid() && WeakSecond[Index].IsValid());
            if (!WeakFirst[Index].IsValid() || !WeakSecond[Index].IsValid()) return;
            TestRunner->TestTrue(TEXT("Two Runtime sets have distinct native and Slate identities"), WeakFirst[Index] != WeakSecond[Index] && First.Slate[Index] != Second.Slate[Index]);
        }
        First.Program.Runtime.Stop();
        TestRunner->TestNull(TEXT("Retired common-control Runtime releases SDK"), First.Program.Runtime.GetScriptEngine());
        CollectGarbage(RF_NoFlags);
        if (!First.Verify(*TestRunner, false, true) || !Second.Verify(*TestRunner, true, true)) return;
        if (!Second.Update(*TestRunner, false) || !Second.Verify(*TestRunner, false, true)) return;
        if (!First.Verify(*TestRunner, false, true)) return;
        TestRunner->AddInfo(TEXT("Widget common isolation: runtimes=2 controls=14 distinctNativeSlate=1 gcBeforeAfterRetirement=1 retiredValuesPreserved=1 survivorUpdates=1 crossMutation=0"));
    }

};
}
#endif
