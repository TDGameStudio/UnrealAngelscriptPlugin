#include "RuntimeWidgetTreeTextTestUtils.h"
#include "Components/TextBlock.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetTreeTextTests
{
    static const TCHAR* TreeFixtureClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeWidget : UUserWidget
			{
			}
			)AS");
    static const TCHAR* TextFixtureClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
TEST_CLASS_WITH_FLAGS(WidgetTreeText, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(WidgetTreeRuntimeOperations)
	{
        FTreeTextRuntime Engine;
        if (!Engine.LoadFixtureProgram(*TestRunner, FString(), TreeFixtureClassSource, TEXT("UCoverageRuntimeWidget"), true)) return;
        UClass* WidgetClass = Engine.Runtime.FindScriptClass(TEXT("UCoverageRuntimeWidget"));
        if (!TestRunner->TestNotNull(TEXT("UCoverageRuntimeWidget should compile"), WidgetClass)
            || !TestRunner->TestTrue(TEXT("UCoverageRuntimeWidget should derive UUserWidget"), WidgetClass->IsChildOf<UUserWidget>())) return;
		if (WidgetClass == nullptr)
		{
			return;
		}

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("TreeFixture"));
		if (Widget == nullptr || Widget->WidgetTree == nullptr)
		{
			return;
		}
		FScopedRootedObject WidgetRoot(Widget);

		FTreeTextModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_Tree"),
			BuildWidgetTreeScript(*Widget));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Widget tree runtime operation script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		FTreeTextRuntime& Module = ModuleScope.GetModule();
		const FExpectedInt Cases[] = {
			{ TEXT("int FixtureResolves()"), TEXT("FindObject should resolve transient widget fixture"), 1 },
			{ TEXT("int InitialRootIsNull()"), TEXT("runtime widget should start without root"), 1 },
			{ TEXT("int ConstructTextRoot()"), TEXT("ConstructWidget should create a UTextBlock root candidate"), 1 },
			{ TEXT("int RootRoundTripAndEnumeration()"), TEXT("SetRootWidget/GetRootWidget/GetAllWidgets should round-trip root"), 1 },
			{ TEXT("int RemoveClearsRootAndTree()"), TEXT("RemoveWidget should clear root and tree enumeration"), 1 },
		};
		const bool bExecuted = ExecuteBatchAndExpectInt(*TestRunner, Engine, Module, Cases);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Widget tree runtime operation cases should execute")));
		if (!bExecuted)
		{
			return;
		}

		TArray<UWidget*> Widgets;
		Widget->WidgetTree->GetAllWidgets(Widgets);
		ASSERT_THAT(IsNull(Widget->GetRootWidget(), TEXT("native postcondition should have no root widget")));
		ASSERT_THAT(AreEqual(0, Widgets.Num(), TEXT("native postcondition should have empty WidgetTree")));
        TestRunner->AddInfo(TEXT("Retained Widget tree coverage: originalAssertions=4 globals=5 results=1,1,1,1,1 nativeRootNull=1 nativeTreeEmpty=1"));
	}

	TEST_METHOD(TextBlockTextAndColorRoundTrip)
	{
        FTreeTextRuntime Engine;
		const FString ScriptBody = TEXT(R"AS(
			int TextBlockTextAndColor()
			{
				UTextBlock Text = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), FName("FocusedTextProbe")));
				if (Text == nullptr)
				{
					return 0;
				}

				Text.SetText(FText::FromString("Coverage Text"));
				if (Text.GetText().ToString() != "Coverage Text")
				{
					return 10;
				}

				Text.SetText(FText::FromString("Updated Coverage Text"));
				if (Text.GetText().ToString() != "Updated Coverage Text")
				{
					return 20;
				}

				Text.SetColorAndOpacity(FSlateColor(FLinearColor(0.125f, 0.375f, 0.625f, 1.0f)));
				return 1;
			}
			)AS");
        if (!Engine.LoadFixtureProgram(*TestRunner, ScriptBody, TextFixtureClassSource, TEXT("UCoverageRuntimeApiWidget"))) return;

		UUserWidget* Widget = CreateWidgetFixture(*TestRunner, Engine, TEXT("CoverageWidgetTextBlockTextFixture"));
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget text block fixture should be created")));
		if (Widget == nullptr)
		{
			return;
		}
		FScopedRootedObject WidgetRoot(Widget);


		FTreeTextModuleScope ModuleScope(
			*TestRunner,
			Engine,
			TEXT("ASCoverageWidget_TextBlockTextColor"),
			BuildScript(*Widget, ScriptBody));
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("TextBlock text/color script should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		FTreeTextRuntime& Module = ModuleScope.GetModule();
		const bool bExecuted = ExecuteAndExpectInt(
			*TestRunner,
			Engine,
			Module,
			TEXT("int TextBlockTextAndColor()"),
			TEXT("UTextBlock SetText/GetText/SetColorAndOpacity should execute from script"),
			1);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("TextBlock text/color case should execute")));
		if (!bExecuted)
		{
			return;
		}

		UTextBlock* TextProbe = FindWidgetByName<UTextBlock>(*Widget, TEXT("FocusedTextProbe"));
		ASSERT_THAT(IsNotNull(TextProbe, TEXT("FocusedTextProbe should remain in the widget tree")));
		if (TextProbe == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			FString(TEXT("Updated Coverage Text")),
			TextProbe->GetText().ToString(),
			TEXT("FocusedTextProbe should keep script-assigned text")));
		ASSERT_THAT(IsTrue(
			TextProbe->GetColorAndOpacity().GetSpecifiedColor().Equals(FLinearColor(0.125f, 0.375f, 0.625f, 1.0f), KINDA_SMALL_NUMBER),
			TEXT("FocusedTextProbe should keep script-assigned color and opacity")));
        TestRunner->AddInfo(TEXT("Retained Widget text coverage: originalAssertions=6 globals=1 result=1 nativeText=UpdatedCoverageText nativeRgba=0.125,0.375,0.625,1"));
	}

};
}
#endif
