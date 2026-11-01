#include "RuntimeWidgetTreeTextTestUtils.h"
#include "Components/TextBlock.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Text/STextBlock.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetTreeTextTests
{

    static const TCHAR* TextControlClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");
    static const TCHAR* TextControlSource = TEXT(R"AS(
int ApplyTextAndColor(UTextBlock Text, const FString& Value, float32 R, float32 G, float32 B, float32 A)
{
    Text.SetText(FText::FromString(Value));
    Text.SetColorAndOpacity(FSlateColor(FLinearColor(R, G, B, A)));
    return Text.GetText().ToString() == Value ? 1 : 0;
}
int ReadText(UTextBlock Text, const FString& Expected)
{ return Text.GetText().ToString() == Expected ? 1 : 0; }
)AS");
    struct FTextFixture
    {
        FTreeTextRuntime Program;
        TStrongObjectPtr<UUserWidget> Widget;
        UTextBlock* Text = nullptr;
        bool Load(FAutomationTestBase& Test)
        {
            if (!Program.LoadFixtureProgram(Test, TextControlSource, TextControlClassSource, TEXT("UCoverageRuntimeApiWidget"))) return false;
            Widget.Reset(CreateWidgetFixture(Test, Program, TEXT("NativeTextControl")));
            if (!Test.TestNotNull(TEXT("Native text fixture"), Widget.Get())) return false;
            Text = Widget->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NativeText"));
            if (!Test.TestNotNull(TEXT("Real native text block"), Text)) return false;
            Widget->WidgetTree->RootWidget = Text;
            return true;
        }
    };
    bool Apply(FAutomationTestBase& Test, FTreeTextRuntime& Program, UTextBlock* Text, const FString& Value, const FLinearColor& Color)
    {
        static const TCHAR* Types[] = {TEXT("UTextBlock"), TEXT("FString"), TEXT("float32"), TEXT("float32"), TEXT("float32"), TEXT("float32")};
        int32 Result = INDEX_NONE;
        return Execute(Test, Program, FindGlobal(Test, Program, TEXT("ApplyTextAndColor"), MakeArrayView(Types)),
            [&](asIScriptContext& Context)
            {
                return Test.TestEqual(TEXT("Pass exact native text block"), Context.SetArgObject(0, Text), int(asSUCCESS))
                    && Test.TestEqual(TEXT("Pass readonly text value"), Context.SetArgAddress(1, const_cast<FString*>(&Value)), int(asSUCCESS))
                    && Test.TestEqual(TEXT("Pass R"), Context.SetArgFloat(2, Color.R), int(asSUCCESS))
                    && Test.TestEqual(TEXT("Pass G"), Context.SetArgFloat(3, Color.G), int(asSUCCESS))
                    && Test.TestEqual(TEXT("Pass B"), Context.SetArgFloat(4, Color.B), int(asSUCCESS))
                    && Test.TestEqual(TEXT("Pass A"), Context.SetArgFloat(5, Color.A), int(asSUCCESS));
            }, Result) && Test.TestEqual(TEXT("Script text readback after temporary values"), Result, 1);
    }
    bool Read(FAutomationTestBase& Test, FTreeTextRuntime& Program, UTextBlock* Text, const FString& Expected)
    {
        static const TCHAR* Types[] = {TEXT("UTextBlock"), TEXT("FString")};
        int32 Result = INDEX_NONE;
        return Execute(Test, Program, FindGlobal(Test, Program, TEXT("ReadText"), MakeArrayView(Types)),
            [&](asIScriptContext& Context)
            {
                return Test.TestEqual(TEXT("Pass exact native read target"), Context.SetArgObject(0, Text), int(asSUCCESS))
                    && Test.TestEqual(TEXT("Pass exact expected text"), Context.SetArgAddress(1, const_cast<FString*>(&Expected)), int(asSUCCESS));
            }, Result) && Test.TestEqual(TEXT("Independent text readback"), Result, 1);
    }

TEST_CLASS_WITH_FLAGS(WidgetTextControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(TemporaryTextAndColorValuesReachActualSlateTextBlock)
    {
        FTextFixture Fixture;
        if (!Fixture.Load(*TestRunner)) return;
        const TSharedRef<STextBlock> Slate = StaticCastSharedRef<STextBlock>(Fixture.Text->TakeWidget());
        TestRunner->TestTrue(TEXT("Actual native STextBlock created"), Slate->GetType() == FName(TEXT("STextBlock")));
        const FLinearColor FirstColor(0.125f, 0.375f, 0.625f, 0.5f);
        const FLinearColor SecondColor(0.8f, 0.2f, 0.4f, 0.75f);
        if (!Apply(*TestRunner, Fixture.Program, Fixture.Text, TEXT("First text 第一段"), FirstColor)) return;
        TestRunner->TestEqual(TEXT("Native UTextBlock keeps first script text"), Fixture.Text->GetText().ToString(), FString(TEXT("First text 第一段")));
        TestRunner->TestEqual(TEXT("Actual STextBlock receives first text"), Slate->GetText().ToString(), FString(TEXT("First text 第一段")));
        TestRunner->TestTrue(TEXT("Native UTextBlock keeps first RGBA"), Fixture.Text->GetColorAndOpacity().GetSpecifiedColor().Equals(FirstColor, KINDA_SMALL_NUMBER));
        TestRunner->TestTrue(TEXT("Actual STextBlock receives first RGBA"), Slate->GetColorAndOpacity().GetSpecifiedColor().Equals(FirstColor, KINDA_SMALL_NUMBER));
        const FText SavedText = Fixture.Text->GetText();
        const FSlateColor SavedColor = Fixture.Text->GetColorAndOpacity();
        if (!Apply(*TestRunner, Fixture.Program, Fixture.Text, TEXT("Updated text 第二段"), SecondColor)) return;
        TestRunner->TestEqual(TEXT("Actual STextBlock receives second text"), Slate->GetText().ToString(), FString(TEXT("Updated text 第二段")));
        TestRunner->TestTrue(TEXT("Actual STextBlock receives second RGBA"), Slate->GetColorAndOpacity().GetSpecifiedColor().Equals(SecondColor, KINDA_SMALL_NUMBER));
        TestRunner->TestEqual(TEXT("Copied FText stays independent after script temporaries expire"), SavedText.ToString(), FString(TEXT("First text 第一段")));
        TestRunner->TestTrue(TEXT("Copied FSlateColor stays independent"), SavedColor.GetSpecifiedColor().Equals(FirstColor, KINDA_SMALL_NUMBER));
        if (!Read(*TestRunner, Fixture.Program, Fixture.Text, TEXT("Updated text 第二段"))) return;
        TestRunner->AddInfo(TEXT("Widget text native values: actualSTextBlock=1 writes=2 unicodeText=1 exactRgba=1 scriptReadback=1 copiedTextIndependent=1 copiedColorIndependent=1"));
    }

    TEST_METHOD(UncachedTextAndColorSurviveSlateReleaseAndRebuild)
    {
        FTextFixture Fixture;
        if (!Fixture.Load(*TestRunner)) return;
        TestRunner->TestFalse(TEXT("TextBlock starts without cached Slate"), Fixture.Text->GetCachedWidget().IsValid());
        const FLinearColor BeforeColor(0.1f, 0.3f, 0.7f, 0.9f);
        if (!Apply(*TestRunner, Fixture.Program, Fixture.Text, TEXT("Before Slate"), BeforeColor)) return;
        TestRunner->TestFalse(TEXT("Text/color script calls do not create Slate resources"), Fixture.Text->GetCachedWidget().IsValid());
        TSharedPtr<STextBlock> Original = StaticCastSharedRef<STextBlock>(Fixture.Text->TakeWidget());
        TestRunner->TestEqual(TEXT("First Slate build consumes stored text"), Original->GetText().ToString(), FString(TEXT("Before Slate")));
        TestRunner->TestTrue(TEXT("First Slate build consumes stored color"), Original->GetColorAndOpacity().GetSpecifiedColor().Equals(BeforeColor, KINDA_SMALL_NUMBER));
        const TWeakPtr<STextBlock> Released = Original;
        Fixture.Text->ReleaseSlateResources(true);
        Original.Reset();
        TestRunner->TestFalse(TEXT("Released text Slate has no external owner"), Released.IsValid());
        TestRunner->TestFalse(TEXT("TextBlock release clears cached Slate"), Fixture.Text->GetCachedWidget().IsValid());
        const FLinearColor AfterColor(0.9f, 0.4f, 0.2f, 0.6f);
        if (!Apply(*TestRunner, Fixture.Program, Fixture.Text, TEXT("After release"), AfterColor)) return;
        const TSharedRef<STextBlock> Rebuilt = StaticCastSharedRef<STextBlock>(Fixture.Text->TakeWidget());
        TestRunner->TestEqual(TEXT("Rebuilt Slate consumes later stored text"), Rebuilt->GetText().ToString(), FString(TEXT("After release")));
        TestRunner->TestTrue(TEXT("Rebuilt Slate consumes later stored RGBA"), Rebuilt->GetColorAndOpacity().GetSpecifiedColor().Equals(AfterColor, KINDA_SMALL_NUMBER));
        if (!Apply(*TestRunner, Fixture.Program, Fixture.Text, TEXT(""), FLinearColor::Transparent)) return;
        TestRunner->TestTrue(TEXT("Live rebuilt Slate receives empty text"), Rebuilt->GetText().IsEmpty());
        TestRunner->TestTrue(TEXT("Live rebuilt Slate receives transparent RGBA"), Rebuilt->GetColorAndOpacity().GetSpecifiedColor().Equals(FLinearColor::Transparent, KINDA_SMALL_NUMBER));
        if (!Read(*TestRunner, Fixture.Program, Fixture.Text, TEXT(""))) return;
        TestRunner->AddInfo(TEXT("Widget text resource lifecycle: uncached=1 noImplicitSlate=1 storedStateApplied=1 released=1 rebuilt=1 emptyText=1 transparentRgba=1 scriptReadback=1"));
    }

    TEST_METHOD(TwoRuntimeTextBlocksKeepValuesAcrossGcAndRetirement)
    {
        FTextFixture First;
        FTextFixture Second;
        if (!First.Load(*TestRunner) || !Second.Load(*TestRunner)) return;
        const TSharedRef<STextBlock> A = StaticCastSharedRef<STextBlock>(First.Text->TakeWidget());
        const TSharedRef<STextBlock> B = StaticCastSharedRef<STextBlock>(Second.Text->TakeWidget());
        TestRunner->TestTrue(TEXT("Distinct native text blocks and Slate identities"), First.Text != Second.Text && A != B);
        if (!Apply(*TestRunner, First.Program, First.Text, TEXT("First Runtime"), FLinearColor::Red)
            || !Apply(*TestRunner, Second.Program, Second.Text, TEXT("Second Runtime"), FLinearColor::Blue)) return;
        const TWeakObjectPtr<UTextBlock> WeakA(First.Text);
        const TWeakObjectPtr<UTextBlock> WeakB(Second.Text);
        CollectGarbage(RF_NoFlags);
        TestRunner->TestTrue(TEXT("Native first WidgetTree retains text across GC"), WeakA.IsValid());
        TestRunner->TestTrue(TEXT("Native second WidgetTree retains text across GC"), WeakB.IsValid());
        if (!WeakA.IsValid() || !WeakB.IsValid()) return;
        if (!Read(*TestRunner, First.Program, WeakA.Get(), TEXT("First Runtime"))
            || !Read(*TestRunner, Second.Program, WeakB.Get(), TEXT("Second Runtime"))) return;
        First.Program.Runtime.Stop();
        TestRunner->TestNull(TEXT("First text Runtime releases SDK"), First.Program.Runtime.GetScriptEngine());
        CollectGarbage(RF_NoFlags);
        TestRunner->TestTrue(TEXT("Native text widgets survive retirement and GC"), WeakA.IsValid() && WeakB.IsValid());
        if (!WeakA.IsValid() || !WeakB.IsValid()) return;
        TestRunner->TestEqual(TEXT("Retired native Slate retains exact text"), A->GetText().ToString(), FString(TEXT("First Runtime")));
        TestRunner->TestTrue(TEXT("Retired native Slate retains exact color"), A->GetColorAndOpacity().GetSpecifiedColor().Equals(FLinearColor::Red, KINDA_SMALL_NUMBER));
        if (!Apply(*TestRunner, Second.Program, WeakB.Get(), TEXT("Surviving Runtime"), FLinearColor::Green)) return;
        TestRunner->TestEqual(TEXT("Surviving Runtime updates its exact Slate text"), B->GetText().ToString(), FString(TEXT("Surviving Runtime")));
        TestRunner->TestTrue(TEXT("Surviving Runtime updates its exact Slate color"), B->GetColorAndOpacity().GetSpecifiedColor().Equals(FLinearColor::Green, KINDA_SMALL_NUMBER));
        TestRunner->TestEqual(TEXT("Surviving Runtime cannot mutate retired Slate text"), A->GetText().ToString(), FString(TEXT("First Runtime")));
        TestRunner->AddInfo(TEXT("Widget text isolation: runtimes=2 nativeTrees=2 exactSlateWidgets=1 gcBeforeAfterRetirement=1 retiredValuesPreserved=1 survivorUpdates=1 crossMutation=0"));
    }

};
}
#endif
