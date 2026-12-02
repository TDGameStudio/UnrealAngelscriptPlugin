#include "CQTest.h"
#include "Components/VerticalBox.h"
#include "UObject/StrongObjectPtr.h"
#include "AngelscriptInclude.h"
#include "Core/AngelscriptEngine.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptWidgetTreeControlTests
{
    struct FWidgetTreeRuntime
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptRuntime Runtime;
        bool Load(FAutomationTestBase& Test, const FString& Source, const FString& Filename)
        {
            const FString Root = FPaths::ConvertRelativePathToFull(
                FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/restored-widget-tree") / Id);
            if (!Test.TestTrue(TEXT("Write retained widget tree source"),
                IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / Filename)))) return false;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASWidgetTree_") + Id;
            Runtime.Start(Request);
            return Test.TestTrue(*Runtime.GetDiagnostic(), Runtime.IsReady());
        }
    };
    struct FNativeAsserter
    {
        FAutomationTestBase& Test;
        explicit FNativeAsserter(FAutomationTestBase& InTest) : Test(InTest) {}
        template<typename T> bool IsNotNull(T* Value, const TCHAR* Message) { return Test.TestNotNull(Message, Value); }
        template<typename T> bool IsNull(T* Value, const TCHAR* Message) { return Test.TestNull(Message, Value); }
        template<typename T> bool IsNull(const TObjectPtr<T>& Value, const TCHAR* Message) { return Test.TestNull(Message, Value.Get()); }
        bool IsTrue(bool Value, const TCHAR* Message) { return Test.TestTrue(Message, Value); }
        bool IsFalse(bool Value, const TCHAR* Message) { return Test.TestFalse(Message, Value); }
        template<typename T> bool AreEqual(T Expected, T Actual, const TCHAR* Message) { return Test.TestEqual(Message, Actual, Expected); }
    };
    struct FExpectedGlobalInt { const TCHAR* FunctionDecl; const TCHAR* CaseLabel; int32 Expected; };
    asIScriptFunction* ResolveGlobal(FAutomationTestBase& Test, FWidgetTreeRuntime& Runtime, const TCHAR* Declaration)
    {
        FString Name(Declaration);
        if (!Name.RemoveFromStart(TEXT("int ")) || !Name.RemoveFromEnd(TEXT("()")))
        { Test.AddError(TEXT("Expected retained no-argument int declaration")); return nullptr; }
        asIScriptEngine* Engine = Runtime.Runtime.GetScriptEngine();
        if (!Test.TestNotNull(TEXT("Owned widget tree SDK"), Engine)) return nullptr;
        asIScriptFunction* Found = nullptr;
        for (asUINT ModuleIndex = 0; ModuleIndex < Engine->GetModuleCount(); ++ModuleIndex)
        {
            asIScriptModule* Module = Engine->GetModuleByIndex(ModuleIndex);
            if (!Module) continue;
            for (asUINT Index = 0; Index < Module->GetFunctionCount(); ++Index)
            {
                asIScriptFunction* Candidate = Module->GetFunctionByIndex(Index);
                if (!Candidate || Candidate->GetObjectType() || Candidate->GetParamCount() != 0
                    || Candidate->GetReturnTypeId() != asTYPEID_INT32
                    || FCStringAnsi::Strlen(Candidate->GetNamespace()) != 0
                    || !Name.Equals(UTF8_TO_TCHAR(Candidate->GetName()))) continue;
                if (Found) { Test.AddError(TEXT("Ambiguous exact widget tree export")); return nullptr; }
                Found = Candidate;
            }
        }
        Test.TestNotNull(TEXT("Exact retained widget tree export"), Found);
        return Found;
    }
    bool ExecuteGlobal(FAutomationTestBase& Test, FWidgetTreeRuntime& Runtime, const TCHAR* Declaration,
        int32& State, int32& Value, FString& Exception, int32& Line)
    {
        asIScriptFunction* Function = ResolveGlobal(Test, Runtime, Declaration);
        if (!Function) return false;
        asIScriptEngine* Engine = Runtime.Runtime.GetScriptEngine();
        FAngelscriptEngine* Owner = FAngelscriptEngine::TryGetByScriptEngine(Engine);
        if (!Test.TestNotNull(TEXT("Exact widget tree owner"), Owner)) return false;
        FAngelscriptEngineScope Scope(*Owner);
        asIScriptContext* Context = Engine->CreateContext();
        if (!Test.TestNotNull(TEXT("Owned widget tree Context"), Context)) return false;
        ON_SCOPE_EXIT { Context->Release(); };
        if (!Test.TestEqual(TEXT("Prepare retained widget tree function"), Context->Prepare(Function), int(asSUCCESS))) return false;
        State = Context->Execute();
        Value = static_cast<int32>(Context->GetReturnDWord());
        Exception = UTF8_TO_TCHAR(Context->GetExceptionString() ? Context->GetExceptionString() : "");
        Line = Context->GetExceptionLineNumber();
        return true;
    }
    bool ExpectGlobalInts(FAutomationTestBase& Test, FWidgetTreeRuntime&, FWidgetTreeRuntime& Module,
        TArrayView<const FExpectedGlobalInt> Cases)
    {
        bool Passed = true;
        for (const FExpectedGlobalInt& Case : Cases)
        {
            int32 State = asEXECUTION_UNINITIALIZED, Value = INDEX_NONE, Line = 0;
            FString Exception;
            bool Executed = ExecuteGlobal(Test, Module, Case.FunctionDecl, State, Value, Exception, Line);
            Passed = Executed && Passed;
            if (!Executed) continue;
            Passed = Test.TestEqual(*Exception, State, int32(asEXECUTION_FINISHED)) && Passed;
            Passed = Test.TestEqual(Case.CaseLabel, Value, Case.Expected) && Passed;
            Test.AddInfo(FString::Printf(TEXT("Retained widget tree [%s] State=%d Result=%d Expected=%d"),
                Case.FunctionDecl, State, Value, Case.Expected));
        }
        return Passed;
    }
    bool ExecuteFunctionExpectingScriptException(FAutomationTestBase& Test, FWidgetTreeRuntime&,
        FWidgetTreeRuntime& Module, const TCHAR* FunctionDecl, const TCHAR* CaseLabel, const FString& ExpectedExceptionContains)
    {
        int32 State = asEXECUTION_UNINITIALIZED, Value = INDEX_NONE, Line = 0;
        FString Exception;
        if (!ExecuteGlobal(Test, Module, FunctionDecl, State, Value, Exception, Line)) return false;
        bool Passed = Test.TestEqual(CaseLabel, State, int32(asEXECUTION_EXCEPTION));
        Passed = Test.TestFalse(TEXT("Retained exception text is nonempty"), Exception.IsEmpty()) && Passed;
        Passed = Test.TestTrue(*Exception, Exception.Contains(ExpectedExceptionContains)) && Passed;
        Passed = Test.TestTrue(TEXT("Retained exception has a positive source line"), Line > 0) && Passed;
        Test.AddInfo(FString::Printf(TEXT("Retained widget tree exception [%s] State=%d Line=%d Exception=%s"),
            FunctionDecl, State, Line, *Exception));
        return Passed;
    }

TEST_CLASS_WITH_FLAGS(WidgetTreeControls, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    struct FTreeObject
    {
        TStrongObjectPtr<UUserWidget> Widget;
        UWidgetTree* Tree = nullptr;
        explicit FTreeObject(UClass* Class, bool HasTree = true)
            : Widget(NewObject<UUserWidget>(GetTransientPackage(), Class))
        {
            if (HasTree)
            {
                Tree = NewObject<UWidgetTree>(Widget.Get(), TEXT("WidgetTree"));
                Widget->WidgetTree = Tree;
            }
        }
        FString Path() const { return Widget->GetPathName().ReplaceCharWithEscapedChar(); }
    };
    static constexpr const TCHAR* WidgetSource = TEXT("UCLASS()\nclass UTreeControlWidget : UUserWidget {}\n");
    UClass* LoadWidget(FWidgetTreeRuntime& Runtime)
    {
        if (!Runtime.Load(*TestRunner, WidgetSource, TEXT("TreeControlWidget.as"))) return nullptr;
        UClass* Class = Runtime.Runtime.FindScriptClass(TEXT("UTreeControlWidget"));
        TestRunner->TestNotNull(TEXT("Native tree control AS class"), Class);
        return Class;
    }
    bool RunInt(FWidgetTreeRuntime& Runtime, const TCHAR* Declaration, int32 Expected)
    {
        int32 State = asEXECUTION_UNINITIALIZED, Value = INDEX_NONE, Line = 0;
        FString Exception;
        if (!ExecuteGlobal(*TestRunner, Runtime, Declaration, State, Value, Exception, Line)) return false;
        return TestRunner->TestEqual(*Exception, State, int32(asEXECUTION_FINISHED))
            && TestRunner->TestEqual(Declaration, Value, Expected);
    }
public:
    TEST_METHOD(ArrayAppendMatchesNativeTraversalAndKeepsTreesIndependent)
    {
        FWidgetTreeRuntime ClassRuntime;
        UClass* Class = LoadWidget(ClassRuntime);
        if (!Class) return;
        FTreeObject First(Class), Second(Class);
        UVerticalBox* Root = First.Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PanelRoot"));
        UTextBlock* Child = First.Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ChildText"));
        Root->AddChild(Child);
        First.Tree->RootWidget = Root;
        UTextBlock* OtherRoot = Second.Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("OtherRoot"));
        Second.Tree->RootWidget = OtherRoot;
        FString Source = TEXT(R"AS(
int VerifyAppend()
{
    UUserWidget First = Cast<UUserWidget>(FindObject("__FIRST__"));
    UUserWidget Second = Cast<UUserWidget>(FindObject("__SECOND__"));
    TArray<UWidget> Widgets;
    Widgets.Add(Second.GetRootWidget());
    First.GetAllWidgets(Widgets);
    if (Widgets.Num() != 3) return 1;
    if (Widgets[0] != Second.GetRootWidget()) return 2;
    if (Widgets[1] != First.GetRootWidget()) return 3;
    if (Widgets[2] == nullptr || Widgets[2] == Widgets[1]) return 4;
    First.GetAllWidgets(Widgets);
    if (Widgets.Num() != 5 || Widgets[3] != Widgets[1] || Widgets[4] != Widgets[2]) return 5;
    if (!First.RemoveWidget(Widgets[2])) return 6;
    TArray<UWidget> After;
    First.GetAllWidgets(After);
    if (After.Num() != 1 || After[0] != First.GetRootWidget()) return 7;
    if (Second.GetRootWidget() != Widgets[0]) return 8;
    return 0;
}
)AS");
        Source.ReplaceInline(TEXT("__FIRST__"), *First.Path());
        Source.ReplaceInline(TEXT("__SECOND__"), *Second.Path());
        FWidgetTreeRuntime Calls;
        if (!Calls.Load(*TestRunner, Source, TEXT("TreeAppend.as"))) return;
        ASSERT_THAT(IsTrue(RunInt(Calls, TEXT("int VerifyAppend()"), 0)));
        TestRunner->TestTrue(TEXT("First native root retained"), First.Widget->GetRootWidget() == Root);
        TestRunner->TestEqual(TEXT("Child removed from native panel"), Root->GetChildrenCount(), 0);
        TestRunner->TestNull(TEXT("Removed child native parent cleared"), Child->GetParent());
        TestRunner->TestTrue(TEXT("Second tree native root untouched"), Second.Widget->GetRootWidget() == OtherRoot);
        TArray<UWidget*> Native;
        First.Tree->GetAllWidgets(Native);
        TestRunner->TestEqual(TEXT("Native traversal after script removal"), Native.Num(), 1);
        TestRunner->TestTrue(TEXT("Native traversal retains exact root"), Native.Num() == 1 && Native[0] == Root);
        TestRunner->AddInfo(TEXT("Widget tree append control: seeded=1 first=3 second=5 childRemoved=1 treesIndependent=1"));
    }

    TEST_METHOD(MissingTreeAndInvalidClassPreserveNativeState)
    {
        FWidgetTreeRuntime ClassRuntime;
        UClass* Class = LoadWidget(ClassRuntime);
        if (!Class) return;
        FTreeObject WithTree(Class), MissingTree(Class, false);
        UTextBlock* Root = WithTree.Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StableRoot"));
        WithTree.Tree->RootWidget = Root;
        FString Source = TEXT(R"AS(
int VerifyMissing()
{
    UUserWidget WithTree = Cast<UUserWidget>(FindObject("__WITH__"));
    UUserWidget Missing = Cast<UUserWidget>(FindObject("__MISSING__"));
    UWidget Root = WithTree.GetRootWidget();
    TArray<UWidget> Widgets;
    Widgets.Add(Root);
    Missing.GetAllWidgets(Widgets);
    if (Widgets.Num() != 1 || Widgets[0] != Root) return 1;
    Missing.SetRootWidget(Root);
    if (Missing.GetRootWidget() != nullptr) return 2;
    if (Missing.RemoveWidget(Root)) return 3;
    UWidget Absent = Missing.ConstructWidget(UTextBlock::StaticClass(), n"Absent");
    if (Absent != nullptr) return 4;
    return WithTree.GetRootWidget() == Root ? 0 : 5;
}
int InvalidClass()
{
    UUserWidget Widget = Cast<UUserWidget>(FindObject("__WITH__"));
    UClass InvalidWidgetClass = AActor::StaticClass();
    Widget.ConstructWidget(InvalidWidgetClass, n"Invalid");
    return 1;
}
int RootStillPresent()
{
    UUserWidget Widget = Cast<UUserWidget>(FindObject("__WITH__"));
    return Widget.GetRootWidget() != nullptr ? 1 : 0;
}
)AS");
        Source.ReplaceInline(TEXT("__WITH__"), *WithTree.Path());
        Source.ReplaceInline(TEXT("__MISSING__"), *MissingTree.Path());
        FWidgetTreeRuntime Calls;
        if (!Calls.Load(*TestRunner, Source, TEXT("TreeMissing.as"))) return;
        ASSERT_THAT(IsTrue(RunInt(Calls, TEXT("int VerifyMissing()"), 0)));
        ASSERT_THAT(IsTrue(ExecuteFunctionExpectingScriptException(*TestRunner, Calls, Calls,
            TEXT("int InvalidClass()"), TEXT("Invalid widget class raises before native mutation"),
            TEXT("Class set to TSubclassOf<> was not a child of templated class."))));
        ASSERT_THAT(IsTrue(RunInt(Calls, TEXT("int RootStillPresent()"), 1)));
        TestRunner->TestNull(TEXT("Missing native tree stays absent"), MissingTree.Widget->WidgetTree.Get());
        TestRunner->TestTrue(TEXT("Valid native tree root preserved after exception"), WithTree.Widget->GetRootWidget() == Root);
        TestRunner->TestNull(TEXT("Stable root remains parentless"), Root->GetParent());
        TestRunner->AddInfo(TEXT("Widget tree missing control: outputPreserved=1 missingTree=1 invalidClassException=1 nextCall=1"));
    }

    TEST_METHOD(FindObjectOverloadsAndRuntimeRetirementKeepNativeTreeUsable)
    {
        FWidgetTreeRuntime ClassRuntime;
        UClass* Class = LoadWidget(ClassRuntime);
        if (!Class) return;
        FTreeObject Native(Class);
        UTextBlock* Root = Native.Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LookupRoot"));
        Native.Tree->RootWidget = Root;
        FString Source = TEXT(R"AS(
int VerifyLookup()
{
    UUserWidget Widget = Cast<UUserWidget>(FindObject("__PATH__"));
    if (Widget == nullptr) return 1;
    if (FindObject(Widget, "WidgetTree") == nullptr) return 2;
    if (FindObject(Widget, "DoesNotExist") != nullptr) return 3;
    if (Widget.GetRootWidget().GetName() != n"LookupRoot") return 4;
    return 0;
}
int RemoveRoot()
{
    UUserWidget Widget = Cast<UUserWidget>(FindObject("__PATH__"));
    return Widget.RemoveWidget(Widget.GetRootWidget()) ? 1 : 0;
}
)AS");
        Source.ReplaceInline(TEXT("__PATH__"), *Native.Path());
        FWidgetTreeRuntime First, Second;
        if (!First.Load(*TestRunner, Source, TEXT("TreeLookupFirst.as"))
            || !Second.Load(*TestRunner, Source, TEXT("TreeLookupSecond.as"))) return;
        ASSERT_THAT(IsTrue(RunInt(First, TEXT("int VerifyLookup()"), 0)));
        ASSERT_THAT(IsTrue(RunInt(Second, TEXT("int VerifyLookup()"), 0)));
        First.Runtime.Stop();
        TestRunner->TestNull(TEXT("Stopped first Runtime detaches SDK"), First.Runtime.GetScriptEngine());
        ASSERT_THAT(IsTrue(RunInt(Second, TEXT("int VerifyLookup()"), 0)));
        ASSERT_THAT(IsTrue(RunInt(Second, TEXT("int RemoveRoot()"), 1)));
        TestRunner->TestNull(TEXT("Second Runtime mutates exact surviving native tree"), Native.Widget->GetRootWidget());
        TestRunner->TestTrue(TEXT("Removed native widget keeps its tree outer"), Root->GetOuter() == Native.Tree);
        TestRunner->AddInfo(TEXT("Widget tree lookup control: pathAndOuter=1 twoRuntimes=1 oneStopped=1 survivorMutation=1"));
    }

};
}
#endif
