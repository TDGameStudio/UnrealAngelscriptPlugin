#include "RuntimeWidgetStateTestUtils.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/SWidget.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetStateTests
{
    static const TCHAR* ControlFixtureClassSource = TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeApiWidget : UUserWidget
			{
			}
			)AS");


    static const TCHAR* ControlSource = TEXT(R"AS(
int ApplyWidgetState(UWidget Widget, ESlateVisibility Visibility, bool Enabled)
{
    Widget.SetVisibility(Visibility);
    Widget.SetIsEnabled(Enabled);
    return int(Widget.GetVisibility()) * 10 + (Widget.GetIsEnabled() ? 1 : 0);
}
int ReadWidgetState(UWidget Widget)
{ return int(Widget.GetVisibility()) * 10 + (Widget.GetIsEnabled() ? 1 : 0); }
int ReadKeyboardFocus(UWidget Widget)
{ return Widget.HasKeyboardFocus() ? 1 : 0; }
)AS");
    struct FControlFixture
    {
        FWidgetStateRuntime Program;
        TStrongObjectPtr<UUserWidget> Widget;
        UButton* Button = nullptr;
        bool Load(FAutomationTestBase& Test)
        {
            if (!Program.LoadFixtureProgram(Test, ControlSource, ControlFixtureClassSource)) return false;
            Widget.Reset(CreateWidgetFixture(Test, Program, TEXT("NativeStateControl")));
            if (!Test.TestNotNull(TEXT("Native state fixture"), Widget.Get())) return false;
            Button = Widget->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("StateButton"));
            if (!Test.TestNotNull(TEXT("Real native state button"), Button)) return false;
            Widget->WidgetTree->RootWidget = Button;
            return true;
        }
    };
    bool Apply(FAutomationTestBase& Test, FWidgetStateRuntime& Program, UWidget* Widget, ESlateVisibility Visibility, bool Enabled)
    {
        static const TCHAR* Types[] = {TEXT("UWidget"), TEXT("ESlateVisibility"), TEXT("bool")};
        int32 Result = INDEX_NONE;
        return Execute(Test, Program, FindGlobal(Test, Program, TEXT("ApplyWidgetState"), MakeArrayView(Types)),
            [&](asIScriptContext& Context)
            {
                return Test.TestEqual(TEXT("Pass native widget"), Context.SetArgObject(0, Widget), int(asSUCCESS))
                    && Test.TestEqual(TEXT("Pass exact visibility enum"), Context.SetArgDWord(1, uint32(Visibility)), int(asSUCCESS))
                    && Test.TestEqual(TEXT("Pass enabled scalar"), Context.SetArgByte(2, Enabled ? 1 : 0), int(asSUCCESS));
            }, Result) && Test.TestEqual(TEXT("Script state round trip"), Result, int32(Visibility) * 10 + (Enabled ? 1 : 0));
    }
    bool Read(FAutomationTestBase& Test, FWidgetStateRuntime& Program, UWidget* Widget, ESlateVisibility Visibility, bool Enabled)
    {
        static const TCHAR* Types[] = {TEXT("UWidget")};
        int32 Result = INDEX_NONE;
        return Execute(Test, Program, FindGlobal(Test, Program, TEXT("ReadWidgetState"), MakeArrayView(Types)),
            [&](asIScriptContext& Context) { return Test.TestEqual(TEXT("Pass read widget"), Context.SetArgObject(0, Widget), int(asSUCCESS)); }, Result)
            && Test.TestEqual(TEXT("Independent script native state read"), Result, int32(Visibility) * 10 + (Enabled ? 1 : 0));
    }
    bool Focus(FAutomationTestBase& Test, FWidgetStateRuntime& Program, UWidget* Widget, bool Expected)
    {
        static const TCHAR* Types[] = {TEXT("UWidget")};
        int32 Result = INDEX_NONE;
        return Execute(Test, Program, FindGlobal(Test, Program, TEXT("ReadKeyboardFocus"), MakeArrayView(Types)),
            [&](asIScriptContext& Context) { return Test.TestEqual(TEXT("Pass focus widget"), Context.SetArgObject(0, Widget), int(asSUCCESS)); }, Result)
            && Test.TestEqual(TEXT("Native keyboard focus query"), Result, Expected ? 1 : 0);
    }

TEST_CLASS_WITH_FLAGS(WidgetStateControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(AllVisibilityValuesAndEnabledStateReachActualSlateButton)
    {
        FControlFixture Fixture;
        if (!Fixture.Load(*TestRunner)) return;
        const TSharedRef<SWidget> Slate = Fixture.Button->TakeWidget();
        TestRunner->TestTrue(TEXT("Real native SButton created"), Slate->GetType() == FName(TEXT("SButton")));
        static const ESlateVisibility Values[] = {ESlateVisibility::Visible, ESlateVisibility::Collapsed,
            ESlateVisibility::Hidden, ESlateVisibility::HitTestInvisible, ESlateVisibility::SelfHitTestInvisible};
        int32 Checks = 0;
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Values); ++Index)
        {
            const bool Enabled = (Index % 2) == 0;
            if (!Apply(*TestRunner, Fixture.Program, Fixture.Button, Values[Index], Enabled)) return;
            TestRunner->TestTrue(TEXT("Native UWidget keeps exact scripted visibility"), Fixture.Button->GetVisibility() == Values[Index]);
            TestRunner->TestTrue(TEXT("Actual SButton has converted visibility"), Slate->GetVisibility() == UWidget::ConvertSerializedVisibilityToRuntime(Values[Index]));
            TestRunner->TestEqual(TEXT("Native UWidget keeps scripted enabled state"), Fixture.Button->GetIsEnabled(), Enabled);
            TestRunner->TestEqual(TEXT("Actual SButton enabled attribute changed"), Slate->IsEnabled(), Enabled);
            if (!Read(*TestRunner, Fixture.Program, Fixture.Button, Values[Index], Enabled)) return;
            ++Checks;
        }
        TestRunner->TestEqual(TEXT("Every retained visibility enum value checked"), Checks, 5);
        if (!Focus(*TestRunner, Fixture.Program, Fixture.Button, false)) return;
        TestRunner->TestFalse(TEXT("Unattached native SButton has no keyboard focus"), Slate->HasKeyboardFocus());
        TestRunner->AddInfo(TEXT("Widget native state: visibilityValues=5 actualSButton=1 exactSlateVisibility=1 enabled=1,0,1,0,1 scriptReadback=1 focusFalse=1"));
    }

    TEST_METHOD(UncachedStateAndReleasedSlateResourcesSurviveRebuild)
    {
        FControlFixture Fixture;
        if (!Fixture.Load(*TestRunner)) return;
        TestRunner->TestFalse(TEXT("Native button starts without cached Slate"), Fixture.Button->GetCachedWidget().IsValid());
        if (!Apply(*TestRunner, Fixture.Program, Fixture.Button, ESlateVisibility::Collapsed, false)
            || !Read(*TestRunner, Fixture.Program, Fixture.Button, ESlateVisibility::Collapsed, false)
            || !Focus(*TestRunner, Fixture.Program, Fixture.Button, false)) return;
        TestRunner->TestFalse(TEXT("State calls do not create Slate resources"), Fixture.Button->GetCachedWidget().IsValid());
        TSharedPtr<SWidget> OriginalSlate = Fixture.Button->TakeWidget();
        TestRunner->TestTrue(TEXT("First build consumes stored native visibility"), OriginalSlate->GetVisibility() == EVisibility::Collapsed);
        TestRunner->TestFalse(TEXT("First build consumes stored disabled state"), OriginalSlate->IsEnabled());
        const TWeakPtr<SWidget> ReleasedSlate = OriginalSlate;
        Fixture.Button->ReleaseSlateResources(true);
        OriginalSlate.Reset();
        TestRunner->TestFalse(TEXT("Explicitly released Slate has no external owner"), ReleasedSlate.IsValid());
        TestRunner->TestFalse(TEXT("Release clears cached native widget"), Fixture.Button->GetCachedWidget().IsValid());
        if (!Apply(*TestRunner, Fixture.Program, Fixture.Button, ESlateVisibility::Hidden, true)
            || !Read(*TestRunner, Fixture.Program, Fixture.Button, ESlateVisibility::Hidden, true)) return;
        const TSharedRef<SWidget> Rebuilt = Fixture.Button->TakeWidget();
        TestRunner->TestTrue(TEXT("Resources rebuild as real SButton"), Rebuilt->GetType() == FName(TEXT("SButton")));
        TestRunner->TestTrue(TEXT("Rebuilt Slate consumes later visibility"), Rebuilt->GetVisibility() == EVisibility::Hidden);
        TestRunner->TestTrue(TEXT("Rebuilt Slate consumes later enabled state"), Rebuilt->IsEnabled());
        if (!Apply(*TestRunner, Fixture.Program, Fixture.Button, ESlateVisibility::Visible, false)) return;
        TestRunner->TestTrue(TEXT("Live rebuilt Slate responds to script"), Rebuilt->GetVisibility() == EVisibility::Visible);
        TestRunner->TestFalse(TEXT("Live rebuilt Slate enabled responds to script"), Rebuilt->IsEnabled());
        TestRunner->AddInfo(TEXT("Widget state resource lifecycle: uncached=1 noImplicitSlate=1 storedStateApplied=1 released=1 rebuilt=1 laterLiveUpdate=1 focusFalse=1"));
    }

    TEST_METHOD(TwoRuntimeWidgetsKeepStateAcrossGcAndOneRuntimeRetirement)
    {
        FControlFixture First;
        FControlFixture Second;
        if (!First.Load(*TestRunner) || !Second.Load(*TestRunner)) return;
        const TSharedRef<SWidget> A = First.Button->TakeWidget();
        const TSharedRef<SWidget> B = Second.Button->TakeWidget();
        TestRunner->TestTrue(TEXT("Independent runtimes own distinct native widgets and Slate resources"), First.Widget.Get() != Second.Widget.Get() && A != B);
        if (!Apply(*TestRunner, First.Program, First.Button, ESlateVisibility::Hidden, false)
            || !Apply(*TestRunner, Second.Program, Second.Button, ESlateVisibility::Visible, true)) return;
        const TWeakObjectPtr<UButton> WeakA(First.Button);
        const TWeakObjectPtr<UButton> WeakB(Second.Button);
        CollectGarbage(RF_NoFlags);
        TestRunner->TestTrue(TEXT("Native WidgetTree retains first control across GC"), WeakA.IsValid());
        TestRunner->TestTrue(TEXT("Native WidgetTree retains second control across GC"), WeakB.IsValid());
        if (!WeakA.IsValid() || !WeakB.IsValid()) return;
        if (!Read(*TestRunner, First.Program, WeakA.Get(), ESlateVisibility::Hidden, false)
            || !Read(*TestRunner, Second.Program, WeakB.Get(), ESlateVisibility::Visible, true)) return;
        First.Program.Runtime.Stop();
        TestRunner->TestNull(TEXT("Retired first Runtime releases SDK"), First.Program.Runtime.GetScriptEngine());
        TestRunner->TestTrue(TEXT("Retirement preserves first native Slate visibility"), A->GetVisibility() == EVisibility::Hidden);
        TestRunner->TestFalse(TEXT("Retirement preserves first disabled attribute"), A->IsEnabled());
        if (!Apply(*TestRunner, Second.Program, WeakB.Get(), ESlateVisibility::SelfHitTestInvisible, false)) return;
        TestRunner->TestTrue(TEXT("Surviving Runtime updates its exact Slate widget"), B->GetVisibility() == EVisibility::SelfHitTestInvisible);
        TestRunner->TestFalse(TEXT("Surviving Runtime changes its enabled attribute"), B->IsEnabled());
        TestRunner->TestTrue(TEXT("Surviving Runtime does not change retired native widget"), A->GetVisibility() == EVisibility::Hidden);
        if (!Focus(*TestRunner, Second.Program, WeakB.Get(), false)) return;
        TestRunner->AddInfo(TEXT("Widget state isolation: runtimes=2 nativeTrees=2 exactSlateWidgets=1 gc=1 retiredStatePreserved=1 survivorUpdates=1 crossMutation=0"));
    }

};
}
#endif
