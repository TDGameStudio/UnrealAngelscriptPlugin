#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Guid.h"
#include "Misc/OutputDeviceNull.h"
#include "Misc/ScopeExit.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeConsoleCommandLifecycleBindingsCoverageTests_ConsoleCommandLifecycleBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    static bool VerifyConsoleCommandLifecycle(
	FAutomationTestBase& Test)
{
	FConsoleManagerScope ConsoleScope(Test, TEXT("CommandLifecycle"));
	const FString CommandName = ConsoleScope.MakeName(TEXT("command"));
	const FString OutputName = ConsoleScope.MakeName(TEXT("output"));

	IConsoleVariable* OutputVariable = ConsoleScope.RegisterIntVariable(
		OutputName,
		-1,
		TEXT("Console command lifecycle output sink"));
	FNoDiscardAsserter LocalAssert(Test);
	if (!LocalAssert.IsNotNull(OutputVariable, TEXT("Console command lifecycle section should pre-register output cvar")))
	{
		return false;
	}

	bool bPassed = true;
	TUniquePtr<FScopedAngelscriptModule> OriginalScope = MakeUnique<FScopedAngelscriptModule>(
		Test,
		TEXT("CommandLifecycleOriginal"),
		MakeCommandSource(CommandName, OutputName, TEXT("OnOriginalCommand"), 11));
	if (!OriginalScope->IsValid())
	{
		return false;
	}

	bPassed &= ExpectGlobalInt(Test, OriginalScope->GetModule(),
		TEXT("int CommandReady()"), TEXT("Console command lifecycle original module should initialize"), 1);
	bPassed &= ConsoleScope.VerifyCommandExists(CommandName, TEXT("Console command lifecycle original setup"));
	bPassed &= ConsoleScope.ExecuteCommand(CommandName, {}, TEXT("Console command lifecycle original execution"));
	bPassed &= ConsoleScope.VerifyInt(OutputName, 11, TEXT("Console command lifecycle original execution"));

	TUniquePtr<FScopedAngelscriptModule> ReplacementScope = MakeUnique<FScopedAngelscriptModule>(
		Test,
		TEXT("CommandLifecycleReplacement"),
		MakeCommandSource(CommandName, OutputName, TEXT("OnReplacementCommand"), 22));
	if (!ReplacementScope->IsValid())
	{
		return false;
	}

	bPassed &= ExpectGlobalInt(Test, ReplacementScope->GetModule(),
		TEXT("int CommandReady()"), TEXT("Console command lifecycle replacement module should initialize"), 1);
	bPassed &= ConsoleScope.VerifyCommandExists(CommandName, TEXT("Console command lifecycle replacement setup"));
	bPassed &= ConsoleScope.ExecuteCommand(CommandName, {}, TEXT("Console command lifecycle replacement execution"));
	bPassed &= ConsoleScope.VerifyInt(OutputName, 22, TEXT("Console command lifecycle replacement execution"));

	OriginalScope.Reset();
	bPassed &= ConsoleScope.VerifyCommandExists(CommandName, TEXT("Console command lifecycle original unload"));
	bPassed &= ConsoleScope.ExecuteCommand(CommandName, {}, TEXT("Console command lifecycle replacement after original unload"));
	bPassed &= ConsoleScope.VerifyInt(OutputName, 22, TEXT("Console command lifecycle replacement after original unload"));

	ReplacementScope.Reset();
	bPassed &= ConsoleScope.VerifyCommandMissing(CommandName, TEXT("Console command lifecycle replacement unload"));
	bPassed &= ConsoleScope.VerifyNoLeaks(TEXT("Console command lifecycle section"));
	return bPassed;
}
public:
	void OriginalReplacementUnload()
	{
		ASSERT_THAT(IsTrue(
			VerifyConsoleCommandLifecycle(*TestRunner),
			TEXT("VerifyConsoleCommandLifecycle should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ConsoleCommandLifecycleBindingsCoverage.OriginalReplacementUnload", "[Bindings][ConsoleCommandLifecycleBindingsCoverage]")
{
	FBindFixture_RuntimeConsoleCommandLifecycleBindingsCoverageTests_ConsoleCommandLifecycleBindingsCoverage_0 FixtureInstance;
	FixtureInstance.OriginalReplacementUnload();
}

#endif
