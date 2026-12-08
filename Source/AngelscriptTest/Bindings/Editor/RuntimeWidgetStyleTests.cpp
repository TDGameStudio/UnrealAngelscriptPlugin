#include "RuntimeWidgetStyleTestUtils.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/ComboBoxString.h"
#include "Components/VerticalBox.h"
#include "Components/SizeBox.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetStyleTests
{
    static const TCHAR* StyleFixtureClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
TEST_CLASS_WITH_FLAGS(WidgetStyle, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(SlateStyleValueTypes)
	{
		FStyleRuntime Engine;
		const FString ScriptBody = TEXT(R"AS(
			int SlateColorAndBrushConstructors()
			{
				FSlateColor LinearColor = FSlateColor(FLinearColor(0.2f, 0.4f, 0.6f, 1.0f));
				FSlateColor TableColor = FSlateColor(EStyleColor::Foreground);
				FSlateBrush ColorBrush = FSlateBrush(FLinearColor(0.9f, 0.1f, 0.2f, 1.0f));
				FSlateBrush StyleBrush = FSlateBrush(FName("WhiteBrush"));

				UImage Image = Cast<UImage>(MakeWidget(UImage::StaticClass(), FName("SlateStyleImageProbe")));
				UTextBlock Text = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("SlateStyleTextProbe")));
				if (Image == nullptr || Text == nullptr)
				{
					return 0;
				}

				Image.SetBrush(ColorBrush);
				Image.SetBrushTintColor(LinearColor);
				Text.SetColorAndOpacity(TableColor);
				Text.SetFontSize(18);
				return 1;
			}
			)AS");
        if (!Engine.LoadFixtureProgram(*TestRunner, ScriptBody, StyleFixtureClassSource)) return;

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetSlateStyleFixture"));
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget slate style fixture should be created")));
		if (Widget == nullptr)
		{
			return;
		}
		AngelscriptWidgetStyleTests::FScopedRootedObject WidgetRoot(Widget);


		FStyleModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_SlateStyleValues"),
			BuildScript(*Widget, ScriptBody));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Slate style value script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		FStyleRuntime& Module = ModuleScope.GetModule();
		const bool bExecuted = ExecuteAndExpectInt(
			*TestRunner,
			Engine,
			Module,
			TEXT("int SlateColorAndBrushConstructors()"),
			TEXT("FSlateColor/FSlateBrush constructors should be callable from script and applicable to widgets"),
			1);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Slate style value case should execute")));
		if (!bExecuted)
		{
			return;
		}

		UImage* ImageProbe = FindWidgetByName<UImage>(*Widget, TEXT("SlateStyleImageProbe"));
		UTextBlock* TextProbe = FindWidgetByName<UTextBlock>(*Widget, TEXT("SlateStyleTextProbe"));
		ASSERT_THAT(IsNotNull(ImageProbe, TEXT("SlateStyleImageProbe should remain in the widget tree")));
		ASSERT_THAT(IsNotNull(TextProbe, TEXT("SlateStyleTextProbe should remain in the widget tree")));
		if (TextProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(18.0f, TextProbe->GetFontSize()), TEXT("SlateStyleTextProbe should keep script-assigned font size")));
        TestRunner->AddInfo(TEXT("Retained Widget style scenario: SlateStyleValueTypes assertions=6 globals=1 results=1 nativeChecks=1"));
	}

	TEST_METHOD(ComboPanelSizeBoxAndBrushStateRoundTrips)
	{
		FStyleRuntime Engine;
		const FString ScriptBody = TEXT(R"AS(
			int ComboBoxStringOptions()
			{
				UComboBoxString Combo = Cast<UComboBoxString>(MakeWidget(UComboBoxString::StaticClass(), FName("ComboProbe")));
				if (Combo == nullptr)
				{
					return 0;
				}

				Combo.AddOption("Low");
				Combo.AddOption("Medium");
				Combo.AddOption("High");
				if (Combo.GetOptionCount() != 3 || Combo.FindOptionIndex("Medium") != 1)
				{
					return 10;
				}

				Combo.SetSelectedOption("High");
				if (Combo.GetSelectedOption() != "High")
				{
					return 20;
				}

				if (!Combo.RemoveOption("Medium"))
				{
					return 30;
				}
				if (Combo.GetOptionCount() != 2 || Combo.FindOptionIndex("Medium") != -1)
				{
					return 40;
				}

				return 1;
			}

			int PanelWidgetBaseOperations()
			{
				UPanelWidget Panel = Cast<UPanelWidget>(MakeWidget(UVerticalBox::StaticClass(), FName("PanelBaseProbe")));
				UTextBlock First = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("PanelBaseFirst")));
				UTextBlock Second = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("PanelBaseSecond")));
				if (Panel == nullptr || First == nullptr || Second == nullptr)
				{
					return 0;
				}

				if (Panel.AddChild(First) == nullptr || Panel.AddChild(Second) == nullptr)
				{
					return 10;
				}
				if (Panel.GetChildrenCount() != 2 || Panel.GetChildAt(1) != Second)
				{
					return 20;
				}
				if (!Panel.RemoveChild(First) || First.GetParent() != nullptr)
				{
					return 30;
				}
				if (Panel.GetChildrenCount() != 1 || Panel.GetChildAt(0) != Second)
				{
					return 40;
				}

				Panel.ClearChildren();
				return !Panel.HasAnyChildren() && Second.GetParent() == nullptr ? 1 : 50;
			}

			int SizeBoxOverrideAccessors()
			{
				USizeBox SizeBox = Cast<USizeBox>(MakeWidget(USizeBox::StaticClass(), FName("SizeBoxRoundTripProbe")));
				if (SizeBox == nullptr)
				{
					return 0;
				}

				SizeBox.SetWidthOverride(321.0f);
				SizeBox.SetHeightOverride(123.0f);
				SizeBox.SetMinDesiredWidth(222.0f);
				return 1;
			}

			int SlateBrushFieldRoundTrip()
			{
				UImage Image = Cast<UImage>(MakeWidget(UImage::StaticClass(), FName("BrushFieldProbe")));
				if (Image == nullptr)
				{
					return 0;
				}

				FSlateBrush Brush = FSlateBrush(FLinearColor(0.15f, 0.25f, 0.35f, 1.0f));
				Brush.ImageSize = FVector2f(48.0f, 24.0f);
				Brush.DrawAs = ESlateBrushDrawType::Box;
				Brush.TintColor = FSlateColor(FLinearColor(0.45f, 0.55f, 0.65f, 1.0f));
				Image.SetBrush(Brush);
				return 1;
			}
			)AS");
        if (!Engine.LoadFixtureProgram(*TestRunner, ScriptBody, StyleFixtureClassSource)) return;

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetComboPanelSizeFixture"));
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget combo/panel/size fixture should be created")));
		if (Widget == nullptr)
		{
			return;
		}
		AngelscriptWidgetStyleTests::FScopedRootedObject WidgetRoot(Widget);


		FStyleModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_ComboPanelSizeBrush"),
			BuildScript(*Widget, ScriptBody));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("ComboBoxString/panel/SizeBox/brush state script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		const FExpectedInt Cases[] = {
			{ TEXT("int ComboBoxStringOptions()"), TEXT("UComboBoxString option and selected option methods should execute"), 1 },
			{ TEXT("int PanelWidgetBaseOperations()"), TEXT("UPanelWidget AddChild/RemoveChild/ClearChildren should execute through the base type"), 1 },
			{ TEXT("int SizeBoxOverrideAccessors()"), TEXT("USizeBox override setters/getters should round-trip"), 1 },
			{ TEXT("int SlateBrushFieldRoundTrip()"), TEXT("FSlateBrush ImageSize/DrawAs/TintColor fields should be script-writable"), 1 },
		};
		FStyleRuntime& Module = ModuleScope.GetModule();
		const bool bExecuted = ExecuteBatchAndExpectInt(*TestRunner, Engine, Module, Cases);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("ComboBoxString/panel/SizeBox/brush state cases should execute")));
		if (!bExecuted)
		{
			return;
		}

		UComboBoxString* ComboProbe = FindWidgetByName<UComboBoxString>(*Widget, TEXT("ComboProbe"));
		UVerticalBox* PanelBaseProbe = FindWidgetByName<UVerticalBox>(*Widget, TEXT("PanelBaseProbe"));
		USizeBox* SizeBoxProbe = FindWidgetByName<USizeBox>(*Widget, TEXT("SizeBoxRoundTripProbe"));
		UImage* BrushFieldProbe = FindWidgetByName<UImage>(*Widget, TEXT("BrushFieldProbe"));
		ASSERT_THAT(IsNotNull(ComboProbe, TEXT("ComboProbe should remain in the widget tree")));
		if (ComboProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(2, ComboProbe->GetOptionCount(), TEXT("ComboProbe should keep script-mutated option count")));
		ASSERT_THAT(AreEqual(FString(TEXT("High")), ComboProbe->GetSelectedOption(), TEXT("ComboProbe should keep script-selected option")));
		ASSERT_THAT(IsNotNull(PanelBaseProbe, TEXT("PanelBaseProbe should remain in the widget tree")));
		if (PanelBaseProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(PanelBaseProbe->HasAnyChildren(), TEXT("PanelBaseProbe should be empty after base ClearChildren")));
		ASSERT_THAT(IsNotNull(SizeBoxProbe, TEXT("SizeBoxRoundTripProbe should remain in the widget tree")));
		if (SizeBoxProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(SizeBoxProbe->IsWidthOverride(), TEXT("SizeBoxRoundTripProbe should keep width override flag")));
		ASSERT_THAT(IsTrue(SizeBoxProbe->IsHeightOverride(), TEXT("SizeBoxRoundTripProbe should keep height override flag")));
		ASSERT_THAT(IsTrue(SizeBoxProbe->IsMinDesiredWidthOverride(), TEXT("SizeBoxRoundTripProbe should keep min desired width override flag")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(321.0f, SizeBoxProbe->GetWidthOverride()), TEXT("SizeBoxRoundTripProbe should keep width override")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(123.0f, SizeBoxProbe->GetHeightOverride()), TEXT("SizeBoxRoundTripProbe should keep height override")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(222.0f, SizeBoxProbe->GetMinDesiredWidth()), TEXT("SizeBoxRoundTripProbe should keep min desired width")));
		ASSERT_THAT(IsNotNull(BrushFieldProbe, TEXT("BrushFieldProbe should remain in the widget tree")));
		if (BrushFieldProbe == nullptr)
		{
			return;
		}
		const FSlateBrush& Brush = BrushFieldProbe->GetBrush();
		ASSERT_THAT(IsTrue(
			FMath::IsNearlyEqual(48.0f, Brush.ImageSize.X) && FMath::IsNearlyEqual(24.0f, Brush.ImageSize.Y),
			TEXT("BrushFieldProbe should keep script-assigned brush image size")));
		ASSERT_THAT(AreEqual(
			static_cast<int32>(ESlateBrushDrawType::Box),
			static_cast<int32>(Brush.DrawAs.GetValue()),
			TEXT("BrushFieldProbe should keep script-assigned brush draw type")));
		ASSERT_THAT(IsTrue(
			Brush.TintColor.GetSpecifiedColor().Equals(FLinearColor(0.45f, 0.55f, 0.65f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("BrushFieldProbe should keep script-assigned brush tint color")));
        TestRunner->AddInfo(TEXT("Retained Widget style scenario: ComboPanelSizeBoxAndBrushStateRoundTrips assertions=19 globals=4 results=1 nativeChecks=1"));
	}

};
}
#endif
