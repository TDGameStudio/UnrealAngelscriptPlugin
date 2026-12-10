#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Guid.h"
#include "Misc/OutputDeviceNull.h"
#include "Misc/ScopeExit.h"
#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeConsoleBindingsCoverageTests_ConsoleBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        FString GetModuleName() const { return Module?FString(UTF8_TO_TCHAR(Module->GetName())):FString(); }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }

    static bool ExpectGlobalReturnFloat(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration,const TCHAR* Label,float Expected,float Tolerance=0.01f)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test,Module,Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label,FMath::IsNearlyEqual(
            Invoke.CallAndReturn<double>(double(Expected)+double(Tolerance)+1.0),double(Expected),double(Tolerance)));
    }
	static constexpr TCHAR ConsoleObjectPrefix[] = TEXT("as.test.console");


	struct FConsoleManagerScope
	{
		FConsoleManagerScope(FAutomationTestBase& InTest, const TCHAR* InSectionName)
			: Test(InTest)
			, SectionName(InSectionName)
		{
		}

		~FConsoleManagerScope()
		{
			Cleanup();
		}

		FConsoleManagerScope(const FConsoleManagerScope&) = delete;
		FConsoleManagerScope& operator=(const FConsoleManagerScope&) = delete;

		FString MakeName(const TCHAR* Kind)
		{
			FString Name = FString::Printf(
				TEXT("%s.%s.%s.%s"),
				ConsoleObjectPrefix,
				*SectionName,
				Kind,
				*FGuid::NewGuid().ToString(EGuidFormats::Digits));
			TrackName(Name);
			return Name;
		}

		void TrackName(const FString& Name)
		{
			RegisteredNames.AddUnique(Name);
		}

		IConsoleVariable* RegisterIntVariable(const FString& Name, int32 Value, const TCHAR* Help, EConsoleVariableFlags Flags = ECVF_Default)
		{
			TrackName(Name);
			return IConsoleManager::Get().RegisterConsoleVariable(*Name, Value, Help, Flags);
		}

		IConsoleVariable* RegisterStringVariable(const FString& Name, const TCHAR* Value, const TCHAR* Help)
		{
			TrackName(Name);
			return IConsoleManager::Get().RegisterConsoleVariable(*Name, Value, Help);
		}

		IConsoleCommand* FindCommand(const FString& Name) const
		{
			return static_cast<IConsoleCommand*>(IConsoleManager::Get().FindConsoleObject(*Name));
		}

		bool VerifyCommandExists(const FString& Name, const TCHAR* ContextLabel) const
		{
			FNoDiscardAsserter LocalAssert(Test);
			return LocalAssert.IsNotNull(
				FindCommand(Name),
				*FString::Printf(TEXT("%s should register the console command"), ContextLabel));
		}

		bool VerifyCommandMissing(const FString& Name, const TCHAR* ContextLabel) const
		{
			FNoDiscardAsserter LocalAssert(Test);
			return LocalAssert.IsNull(
				FindCommand(Name),
				*FString::Printf(TEXT("%s should not leave a registered console command"), ContextLabel));
		}

		bool ExecuteCommand(const FString& Name, const TArray<FString>& Args, const TCHAR* ContextLabel) const
		{
			IConsoleCommand* Command = FindCommand(Name);
			FNoDiscardAsserter LocalAssert(Test);
			if (!LocalAssert.IsNotNull(
					Command,
					*FString::Printf(TEXT("%s should find the registered command before execution"), ContextLabel)))
			{
				return false;
			}

			FOutputDeviceNull OutputDevice;
			return LocalAssert.IsTrue(
				Command->Execute(Args, nullptr, OutputDevice),
				*FString::Printf(TEXT("%s should execute the registered delegate"), ContextLabel));
		}

		bool VerifyInt(const FString& Name, int32 ExpectedValue, const TCHAR* ContextLabel) const
		{
			IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name);
			FNoDiscardAsserter LocalAssert(Test);
			if (!LocalAssert.IsNotNull(
					Variable,
					*FString::Printf(TEXT("%s should find int cvar '%s'"), ContextLabel, *Name)))
			{
				return false;
			}

			return LocalAssert.AreEqual(
				ExpectedValue,
				Variable->GetInt(),
				*FString::Printf(TEXT("%s should preserve expected int value"), ContextLabel));
		}

		bool VerifyFloat(const FString& Name, float ExpectedValue, const TCHAR* ContextLabel) const
		{
			IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name);
			FNoDiscardAsserter LocalAssert(Test);
			if (!LocalAssert.IsNotNull(
					Variable,
					*FString::Printf(TEXT("%s should find float cvar '%s'"), ContextLabel, *Name)))
			{
				return false;
			}

			return LocalAssert.IsNear(
				ExpectedValue,
				Variable->GetFloat(),
				0.0001f,
				*FString::Printf(TEXT("%s should preserve expected float value"), ContextLabel));
		}

		bool VerifyBool(const FString& Name, bool bExpectedValue, const TCHAR* ContextLabel) const
		{
			IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name);
			FNoDiscardAsserter LocalAssert(Test);
			if (!LocalAssert.IsNotNull(
					Variable,
					*FString::Printf(TEXT("%s should find bool cvar '%s'"), ContextLabel, *Name)))
			{
				return false;
			}

			return LocalAssert.AreEqual(
				bExpectedValue,
				Variable->GetBool(),
				*FString::Printf(TEXT("%s should preserve expected bool value"), ContextLabel));
		}

		bool VerifyString(const FString& Name, const FString& ExpectedValue, const TCHAR* ContextLabel) const
		{
			IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name);
			FNoDiscardAsserter LocalAssert(Test);
			if (!LocalAssert.IsNotNull(
					Variable,
					*FString::Printf(TEXT("%s should find string cvar '%s'"), ContextLabel, *Name)))
			{
				return false;
			}

			return LocalAssert.AreEqual(
				ExpectedValue,
				FString(Variable->GetString()),
				*FString::Printf(TEXT("%s should preserve expected string value"), ContextLabel));
		}

		bool VerifyIdentity(
			const FString& Name,
			IConsoleVariable* ExpectedVariable,
			const FString& ExpectedHelp,
			EConsoleVariableFlags ExpectedFlags,
			const TCHAR* ContextLabel) const
		{
			IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name);
			FNoDiscardAsserter LocalAssert(Test);
			if (!LocalAssert.IsNotNull(
					Variable,
					*FString::Printf(TEXT("%s should find existing cvar '%s'"), ContextLabel, *Name)))
			{
				return false;
			}

			const uint32 SetByMaskBits = static_cast<uint32>(ECVF_SetByMask);
			const uint32 ExpectedPersistentFlags = static_cast<uint32>(ExpectedFlags) & ~SetByMaskBits;
			const uint32 CurrentPersistentFlags = static_cast<uint32>(Variable->GetFlags()) & ~SetByMaskBits;

			bool bPassed = true;
			bPassed &= LocalAssert.IsTrue(
				Variable == ExpectedVariable,
				*FString::Printf(TEXT("%s should preserve the native IConsoleVariable pointer"), ContextLabel));
			bPassed &= LocalAssert.AreEqual(
				ExpectedHelp,
				FString(Variable->GetHelp()),
				*FString::Printf(TEXT("%s should preserve native help text"), ContextLabel));
			bPassed &= LocalAssert.AreEqual(
				ExpectedPersistentFlags,
				CurrentPersistentFlags,
				*FString::Printf(TEXT("%s should preserve persistent native flags"), ContextLabel));
			return bPassed;
		}

		bool VerifyNoLeaks(const TCHAR* ContextLabel)
		{
			Cleanup();

			TArray<FString> LeakedNames;
			IConsoleManager::Get().ForEachConsoleObjectThatStartsWith(
				FConsoleObjectVisitor::CreateLambda(
					[&LeakedNames](const TCHAR* Name, IConsoleObject*)
					{
						LeakedNames.Add(Name);
					}),
				ConsoleObjectPrefix);

			if (!LeakedNames.IsEmpty())
			{
				Test.AddError(FString::Printf(
					TEXT("%s leaked console objects under '%s': %s"),
					ContextLabel,
					ConsoleObjectPrefix,
					*FString::Join(LeakedNames, TEXT(", "))));
				return false;
			}

			FNoDiscardAsserter LocalAssert(Test);
			return LocalAssert.AreEqual(
				0,
				LeakedNames.Num(),
				*FString::Printf(TEXT("%s should leave no '%s' console objects"), ContextLabel, ConsoleObjectPrefix));
		}

	private:
		void Cleanup()
		{
			for (int32 Index = RegisteredNames.Num() - 1; Index >= 0; --Index)
			{
				if (IConsoleObject* ConsoleObject = IConsoleManager::Get().FindConsoleObject(*RegisteredNames[Index]))
				{
					IConsoleManager::Get().UnregisterConsoleObject(ConsoleObject, false);
				}
			}
			RegisteredNames.Reset();
		}

		FAutomationTestBase& Test;
		FString SectionName;
		TArray<FString> RegisteredNames;
	};

    static FString MakeCommandSource(
		const FString& CommandName,
		const FString& OutputName,
		const TCHAR* HandlerName,
		int32 OutputMarker)
	{
		FString CommandSource = TEXT(R"AS(
			const FConsoleCommand Command("$COMMAND_NAME$", FName("$HANDLER_NAME$"));

			void $HANDLER_NAME$(const TArray<FString>& Args)
			{
				FConsoleVariable Output("$OUTPUT_NAME$", 0, "Console command output sink");
				Output.SetInt($OUTPUT_MARKER$);
			}

			int CommandReady()
			{
				return 1;
			}
			)AS");
		CommandSource.ReplaceInline(TEXT("$COMMAND_NAME$"), *CommandName, ESearchCase::CaseSensitive);
		CommandSource.ReplaceInline(TEXT("$HANDLER_NAME$"), HandlerName, ESearchCase::CaseSensitive);
		CommandSource.ReplaceInline(TEXT("$OUTPUT_NAME$"), *OutputName, ESearchCase::CaseSensitive);
		CommandSource.ReplaceInline(TEXT("$OUTPUT_MARKER$"), *FString::FromInt(OutputMarker), ESearchCase::CaseSensitive);
		return CommandSource;
	}
    static bool ExecuteFunctionExpectingScriptException(
	FAutomationTestBase& Test,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	const FString& ExpectedExceptionContains)
{
	const FString Label(CaseLabel);
	Test.AddInfo(Label);

	asIScriptFunction* Function = AngelscriptBoundValueTest::FindOriginalGlobal(Module, FunctionDecl);
	if (!Test.TestNotNull(TEXT("Resolve original exception function in the real module"), Function))
	{
		return false;
	}

	FAngelscriptEngine* Owner = FAngelscriptEngine::TryGetByScriptEngine(Module.GetEngine());
	if (!Test.TestNotNull(TEXT("Real exception Runtime owner"), Owner)) return false;
	FAngelscriptEngineScope EngineScope(*Owner);
	asIScriptContext* Context = Owner->CreateContext();
	if (!Test.TestNotNull(*FString::Printf(TEXT("%s should create execution context"), *Label), Context))
	{
		return false;
	}
	ON_SCOPE_EXIT { Context->Release(); };

	const int PrepareResult = Context->Prepare(Function);
	const int ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
	const FString ExceptionString = UTF8_TO_TCHAR(
		Context->GetExceptionString() != nullptr ? Context->GetExceptionString() : "");
	const int32 ExceptionLine = Context->GetExceptionLineNumber();

	bool bPassed = true;
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should Prepare successfully (code=%d)"), *Label, PrepareResult),
		PrepareResult,
		static_cast<int32>(asSUCCESS));
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should raise asEXECUTION_EXCEPTION (got=%d)"), *Label, ExecuteResult),
		ExecuteResult,
		static_cast<int32>(asEXECUTION_EXCEPTION));
	bPassed &= Test.TestFalse(
		*FString::Printf(TEXT("%s should produce non-empty exception text"), *Label),
		ExceptionString.IsEmpty());
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s exception '%s' should contain '%s'"),
			*Label, *ExceptionString, *ExpectedExceptionContains),
		ExceptionString.Contains(ExpectedExceptionContains));
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s should report a positive exception line (got=%d)"), *Label, ExceptionLine),
		ExceptionLine > 0);

	Test.AddInfo(FString::Printf(TEXT("%s raised at line %d: %s"), *Label, ExceptionLine, *ExceptionString));
	return bPassed;
}
    static bool VerifyConsoleVariableTypes(
	FAutomationTestBase& Test)
{
	FConsoleManagerScope ConsoleScope(Test, TEXT("VariableTypes"));
	const FString IntName = ConsoleScope.MakeName(TEXT("int"));
	const FString FloatName = ConsoleScope.MakeName(TEXT("float"));
	const FString BoolName = ConsoleScope.MakeName(TEXT("bool"));
	const FString StringName = ConsoleScope.MakeName(TEXT("string"));

	bool bPassed = true;
	{
		FString VariableTypesSource = TEXT(R"AS(
			int IntDefault()
			{
				FConsoleVariable IntVar("$INT_NAME$", 5, "Test int cvar");
				return IntVar.GetInt();
			}

			int IntUpdated()
			{
				FConsoleVariable IntVar("$INT_NAME$", 5, "Test int cvar");
				IntVar.SetInt(42);
				return IntVar.GetInt();
			}

			float FloatDefault()
			{
				FConsoleVariable FloatVar("$FLOAT_NAME$", 1.5f, "Test float cvar");
				return FloatVar.GetFloat();
			}

			float FloatUpdated()
			{
				FConsoleVariable FloatVar("$FLOAT_NAME$", 1.5f, "Test float cvar");
				FloatVar.SetFloat(3.25f);
				return FloatVar.GetFloat();
			}

			int BoolDefault()
			{
				FConsoleVariable BoolVar("$BOOL_NAME$", true, "Test bool cvar");
				return BoolVar.GetBool() ? 1 : 0;
			}

			int BoolUpdated()
			{
				FConsoleVariable BoolVar("$BOOL_NAME$", true, "Test bool cvar");
				BoolVar.SetBool(false);
				return BoolVar.GetBool() ? 1 : 0;
			}

			int StringDefault()
			{
				FConsoleVariable StringVar("$STRING_NAME$", "DefaultValue", "Test string cvar");
				return StringVar.GetString() == "DefaultValue" ? 1 : 0;
			}

			int StringUpdated()
			{
				FConsoleVariable StringVar("$STRING_NAME$", "DefaultValue", "Test string cvar");
				StringVar.SetString("UpdatedValue");
				return StringVar.GetString() == "UpdatedValue" ? 1 : 0;
			}
			)AS");
		VariableTypesSource.ReplaceInline(TEXT("$INT_NAME$"), *IntName, ESearchCase::CaseSensitive);
		VariableTypesSource.ReplaceInline(TEXT("$FLOAT_NAME$"), *FloatName, ESearchCase::CaseSensitive);
		VariableTypesSource.ReplaceInline(TEXT("$BOOL_NAME$"), *BoolName, ESearchCase::CaseSensitive);
		VariableTypesSource.ReplaceInline(TEXT("$STRING_NAME$"), *StringName, ESearchCase::CaseSensitive);

		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASConsole_VariableTypes"), VariableTypesSource);
		if (!ModuleScope.IsValid())
		{
			return false;
		}

		asIScriptModule& Module = ModuleScope.GetModule();
		bPassed &= ExpectGlobalInt(Test, Module,
			TEXT("int IntDefault()"), TEXT("FConsoleVariable int default should read back"), 5);
		bPassed &= ExpectGlobalInt(Test, Module,
			TEXT("int IntUpdated()"), TEXT("FConsoleVariable int SetInt should read back"), 42);
		bPassed &= ExpectGlobalReturnFloat(Test, Module,
			TEXT("float FloatDefault()"), TEXT("FConsoleVariable float default should read back"), 1.5f, 0.01f);
		bPassed &= ExpectGlobalReturnFloat(Test, Module,
			TEXT("float FloatUpdated()"), TEXT("FConsoleVariable float SetFloat should read back"), 3.25f, 0.01f);
		bPassed &= ExpectGlobalInt(Test, Module,
			TEXT("int BoolDefault()"), TEXT("FConsoleVariable bool default should read back"), 1);
		bPassed &= ExpectGlobalInt(Test, Module,
			TEXT("int BoolUpdated()"), TEXT("FConsoleVariable bool SetBool should read back"), 0);
		bPassed &= ExpectGlobalInt(Test, Module,
			TEXT("int StringDefault()"), TEXT("FConsoleVariable string default should read back"), 1);
		bPassed &= ExpectGlobalInt(Test, Module,
			TEXT("int StringUpdated()"), TEXT("FConsoleVariable string SetString should read back"), 1);
	}

	bPassed &= ConsoleScope.VerifyInt(IntName, 42, TEXT("Console variable type native int"));
	bPassed &= ConsoleScope.VerifyFloat(FloatName, 3.25f, TEXT("Console variable type native float"));
	bPassed &= ConsoleScope.VerifyBool(BoolName, false, TEXT("Console variable type native bool"));
	bPassed &= ConsoleScope.VerifyString(StringName, TEXT("UpdatedValue"), TEXT("Console variable type native string"));
	bPassed &= ConsoleScope.VerifyNoLeaks(TEXT("Console variable type section"));
	return bPassed;
}
    static bool VerifyConsoleVariableExisting(
	FAutomationTestBase& Test)
{
	FConsoleManagerScope ConsoleScope(Test, TEXT("VariableExisting"));
	const FString ExistingName = ConsoleScope.MakeName(TEXT("existing"));

	IConsoleVariable* ExistingVariable = ConsoleScope.RegisterIntVariable(
		ExistingName,
		7,
		TEXT("Existing native cvar for bindings test"));
	FNoDiscardAsserter LocalAssert(Test);
	if (!LocalAssert.IsNotNull(ExistingVariable, TEXT("Console variable existing section should pre-register native cvar")))
	{
		return false;
	}

	bool bPassed = true;
	{
		FString VariableExistingSource = TEXT(R"AS(
			int ExistingInitial()
			{
				FConsoleVariable ExistingVar("$EXISTING_NAME$", 99, "Should reuse existing native cvar");
				return ExistingVar.GetInt();
			}

			int ExistingUpdated()
			{
				FConsoleVariable ExistingVar("$EXISTING_NAME$", 99, "Should reuse existing native cvar");
				ExistingVar.SetInt(21);
				return ExistingVar.GetInt();
			}
			)AS");
		VariableExistingSource.ReplaceInline(TEXT("$EXISTING_NAME$"), *ExistingName, ESearchCase::CaseSensitive);

		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASConsole_VariableExisting"), VariableExistingSource);
		if (!ModuleScope.IsValid())
		{
			return false;
		}

		asIScriptModule& Module = ModuleScope.GetModule();
		bPassed &= ExpectGlobalInt(Test, Module,
			TEXT("int ExistingInitial()"), TEXT("Existing native CVar initial value should be reused"), 7);
		bPassed &= ExpectGlobalInt(Test, Module,
			TEXT("int ExistingUpdated()"), TEXT("Existing native CVar should accept script SetInt"), 21);
	}

	bPassed &= ConsoleScope.VerifyInt(ExistingName, 21, TEXT("Console variable existing native value"));
	bPassed &= ConsoleScope.VerifyNoLeaks(TEXT("Console variable existing section"));
	return bPassed;
}
    static bool VerifyConsoleCommandBasic(
	FAutomationTestBase& Test)
{
	FConsoleManagerScope ConsoleScope(Test, TEXT("CommandBasic"));
	const FString CommandName = ConsoleScope.MakeName(TEXT("command"));
	const FString OutputName = ConsoleScope.MakeName(TEXT("output"));

	IConsoleVariable* OutputVariable = ConsoleScope.RegisterIntVariable(
		OutputName,
		-1,
		TEXT("Console command output sink"));
	FNoDiscardAsserter LocalAssert(Test);
	if (!LocalAssert.IsNotNull(OutputVariable, TEXT("Console command basic section should pre-register output cvar")))
	{
		return false;
	}

	bool bPassed = true;
	FString CommandBasicSource = TEXT(R"AS(
		const FConsoleCommand Command("$COMMAND_NAME$", FName("OnCommand"));

		void OnCommand(const TArray<FString>& Args)
		{
			FConsoleVariable Output("$OUTPUT_NAME$", 0, "Command output");
			Output.SetInt(Args.Num());
		}

		int CommandReady()
		{
			return 1;
		}
		)AS");
	CommandBasicSource.ReplaceInline(TEXT("$COMMAND_NAME$"), *CommandName, ESearchCase::CaseSensitive);
	CommandBasicSource.ReplaceInline(TEXT("$OUTPUT_NAME$"), *OutputName, ESearchCase::CaseSensitive);

	TUniquePtr<FScopedAngelscriptModule> ModuleScope = MakeUnique<FScopedAngelscriptModule>(
		Test,
		TEXT("CommandBasic"),
		CommandBasicSource);
	if (!ModuleScope->IsValid())
	{
		return false;
	}

	asIScriptModule& Module = ModuleScope->GetModule();
	bPassed &= ExpectGlobalInt(Test, Module,
		TEXT("int CommandReady()"), TEXT("Console command basic module should initialize"), 1);
	bPassed &= ConsoleScope.VerifyCommandExists(CommandName, TEXT("Console command basic setup"));

	TArray<FString> Args;
	Args.Add(TEXT("One"));
	Args.Add(TEXT("Two"));
	Args.Add(TEXT("Three"));
	bPassed &= ConsoleScope.ExecuteCommand(CommandName, Args, TEXT("Console command basic execution"));
	bPassed &= ConsoleScope.VerifyInt(OutputName, 3, TEXT("Console command basic execution"));

	ModuleScope.Reset();
	bPassed &= ConsoleScope.VerifyCommandMissing(CommandName, TEXT("Console command basic unload"));
	bPassed &= ConsoleScope.VerifyNoLeaks(TEXT("Console command basic section"));
	return bPassed;
}
    static bool VerifyConsoleCommandReplacement(
	FAutomationTestBase& Test)
{
	FConsoleManagerScope ConsoleScope(Test, TEXT("CommandReplacement"));
	const FString CommandName = ConsoleScope.MakeName(TEXT("command"));
	const FString OutputName = ConsoleScope.MakeName(TEXT("output"));

	IConsoleVariable* OutputVariable = ConsoleScope.RegisterIntVariable(
		OutputName,
		-1,
		TEXT("Console command replacement output sink"));
	FNoDiscardAsserter LocalAssert(Test);
	if (!LocalAssert.IsNotNull(OutputVariable, TEXT("Console command replacement section should pre-register output cvar")))
	{
		return false;
	}

	bool bPassed = true;
	TUniquePtr<FScopedAngelscriptModule> OriginalScope = MakeUnique<FScopedAngelscriptModule>(
		Test,
		TEXT("CommandReplacementOriginal"),
		MakeCommandSource(CommandName, OutputName, TEXT("OnOriginalCommand"), 11));
	if (!OriginalScope->IsValid())
	{
		return false;
	}

	bPassed &= ExpectGlobalInt(Test, OriginalScope->GetModule(),
		TEXT("int CommandReady()"), TEXT("Console command original replacement module should initialize"), 1);

	{
		FScopedAngelscriptModule ReplacementScope(
			Test,
			TEXT("ASConsole_CommandReplacementActive"),
			MakeCommandSource(CommandName, OutputName, TEXT("OnReplacementCommand"), 22));
		if (!ReplacementScope.IsValid())
		{
			return false;
		}

		bPassed &= ExpectGlobalInt(Test, ReplacementScope.GetModule(),
			TEXT("int CommandReady()"), TEXT("Console command replacement module should initialize"), 1);
		bPassed &= ConsoleScope.VerifyCommandExists(CommandName, TEXT("Console command replacement setup"));
		bPassed &= ConsoleScope.ExecuteCommand(CommandName, {}, TEXT("Console command replacement execution"));
		bPassed &= ConsoleScope.VerifyInt(OutputName, 22, TEXT("Console command replacement execution"));
	}

	bPassed &= ConsoleScope.VerifyCommandMissing(CommandName, TEXT("Console command replacement unload"));
	OriginalScope.Reset();
	bPassed &= ConsoleScope.VerifyNoLeaks(TEXT("Console command replacement section"));
	return bPassed;
}
    static bool VerifyConsoleCommandWrongSignature(
	FAutomationTestBase& Test)
{
	FConsoleManagerScope ConsoleScope(Test, TEXT("CommandWrongSignature"));
	const FString CommandName = ConsoleScope.MakeName(TEXT("command"));

	bool bPassed = true;
	{
		FString CommandWrongSignatureSource = TEXT(R"AS(
			void WrongSignature()
			{
			}

			void Trigger()
			{
				const FConsoleCommand Command("$COMMAND_NAME$", FName("WrongSignature"));
			}
			)AS");
		CommandWrongSignatureSource.ReplaceInline(TEXT("$COMMAND_NAME$"), *CommandName, ESearchCase::CaseSensitive);

		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASConsole_CommandWrongSignature"), CommandWrongSignatureSource);
		if (!ModuleScope.IsValid())
		{
			return false;
		}

		Test.AddExpectedError(
			TEXT("Global function for console command must have signature"),
			EAutomationExpectedErrorFlags::Contains,
			1);
		Test.AddExpectedError(ModuleScope.GetModuleName(), EAutomationExpectedErrorFlags::Contains, 1);
		Test.AddExpectedError(TEXT("void Trigger() | Line"), EAutomationExpectedErrorFlags::Contains, 1);

		asIScriptModule& Module = ModuleScope.GetModule();
		bPassed &= ExecuteFunctionExpectingScriptException(
			Test,
			Module,
			TEXT("void Trigger()"),
			TEXT("Wrong console command signature should throw"),
			TEXT("Global function for console command must have signature"));
		bPassed &= ConsoleScope.VerifyCommandMissing(CommandName, TEXT("Console command wrong signature failure"));
	}

	bPassed &= ConsoleScope.VerifyNoLeaks(TEXT("Console command wrong signature section"));
	return bPassed;
}
    static bool VerifyConsoleLeakSelfCheck(
	FAutomationTestBase& Test)
{
	FConsoleManagerScope ConsoleScope(Test, TEXT("LeakSelfCheck"));
	return ConsoleScope.VerifyNoLeaks(TEXT("Console leak self-check"));
}
public:
	void ConsoleVariableTypes()
	{
		ASSERT_THAT(IsTrue(
			VerifyConsoleVariableTypes(*TestRunner),
			TEXT("VerifyConsoleVariableTypes should pass")));
	}
	void ConsoleVariableExisting()
	{
		ASSERT_THAT(IsTrue(
			VerifyConsoleVariableExisting(*TestRunner),
			TEXT("VerifyConsoleVariableExisting should pass")));
	}
	void ConsoleCommandBasic()
	{
		ASSERT_THAT(IsTrue(
			VerifyConsoleCommandBasic(*TestRunner),
			TEXT("VerifyConsoleCommandBasic should pass")));
	}
	void ConsoleCommandReplacement()
	{
		ASSERT_THAT(IsTrue(
			VerifyConsoleCommandReplacement(*TestRunner),
			TEXT("VerifyConsoleCommandReplacement should pass")));
	}
	void ConsoleCommandWrongSignature()
	{
		ASSERT_THAT(IsTrue(
			VerifyConsoleCommandWrongSignature(*TestRunner),
			TEXT("VerifyConsoleCommandWrongSignature should pass")));
	}
	void LeakSelfCheck()
	{
		ASSERT_THAT(IsTrue(
			VerifyConsoleLeakSelfCheck(*TestRunner),
			TEXT("VerifyConsoleLeakSelfCheck should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ConsoleBindingsCoverage.ConsoleVariableTypes", "[Bindings][ConsoleBindingsCoverage]")
{
	FBindFixture_RuntimeConsoleBindingsCoverageTests_ConsoleBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ConsoleVariableTypes();
}
TEST_CASE("AngelscriptBind.Bindings.ConsoleBindingsCoverage.ConsoleVariableExisting", "[Bindings][ConsoleBindingsCoverage]")
{
	FBindFixture_RuntimeConsoleBindingsCoverageTests_ConsoleBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ConsoleVariableExisting();
}
TEST_CASE("AngelscriptBind.Bindings.ConsoleBindingsCoverage.ConsoleCommandBasic", "[Bindings][ConsoleBindingsCoverage]")
{
	FBindFixture_RuntimeConsoleBindingsCoverageTests_ConsoleBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ConsoleCommandBasic();
}
TEST_CASE("AngelscriptBind.Bindings.ConsoleBindingsCoverage.ConsoleCommandReplacement", "[Bindings][ConsoleBindingsCoverage]")
{
	FBindFixture_RuntimeConsoleBindingsCoverageTests_ConsoleBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ConsoleCommandReplacement();
}
TEST_CASE("AngelscriptBind.Bindings.ConsoleBindingsCoverage.ConsoleCommandWrongSignature", "[Bindings][ConsoleBindingsCoverage]")
{
	FBindFixture_RuntimeConsoleBindingsCoverageTests_ConsoleBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ConsoleCommandWrongSignature();
}
TEST_CASE("AngelscriptBind.Bindings.ConsoleBindingsCoverage.LeakSelfCheck", "[Bindings][ConsoleBindingsCoverage]")
{
	FBindFixture_RuntimeConsoleBindingsCoverageTests_ConsoleBindingsCoverage_0 FixtureInstance;
	FixtureInstance.LeakSelfCheck();
}

#endif
