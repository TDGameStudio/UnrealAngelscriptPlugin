#include "RuntimeWidgetBorderMarginTestUtils.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Animation/WidgetAnimation.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetBorderMarginTests
{
    static const TCHAR* BorderFixtureClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
TEST_CLASS_WITH_FLAGS(WidgetBorderMargin, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(BorderAndMarginStateRoundTrips)
	{
		FBorderMarginRuntime Engine;

		const FString ScriptBody = TEXT(R"AS(
			int BorderAndMarginOperations()
			{
				UBorder Border = Cast<UBorder>(MakeWidget(UBorder::StaticClass(), FName("BorderProbe")));
				UTextBlock Content = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("BorderContentProbe")));
				if (Border == nullptr || Content == nullptr)
				{
					return 0;
				}

				FMargin Padding = FMargin(4.0f, 5.0f, 6.0f, 7.0f);
				if (Padding.GetTotalSpaceAlongHorizontal() != 10.0f
					|| Padding.GetTotalSpaceAlongVertical() != 12.0f)
				{
					return 10;
				}

				FSlateBrush Brush = FSlateBrush(FLinearColor(0.05f, 0.15f, 0.25f, 1.0f));
				Brush.DrawAs = ESlateBrushDrawType::Border;
				Brush.Margin = Padding;
				Brush.TintColor = FSlateColor(FLinearColor(0.35f, 0.45f, 0.55f, 1.0f));
				Border.SetBrush(Brush);
				Border.SetBrushColor(FLinearColor(0.65f, 0.55f, 0.45f, 1.0f));
				Border.SetContentColorAndOpacity(FLinearColor(0.25f, 0.5f, 0.75f, 1.0f));
				Border.SetPadding(Padding);
				Border.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
				Border.SetVerticalAlignment(EVerticalAlignment::VAlign_Bottom);
				return Border.SetContent(Content) != nullptr && Content.GetParent() == Border ? 1 : 20;
			}
			)AS");
        if (!Engine.LoadFixtureProgram(*TestRunner, ScriptBody, BorderFixtureClassSource)) return;

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetBorderMarginFixture"));
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget border/margin fixture should be created")));
		if (Widget == nullptr)
		{
			return;
		}
		AngelscriptWidgetBorderMarginTests::FScopedRootedObject WidgetRoot(Widget);


		FBorderMarginModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_BorderMargin"),
			BuildScript(*Widget, ScriptBody));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Border/FMargin state script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		FBorderMarginRuntime& Module = ModuleScope.GetModule();
		const bool bExecuted = ExecuteAndExpectInt(
			*TestRunner,
			Engine,
			Module,
			TEXT("int BorderAndMarginOperations()"),
			TEXT("UBorder setters and FMargin operations should execute from script"),
			1);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Border/FMargin state case should execute")));
		if (!bExecuted)
		{
			return;
		}

		UBorder* BorderProbe = FindWidgetByName<UBorder>(*Widget, TEXT("BorderProbe"));
		UTextBlock* ContentProbe = FindWidgetByName<UTextBlock>(*Widget, TEXT("BorderContentProbe"));
		ASSERT_THAT(IsNotNull(BorderProbe, TEXT("BorderProbe should remain in the widget tree")));
		ASSERT_THAT(IsNotNull(ContentProbe, TEXT("BorderContentProbe should remain in the widget tree")));
		if (BorderProbe == nullptr || ContentProbe == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ContentProbe->GetParent() == BorderProbe, TEXT("BorderContentProbe should keep script-assigned parent")));
		ASSERT_THAT(AreEqual(
			static_cast<int32>(ESlateBrushDrawType::Border),
			static_cast<int32>(BorderProbe->Background.DrawAs.GetValue()),
			TEXT("BorderProbe should keep script-assigned brush draw type")));
		ASSERT_THAT(IsTrue(
			BorderProbe->Background.Margin == FMargin(4.0f, 5.0f, 6.0f, 7.0f),
			TEXT("BorderProbe should keep script-assigned brush margin")));
		ASSERT_THAT(IsTrue(
			BorderProbe->Background.TintColor.GetSpecifiedColor().Equals(FLinearColor(0.35f, 0.45f, 0.55f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("BorderProbe should keep script-assigned brush tint")));
		ASSERT_THAT(IsTrue(
			BorderProbe->GetBrushColor().Equals(FLinearColor(0.65f, 0.55f, 0.45f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("BorderProbe should keep script-assigned brush color")));
		ASSERT_THAT(IsTrue(
			BorderProbe->GetContentColorAndOpacity().Equals(FLinearColor(0.25f, 0.5f, 0.75f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("BorderProbe should keep script-assigned content color")));
		ASSERT_THAT(IsTrue(BorderProbe->GetPadding() == FMargin(4.0f, 5.0f, 6.0f, 7.0f), TEXT("BorderProbe should keep script-assigned padding")));
		ASSERT_THAT(AreEqual(static_cast<int32>(HAlign_Center), static_cast<int32>(BorderProbe->GetHorizontalAlignment()), TEXT("BorderProbe should keep script-assigned horizontal alignment")));
		ASSERT_THAT(AreEqual(static_cast<int32>(VAlign_Bottom), static_cast<int32>(BorderProbe->GetVerticalAlignment()), TEXT("BorderProbe should keep script-assigned vertical alignment")));
        TestRunner->AddInfo(TEXT("Retained Widget border/margin: BorderAndMarginStateRoundTrips assertions=14 scripts=1 nativeChecks=1"));
	}

	TEST_METHOD(WidgetAnimationAssetFreePlaybackBoundary)
	{
		FBorderMarginRuntime Engine;
        if (!Engine.LoadFixtureProgram(*TestRunner, TEXT(""), BorderFixtureClassSource)) return;
		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetAnimationBoundaryFixture"));
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget animation boundary fixture should be created")));
		if (Widget == nullptr)
		{
			return;
		}
		AngelscriptWidgetBorderMarginTests::FScopedRootedObject WidgetRoot(Widget);

		UWidgetAnimation* Animation = NewObject<UWidgetAnimation>(GetTransientPackage(), TEXT("CoverageAssetFreeWidgetAnimation"));
		ASSERT_THAT(IsNotNull(Animation, TEXT("Asset-free UWidgetAnimation should be constructible")));
		if (Animation == nullptr)
		{
			return;
		}
		AngelscriptWidgetBorderMarginTests::FScopedRootedObject AnimationRoot(Animation);

		FObjectProperty* MovieSceneProperty = FindFProperty<FObjectProperty>(UWidgetAnimation::StaticClass(), TEXT("MovieScene"));
		ASSERT_THAT(IsNotNull(MovieSceneProperty, TEXT("UWidgetAnimation should expose its MovieScene property")));
		if (MovieSceneProperty == nullptr)
		{
			return;
		}

		UObject* MovieScene = MovieSceneProperty->GetObjectPropertyValue_InContainer(Animation);
		ASSERT_THAT(IsNull(MovieScene, TEXT("Asset-free UWidgetAnimation should not contain a playable MovieScene")));
		TestRunner->AddInfo(TEXT("Headless Coverage records WidgetAnimation playback as an asset-backed ceiling; reflection surfaces remain covered separately."));
        TestRunner->AddInfo(TEXT("Retained Widget animation boundary: WidgetAnimationAssetFreePlaybackBoundary assertions=4 nativeOnly=1 movieSceneNull=1 playbackAttempted=0"));
	}
};
}
#endif
