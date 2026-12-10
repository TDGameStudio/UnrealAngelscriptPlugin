#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Guid.h"
#include "Misc/OutputDeviceNull.h"
#include "Misc/ScopeExit.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeConsoleCommandArgumentBindingsCoverageTests_ConsoleCommandArgumentBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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

    static bool VerifyConsoleCommandArgument(
		FAutomationTestBase& Test,
		const TCHAR* SectionName,
		const TArray<FString>& Args,
		const FString& ExpectedOutput)
	{
		FConsoleManagerScope ConsoleScope(Test, SectionName);
		const FString CommandName = ConsoleScope.MakeName(TEXT("command"));
		const FString OutputName = ConsoleScope.MakeName(TEXT("output"));

		bool bPassed = true;
		IConsoleVariable* OutputVariable = ConsoleScope.RegisterStringVariable(
			OutputName,
			TEXT("__native_unset__"),
			TEXT("Console command argument output sink"));
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(OutputVariable, TEXT("Console command argument section should pre-register output cvar")))
		{
			return false;
		}

		FString CommandArgumentSource = TEXT(R"AS(
			const FConsoleCommand Command("$COMMAND_NAME$", FName("OnCommand"));

			void OnCommand(const TArray<FString>& Args)
			{
				FConsoleVariable Output("$OUTPUT_NAME$", "__unset__", "Console command output sink");
				if (Args.Num() == 0)
				{
					Output.SetString("<empty>");
					return;
				}

				FString Joined = "";
				for (int Index = 0, Count = Args.Num(); Index < Count; ++Index)
				{
					if (Index != 0)
					{
						Joined += "|";
					}
					Joined += Args[Index];
				}

				Output.SetString(Joined);
			}

			int CommandReady()
			{
				return 1;
			}
			)AS");
		CommandArgumentSource.ReplaceInline(TEXT("$COMMAND_NAME$"), *CommandName, ESearchCase::CaseSensitive);
		CommandArgumentSource.ReplaceInline(TEXT("$OUTPUT_NAME$"), *OutputName, ESearchCase::CaseSensitive);
		TUniquePtr<FScopedAngelscriptModule> ModuleScope = MakeUnique<FScopedAngelscriptModule>(
			Test,
			SectionName,
			CommandArgumentSource);
		if (!ModuleScope->IsValid())
		{
			return false;
		}

		asIScriptModule& Module = ModuleScope->GetModule();
		bPassed &= ExpectGlobalInt(Test, Module,
			TEXT("int CommandReady()"), TEXT("Console command argument module should initialize"), 1);
		bPassed &= ConsoleScope.VerifyCommandExists(CommandName, TEXT("Console command argument setup"));
		bPassed &= ConsoleScope.ExecuteCommand(CommandName, Args, TEXT("Console command argument execution"));
		bPassed &= ConsoleScope.VerifyString(OutputName, ExpectedOutput, TEXT("Console command argument execution"));

		ModuleScope.Reset();
		bPassed &= ConsoleScope.VerifyCommandMissing(CommandName, TEXT("Console command argument unload"));
		bPassed &= ConsoleScope.VerifyNoLeaks(TEXT("Console command argument section"));
		return bPassed;
	}
    static bool VerifyConsoleCommandArgumentEmpty(
	FAutomationTestBase& Test)
{
	const TArray<FString> Args;
	return VerifyConsoleCommandArgument(
		Test,
		TEXT("CommandArgumentEmpty"),
		Args,
		TEXT("<empty>"));
}

    static bool VerifyConsoleCommandArgumentContent(
	FAutomationTestBase& Test)
{
	TArray<FString> Args;
	Args.Add(TEXT("One"));
	Args.Add(TEXT("Two Words"));
	Args.Add(TEXT("Three=Value"));
	return VerifyConsoleCommandArgument(
		Test,
		TEXT("CommandArgumentContent"),
		Args,
		TEXT("One|Two Words|Three=Value"));
}
public:
	void EmptyArgsMarker()
	{
		ASSERT_THAT(IsTrue(
			VerifyConsoleCommandArgumentEmpty(*TestRunner),
			TEXT("VerifyConsoleCommandArgumentEmpty should pass")));
	}
	void ContentAndOrder()
	{
		ASSERT_THAT(IsTrue(
			VerifyConsoleCommandArgumentContent(*TestRunner),
			TEXT("VerifyConsoleCommandArgumentContent should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ConsoleCommandArgumentBindingsCoverage.EmptyArgsMarker", "[Bindings][ConsoleCommandArgumentBindingsCoverage]")
{
	FBindFixture_RuntimeConsoleCommandArgumentBindingsCoverageTests_ConsoleCommandArgumentBindingsCoverage_0 FixtureInstance;
	FixtureInstance.EmptyArgsMarker();
}
TEST_CASE("AngelscriptBind.Bindings.ConsoleCommandArgumentBindingsCoverage.ContentAndOrder", "[Bindings][ConsoleCommandArgumentBindingsCoverage]")
{
	FBindFixture_RuntimeConsoleCommandArgumentBindingsCoverageTests_ConsoleCommandArgumentBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ContentAndOrder();
}

#endif
