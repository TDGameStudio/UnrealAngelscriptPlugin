#include "CQTest.h"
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
namespace AngelscriptWidgetTreeTests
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

TEST_CLASS_WITH_FLAGS(WidgetTree, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	static constexpr TCHAR FixtureModuleName[] = TEXT("ASUserWidget_Fixture");
	static constexpr TCHAR FixtureWidgetName[] = TEXT("BindingUserWidget");
	static constexpr TCHAR MissingTreeWidgetName[] = TEXT("BindingUserWidgetMissingTree");
	static constexpr TCHAR RuntimeRootWidgetName[] = TEXT("RuntimeText");
	static constexpr TCHAR RuntimeWidgetClassName[] = TEXT("UBindingUserWidgetCompat");
	static constexpr TCHAR DetachedTextBlockName[] = TEXT("DetachedTextBlock");


	struct FUserWidgetFixture
	{
		UUserWidget* Widget = nullptr;
		UWidgetTree* WidgetTree = nullptr;
		FString WidgetPath;
	};

	struct FScopedRootedObject
	{
		explicit FScopedRootedObject(UObject* InObject)
			: Object(InObject)
		{
			if (Object != nullptr)
			{
				Object->AddToRoot();
			}
		}

		~FScopedRootedObject()
		{
			if (Object != nullptr)
			{
				if (Object->IsRooted())
				{
					Object->RemoveFromRoot();
				}
				Object->MarkAsGarbage();
			}
		}

		FScopedRootedObject(const FScopedRootedObject&) = delete;
		FScopedRootedObject& operator=(const FScopedRootedObject&) = delete;

	private:
		UObject* Object = nullptr;
	};

	FString EscapeScriptString(const FString& Value)
	{
		return Value.ReplaceCharWithEscapedChar();
	}

	void ReplaceToken(FString& Source, const TCHAR* Token, const FString& Replacement)
	{
		Source.ReplaceInline(Token, *Replacement, ESearchCase::CaseSensitive);
	}

	UClass* CreateFixtureWidgetClass(FAutomationTestBase& Test, FWidgetTreeRuntime& Engine)
	{
		const FString FixtureSourceTemplate = TEXT(R"AS(
			UCLASS()
			class $RUNTIME_WIDGET_CLASS$ : UUserWidget
			{
			}
			)AS");
		FString FixtureSource = FixtureSourceTemplate;
		FixtureSource.ReplaceInline(TEXT("$RUNTIME_WIDGET_CLASS$"), RuntimeWidgetClassName, ESearchCase::CaseSensitive);

		const bool bCompiled = Engine.Load(Test, FixtureSource, FString(FixtureModuleName) + TEXT(".as"));
		FNativeAsserter LocalAssert(Test);
		if (!LocalAssert.IsTrue(bCompiled, TEXT("UserWidget fixture class should compile")))
		{
			return nullptr;
		}

		UClass* WidgetClass = Engine.Runtime.FindScriptClass(RuntimeWidgetClassName);
		if (!LocalAssert.IsNotNull(WidgetClass, TEXT("UserWidget fixture class should be published")))
		{
			return nullptr;
		}
		return WidgetClass;
	}

	FUserWidgetFixture CreateWidgetFixture(FAutomationTestBase& Test, UClass* WidgetClass, const TCHAR* WidgetName, bool bCreateTree)
	{
		FUserWidgetFixture Fixture;
		Fixture.Widget = NewObject<UUserWidget>(GetTransientPackage(), WidgetClass,
            MakeUniqueObjectName(GetTransientPackage(), UUserWidget::StaticClass(), FName(WidgetName)), RF_Transient);
		FNativeAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(Fixture.Widget, TEXT("UserWidget fixture should be created")))
		{
			return Fixture;
		}

		Fixture.WidgetPath = Fixture.Widget->GetPathName();
		if (!bCreateTree)
		{
			return Fixture;
		}

		Fixture.WidgetTree = NewObject<UWidgetTree>(Fixture.Widget, UWidgetTree::StaticClass(), TEXT("WidgetTree"), RF_Transient);
		if (!LocalAssert.IsNotNull(Fixture.WidgetTree, TEXT("UserWidget fixture should create a WidgetTree")))
		{
			return Fixture;
		}

		Fixture.Widget->WidgetTree = Fixture.WidgetTree;
		return Fixture;
	}

	int32 CountWidgets(const FUserWidgetFixture& Fixture, bool& bContainsRuntimeRoot)
	{
		bContainsRuntimeRoot = false;
		if (Fixture.WidgetTree == nullptr)
		{
			return 0;
		}

		TArray<UWidget*> Widgets;
		Fixture.WidgetTree->GetAllWidgets(Widgets);
		for (UWidget* Widget : Widgets)
		{
			bContainsRuntimeRoot |= Widget != nullptr && Widget->GetFName() == FName(RuntimeRootWidgetName);
		}
		return Widgets.Num();
	}

	bool VerifyEmptyTreeState(FAutomationTestBase& Test, const FUserWidgetFixture& Fixture, const TCHAR* Context)
	{
		bool bContainsRuntimeRoot = false;
		const int32 WidgetCount = CountWidgets(Fixture, bContainsRuntimeRoot);
		FNativeAsserter LocalAssert(Test);
		bool bPassed = true;
		bPassed &= LocalAssert.IsNull(Fixture.Widget ? Fixture.Widget->GetRootWidget() : nullptr, *FString::Printf(TEXT("%s should have no root widget"), Context));
		bPassed &= LocalAssert.IsNull(Fixture.WidgetTree ? Fixture.WidgetTree->RootWidget : nullptr, *FString::Printf(TEXT("%s should have no WidgetTree root"), Context));
		bPassed &= LocalAssert.AreEqual(0, WidgetCount, *FString::Printf(TEXT("%s should have no tree widgets"), Context));
		bPassed &= LocalAssert.IsFalse(bContainsRuntimeRoot, *FString::Printf(TEXT("%s should not contain the runtime root name"), Context));
		return bPassed;
	}

	FString BuildBasicScript(const FUserWidgetFixture& Fixture)
	{
		FString BasicWidgetSource = TEXT(R"AS(
			UUserWidget GetFixture()
			{
				return Cast<UUserWidget>(FindObject("__WIDGET_PATH__"));
			}

			UWidget MakeRoot(UUserWidget Widget)
			{
				return Widget.ConstructWidget(UTextBlock::StaticClass(), n"__ROOT_NAME__");
			}

			int FixtureResolves()
			{
				return GetFixture() != nullptr ? 1 : 0;
			}

			int InitialRootIsNull()
			{
				UUserWidget Widget = GetFixture();
				return Widget != nullptr && Widget.GetRootWidget() == nullptr ? 1 : 0;
			}

			int ConstructTextBlockSucceeds()
			{
				UUserWidget Widget = GetFixture();
				UWidget Root = MakeRoot(Widget);
				if (Root == nullptr)
				{
					return 0;
				}

				Widget.SetRootWidget(Root);
				Widget.RemoveWidget(Root);
				return 1;
			}

			int ConstructedWidgetCastsToTextBlock()
			{
				UUserWidget Widget = GetFixture();
				UWidget Root = MakeRoot(Widget);
				bool bOk = Cast<UTextBlock>(Root) != nullptr;
				Widget.SetRootWidget(Root);
				Widget.RemoveWidget(Root);
				return bOk ? 1 : 0;
			}

			int ConstructedWidgetKeepsName()
			{
				UUserWidget Widget = GetFixture();
				UWidget Root = MakeRoot(Widget);
				bool bOk = Root != nullptr && Root.GetName() == n"__ROOT_NAME__";
				Widget.SetRootWidget(Root);
				Widget.RemoveWidget(Root);
				return bOk ? 1 : 0;
			}

			int SetRootRoundTrips()
			{
				UUserWidget Widget = GetFixture();
				UWidget Root = MakeRoot(Widget);
				Widget.SetRootWidget(Root);
				bool bOk = Widget.GetRootWidget() == Root;
				Widget.RemoveWidget(Root);
				return bOk ? 1 : 0;
			}

			int GetAllWidgetsCountAfterSet()
			{
				UUserWidget Widget = GetFixture();
				UWidget Root = MakeRoot(Widget);
				Widget.SetRootWidget(Root);
				TArray<UWidget> Widgets;
				Widget.GetAllWidgets(Widgets);
				bool bOk = Widgets.Num() == 1;
				Widget.RemoveWidget(Root);
				return bOk ? 1 : 0;
			}

			int GetAllWidgetsIdentityAfterSet()
			{
				UUserWidget Widget = GetFixture();
				UWidget Root = MakeRoot(Widget);
				Widget.SetRootWidget(Root);
				TArray<UWidget> Widgets;
				Widget.GetAllWidgets(Widgets);
				bool bOk = Widgets.Num() == 1 && Widgets[0] == Root;
				Widget.RemoveWidget(Root);
				return bOk ? 1 : 0;
			}

			int RemoveRootReturnsTrue()
			{
				UUserWidget Widget = GetFixture();
				UWidget Root = MakeRoot(Widget);
				Widget.SetRootWidget(Root);
				return Widget.RemoveWidget(Root) ? 1 : 0;
			}

			int RootClearsAfterRemove()
			{
				UUserWidget Widget = GetFixture();
				UWidget Root = MakeRoot(Widget);
				Widget.SetRootWidget(Root);
				Widget.RemoveWidget(Root);
				return Widget.GetRootWidget() == nullptr ? 1 : 0;
			}

			int WidgetsClearAfterRemove()
			{
				UUserWidget Widget = GetFixture();
				UWidget Root = MakeRoot(Widget);
				Widget.SetRootWidget(Root);
				Widget.RemoveWidget(Root);
				TArray<UWidget> Widgets;
				Widget.GetAllWidgets(Widgets);
				return Widgets.Num() == 0 ? 1 : 0;
			}
			)AS");
		ReplaceToken(BasicWidgetSource, TEXT("__WIDGET_PATH__"), EscapeScriptString(Fixture.WidgetPath));
		ReplaceToken(BasicWidgetSource, TEXT("__ROOT_NAME__"), FString(RuntimeRootWidgetName));
		return BasicWidgetSource;
	}

	FString BuildErrorScript(const FUserWidgetFixture& WithTree, const FUserWidgetFixture& WithoutTree, const UTextBlock& DetachedTextBlock)
	{
		FString ErrorWidgetSource = TEXT(R"AS(
			UUserWidget WithTreeWidget()
			{
				return Cast<UUserWidget>(FindObject("__WITH_TREE_PATH__"));
			}

			UUserWidget WithoutTreeWidget()
			{
				return Cast<UUserWidget>(FindObject("__WITHOUT_TREE_PATH__"));
			}

			UTextBlock DetachedTextBlock()
			{
				return Cast<UTextBlock>(FindObject("__TEXT_BLOCK_PATH__"));
			}

			int FixturesResolve()
			{
				return WithTreeWidget() != nullptr && WithoutTreeWidget() != nullptr && DetachedTextBlock() != nullptr ? 1 : 0;
			}

			int WithTreeRootStartsNull()
			{
				UUserWidget Widget = WithTreeWidget();
				return Widget != nullptr && Widget.GetRootWidget() == nullptr ? 1 : 0;
			}

			int InvalidClassConstructRejectsNonWidgetClass()
			{
				UUserWidget Widget = WithTreeWidget();
				UClass InvalidWidgetClass = AActor::StaticClass();
				UWidget InvalidWidget = Widget.ConstructWidget(InvalidWidgetClass, n"BadWidget");
				return InvalidWidget == nullptr && Widget.GetRootWidget() == nullptr ? 1 : 0;
			}

			int MissingTreeSetRootNoops()
			{
				UUserWidget Widget = WithoutTreeWidget();
				UTextBlock TextBlock = DetachedTextBlock();
				Widget.SetRootWidget(TextBlock);
				return Widget.GetRootWidget() == nullptr ? 1 : 0;
			}

			int MissingTreeRemoveReturnsFalse()
			{
				UUserWidget Widget = WithoutTreeWidget();
				return Widget.RemoveWidget(DetachedTextBlock()) ? 0 : 1;
			}
			)AS");
		ReplaceToken(ErrorWidgetSource, TEXT("__WITH_TREE_PATH__"), EscapeScriptString(WithTree.WidgetPath));
		ReplaceToken(ErrorWidgetSource, TEXT("__WITHOUT_TREE_PATH__"), EscapeScriptString(WithoutTree.WidgetPath));
		ReplaceToken(ErrorWidgetSource, TEXT("__TEXT_BLOCK_PATH__"), EscapeScriptString(DetachedTextBlock.GetPathName()));
		return ErrorWidgetSource;
	}

	bool VerifyWidgetTreeBasic(FAutomationTestBase& Test, FWidgetTreeRuntime& Engine)
	{
		UClass* WidgetClass = CreateFixtureWidgetClass(Test, Engine);
		if (WidgetClass == nullptr)
		{
			return false;
		}

		FUserWidgetFixture Fixture = CreateWidgetFixture(Test, WidgetClass, FixtureWidgetName, true);
		if (Fixture.Widget == nullptr || Fixture.WidgetTree == nullptr)
		{
			return false;
		}
		FScopedRootedObject FixtureRoot(Fixture.Widget);

		bool bPassed = VerifyEmptyTreeState(Test, Fixture, TEXT("UserWidgetTreeCompat native baseline"));
		FWidgetTreeRuntime ModuleScope;
        if (!ModuleScope.Load(Test, BuildBasicScript(Fixture), TEXT("ASUserWidget_Basic.as")))
		{
			return false;
		}

		FWidgetTreeRuntime& Module = ModuleScope;
		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int FixtureResolves()"), TEXT("FindObject should resolve transient UUserWidget fixture"), 1 },
			{ TEXT("int InitialRootIsNull()"), TEXT("Initial root widget should be null"), 1 },
			{ TEXT("int ConstructTextBlockSucceeds()"), TEXT("ConstructWidget should create a UTextBlock widget"), 1 },
			{ TEXT("int ConstructedWidgetCastsToTextBlock()"), TEXT("Constructed widget should cast to UTextBlock"), 1 },
			{ TEXT("int ConstructedWidgetKeepsName()"), TEXT("Constructed widget should keep requested FName"), 1 },
			{ TEXT("int SetRootRoundTrips()"), TEXT("SetRootWidget should round-trip through GetRootWidget"), 1 },
			{ TEXT("int GetAllWidgetsCountAfterSet()"), TEXT("GetAllWidgets should report one widget after root set"), 1 },
			{ TEXT("int GetAllWidgetsIdentityAfterSet()"), TEXT("GetAllWidgets should return the root widget identity"), 1 },
			{ TEXT("int RemoveRootReturnsTrue()"), TEXT("RemoveWidget should remove the root widget"), 1 },
			{ TEXT("int RootClearsAfterRemove()"), TEXT("GetRootWidget should be null after removal"), 1 },
			{ TEXT("int WidgetsClearAfterRemove()"), TEXT("GetAllWidgets should be empty after removal"), 1 },
		};
		bPassed &= ExpectGlobalInts(Test, Engine, Module,  Cases);
		bPassed &= VerifyEmptyTreeState(Test, Fixture, TEXT("UserWidgetTreeCompat native postcondition"));
		return bPassed;
	}

	bool VerifyWidgetTreeErrorPaths(FAutomationTestBase& Test, FWidgetTreeRuntime& Engine)
	{
		UClass* WidgetClass = CreateFixtureWidgetClass(Test, Engine);
		if (WidgetClass == nullptr)
		{
			return false;
		}

		FUserWidgetFixture WithTree = CreateWidgetFixture(Test, WidgetClass, FixtureWidgetName, true);
		FUserWidgetFixture WithoutTree = CreateWidgetFixture(Test, WidgetClass, MissingTreeWidgetName, false);
		UTextBlock* DetachedTextBlock = NewObject<UTextBlock>(GetTransientPackage(), UTextBlock::StaticClass(), DetachedTextBlockName, RF_Transient);
		if (WithTree.Widget == nullptr || WithTree.WidgetTree == nullptr || WithoutTree.Widget == nullptr || DetachedTextBlock == nullptr)
		{
			return false;
		}
		FScopedRootedObject WithTreeRoot(WithTree.Widget);
		FScopedRootedObject WithoutTreeRoot(WithoutTree.Widget);
		FScopedRootedObject DetachedRoot(DetachedTextBlock);

		bool bPassed = true;
		FNativeAsserter LocalAssert(Test);
		bPassed &= LocalAssert.IsFalse(WithTree.WidgetPath.IsEmpty(), TEXT("UserWidgetTreeErrorPaths tree-backed fixture path should be non-empty"));
		bPassed &= LocalAssert.IsFalse(WithoutTree.WidgetPath.IsEmpty(), TEXT("UserWidgetTreeErrorPaths missing-tree fixture path should be non-empty"));
		bPassed &= LocalAssert.IsNull(WithoutTree.Widget->WidgetTree, TEXT("UserWidgetTreeErrorPaths missing-tree fixture should start without WidgetTree"));
		bPassed &= LocalAssert.IsNull(WithoutTree.Widget->GetRootWidget(), TEXT("UserWidgetTreeErrorPaths missing-tree fixture should start without root"));
		bPassed &= LocalAssert.IsNull(DetachedTextBlock->GetParent(), TEXT("UserWidgetTreeErrorPaths detached text block should start parentless"));

		const FString InvalidClassDiagnostic(TEXT("Class set to TSubclassOf<> was not a child of templated class."));

		FWidgetTreeRuntime ModuleScope;
        if (!ModuleScope.Load(Test, BuildErrorScript(WithTree, WithoutTree, *DetachedTextBlock), TEXT("ASUserWidget_Error.as")))
		{
			return false;
		}

		FWidgetTreeRuntime& Module = ModuleScope;
		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int FixturesResolve()"), TEXT("Script should resolve tree, missing-tree and detached fixtures"), 1 },
			{ TEXT("int WithTreeRootStartsNull()"), TEXT("Tree-backed fixture root should start null"), 1 },
			{ TEXT("int MissingTreeSetRootNoops()"), TEXT("SetRootWidget without WidgetTree should be a no-op"), 1 },
			{ TEXT("int MissingTreeRemoveReturnsFalse()"), TEXT("RemoveWidget without WidgetTree should return false"), 1 },
		};
		bPassed &= ExpectGlobalInts(Test, Engine, Module,  Cases);
		bPassed &= ExecuteFunctionExpectingScriptException(
			Test,
			Engine,
			Module,
			TEXT("int InvalidClassConstructRejectsNonWidgetClass()"),
			TEXT("Invalid widget class should reject non-widget TSubclassOf input"),
			InvalidClassDiagnostic);
		bPassed &= VerifyEmptyTreeState(Test, WithTree, TEXT("UserWidgetTreeErrorPaths tree-backed postcondition"));
		bPassed &= LocalAssert.IsNull(WithoutTree.Widget->WidgetTree, TEXT("UserWidgetTreeErrorPaths missing-tree fixture should keep WidgetTree null"));
		bPassed &= LocalAssert.IsNull(WithoutTree.Widget->GetRootWidget(), TEXT("UserWidgetTreeErrorPaths missing-tree fixture should keep root null"));
		bPassed &= LocalAssert.IsNull(DetachedTextBlock->GetParent(), TEXT("UserWidgetTreeErrorPaths detached text block should remain parentless"));
		return bPassed;
	}

public:
    TEST_METHOD(UserWidgetTreeBasic)
    {
        FWidgetTreeRuntime Engine;
        ASSERT_THAT(IsTrue(
            VerifyWidgetTreeBasic(*TestRunner, Engine),
            TEXT("VerifyWidgetTreeBasic should pass")));
    }
    TEST_METHOD(UserWidgetTreeErrorPaths)
    {
        FWidgetTreeRuntime Engine;
        ASSERT_THAT(IsTrue(
            VerifyWidgetTreeErrorPaths(*TestRunner, Engine),
            TEXT("VerifyWidgetTreeErrorPaths should pass")));
    }
};
}
#endif
