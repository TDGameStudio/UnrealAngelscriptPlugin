#include "RuntimeWidgetResourceTestUtils.h"
#include "Components/Image.h"
#include "Components/Button.h"
#include "Engine/Texture2D.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetResourceTests
{
    static const TCHAR* ResourceFixtureClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
TEST_CLASS_WITH_FLAGS(WidgetResources, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ImageResourceBrushRoundTrip)
	{
		FResourceRuntime Engine;
		const FString ScriptBody = TEXT(R"AS(
			int ImageResourceBrushRoundTrip(UTexture2D Texture)
			{
				UImage Image = Cast<UImage>(MakeWidget(UImage::StaticClass(), FName("ImageResourceProbe")));
				if (Image == nullptr || Texture == nullptr)
				{
					return 0;
				}

				Image.SetBrushFromTexture(Texture, true);
				FSlateBrush TextureBrush(Texture, FVector2D(32.0f, 16.0f), FLinearColor(0.2f, 0.4f, 0.6f, 1.0f));
				Image.SetBrush(TextureBrush);
				return 1;
			}
			)AS");
        if (!Engine.LoadFixtureProgram(*TestRunner, ScriptBody, ResourceFixtureClassSource)) return;

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetImageResourceFixture"));
		const FName TextureName = MakeUniqueObjectName(
			GetTransientPackage(),
			UTexture2D::StaticClass(),
			TEXT("CoverageWidgetImageResourceTexture"));
		UTexture2D* Texture = NewObject<UTexture2D>(GetTransientPackage(), TextureName, RF_Transient);
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget image resource fixture should be created")));
		ASSERT_THAT(IsNotNull(Texture, TEXT("Texture resource fixture should be created")));
		if (Widget == nullptr || Texture == nullptr)
		{
			return;
		}
		AngelscriptWidgetResourceTests::FScopedRootedObject WidgetRoot(Widget);
		AngelscriptWidgetResourceTests::FScopedRootedObject TextureRoot(Texture);


		FResourceModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_ImageResourceBrush"),
			BuildScript(*Widget, ScriptBody));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("UImage texture brush resource script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		FResourceGlobalFunctionInvoker Executor(
			*TestRunner,
			Engine,
			ModuleScope.GetModule(),
			TEXT("int ImageResourceBrushRoundTrip(UTexture2D)"));
		ASSERT_THAT(IsTrue(Executor.IsValid(), TEXT("Image resource brush round-trip function should resolve")));
		if (!Executor.IsValid())
		{
			return;
		}
		const int32 Result = Executor.AddArgObject(Texture).CallAndReturn<int32>(0);
		ASSERT_THAT(AreEqual(1, Result, TEXT("UImage texture brush resource case should execute")));
		if (Result != 1)
		{
			return;
		}

		UImage* ImageProbe = FindWidgetByName<UImage>(*Widget, TEXT("ImageResourceProbe"));
		ASSERT_THAT(IsNotNull(ImageProbe, TEXT("ImageResourceProbe should remain in the widget tree")));
		if (ImageProbe == nullptr)
		{
			return;
		}

		const FSlateBrush& Brush = ImageProbe->GetBrush();
		ASSERT_THAT(IsTrue(Brush.GetResourceObject() == Texture, TEXT("ImageResourceProbe should keep the script-assigned texture resource")));
		ASSERT_THAT(IsTrue(
			FMath::IsNearlyEqual(32.0f, Brush.ImageSize.X) && FMath::IsNearlyEqual(16.0f, Brush.ImageSize.Y),
			TEXT("ImageResourceProbe should keep the script-assigned texture brush size")));
		ASSERT_THAT(IsTrue(
			Brush.TintColor.GetSpecifiedColor().Equals(FLinearColor(0.2f, 0.4f, 0.6f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("ImageResourceProbe should keep the script-assigned texture brush tint")));
        TestRunner->AddInfo(TEXT("Retained Widget resource scenario: ImageResourceBrushRoundTrip assertions=9 globals=1 Result=1"));
	}

	TEST_METHOD(ButtonStyleRoundTrip)
	{
		FResourceRuntime Engine;
		const FString ScriptBody = TEXT(R"AS(
			int ButtonStyleRoundTrip()
			{
				UButton Button = Cast<UButton>(MakeWidget(UButton::StaticClass(), FName("ButtonStyleProbe")));
				if (Button == nullptr)
				{
					return 0;
				}

				FButtonStyle Style = Button.WidgetStyle;
				Style.Normal = FSlateBrush(FLinearColor(0.10f, 0.20f, 0.30f, 1.0f));
				Style.Hovered = FSlateBrush(FLinearColor(0.20f, 0.30f, 0.40f, 1.0f));
				Style.Pressed = FSlateBrush(FLinearColor(0.30f, 0.40f, 0.50f, 1.0f));
				Style.Disabled = FSlateBrush(FLinearColor(0.40f, 0.50f, 0.60f, 1.0f));
				Style.NormalPadding = FMargin(1.0f, 2.0f, 3.0f, 4.0f);
				Style.PressedPadding = FMargin(5.0f, 6.0f, 7.0f, 8.0f);
				Button.WidgetStyle = Style;

				FButtonStyle CopiedStyle = Button.WidgetStyle;
				CopiedStyle.Normal = FSlateBrush(FLinearColor(0.55f, 0.65f, 0.75f, 1.0f));
				CopiedStyle.PressedPadding = FMargin(9.0f, 10.0f, 11.0f, 12.0f);
				Button.SetStyle(CopiedStyle);
				return 1;
			}
			)AS");
        if (!Engine.LoadFixtureProgram(*TestRunner, ScriptBody, ResourceFixtureClassSource)) return;

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetButtonStyleFixture"));
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget button style fixture should be created")));
		if (Widget == nullptr)
		{
			return;
		}
		AngelscriptWidgetResourceTests::FScopedRootedObject WidgetRoot(Widget);


		FResourceModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_ButtonStyleRoundTrip"),
			BuildScript(*Widget, ScriptBody));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("UButton FButtonStyle round-trip script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		FResourceRuntime& Module = ModuleScope.GetModule();
		const bool bExecuted = ExecuteAndExpectInt(
			*TestRunner,
			Engine,
			Module,
			TEXT("int ButtonStyleRoundTrip()"),
			TEXT("UButton WidgetStyle and SetStyle should accept script-populated FButtonStyle"),
			1);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("UButton FButtonStyle round-trip case should execute")));
		if (!bExecuted)
		{
			return;
		}

		UButton* ButtonProbe = FindWidgetByName<UButton>(*Widget, TEXT("ButtonStyleProbe"));
		ASSERT_THAT(IsNotNull(ButtonProbe, TEXT("ButtonStyleProbe should remain in the widget tree")));
		if (ButtonProbe == nullptr)
		{
			return;
		}

		const FButtonStyle& AppliedStyle = ButtonProbe->GetStyle();
		ASSERT_THAT(IsTrue(
			AppliedStyle.Normal.TintColor.GetSpecifiedColor().Equals(FLinearColor(0.55f, 0.65f, 0.75f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("ButtonStyleProbe should keep the SetStyle-applied normal brush")));
		ASSERT_THAT(IsTrue(
			AppliedStyle.Hovered.TintColor.GetSpecifiedColor().Equals(FLinearColor(0.20f, 0.30f, 0.40f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("ButtonStyleProbe should preserve WidgetStyle-assigned hovered brush through copied SetStyle")));
		ASSERT_THAT(IsTrue(
			AppliedStyle.Pressed.TintColor.GetSpecifiedColor().Equals(FLinearColor(0.30f, 0.40f, 0.50f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("ButtonStyleProbe should preserve WidgetStyle-assigned pressed brush through copied SetStyle")));
		ASSERT_THAT(IsTrue(
			AppliedStyle.Disabled.TintColor.GetSpecifiedColor().Equals(FLinearColor(0.40f, 0.50f, 0.60f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("ButtonStyleProbe should preserve WidgetStyle-assigned disabled brush through copied SetStyle")));
		ASSERT_THAT(IsTrue(
			AppliedStyle.NormalPadding == FMargin(1.0f, 2.0f, 3.0f, 4.0f),
			TEXT("ButtonStyleProbe should preserve WidgetStyle-assigned normal padding through copied SetStyle")));
		ASSERT_THAT(IsTrue(
			AppliedStyle.PressedPadding == FMargin(9.0f, 10.0f, 11.0f, 12.0f),
			TEXT("ButtonStyleProbe should keep the SetStyle-applied pressed padding")));
        TestRunner->AddInfo(TEXT("Retained Widget resource scenario: ButtonStyleRoundTrip assertions=10 globals=1 Result=1"));
	}

};
}
#endif
