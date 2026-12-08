#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Core/AngelscriptCodeMode.h"
#include "Editor.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ScopeExit.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

TEST_CLASS_WITH_FLAGS(
	CodeModeContracts,
	"Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	struct FProgram
	{
		AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
		asIScriptModule* Seed = nullptr;
		FAngelscriptEngine* Owner = nullptr;

		explicit FProgram(FAutomationTestBase& Test)
			: Fixture(Test)
		{
			AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
			if (!Fixture.Compile(
				TEXT("ASCodeModeContractSeed"),
				TEXT("ASCodeModeContractSeed.as"),
				TEXT("int Seed() { return 37; }"),
				Observation))
			{
				return;
			}

			asIScriptEngine* SDK = Fixture.CompiledOwner->GetScriptEngine();
			Owner = FAngelscriptEngine::TryGetByScriptEngine(SDK);
			Seed = SDK->GetModule("ASCodeModeContractSeed");
			Test.TestNotNull(TEXT("Actual new Runtime Code Mode owner"), Owner);
			Test.TestNotNull(TEXT("Original owner seed module"), Seed);
		}

		FAngelscriptCodeModeResult Execute(const FString& Source)
		{
			FAngelscriptCodeModeRequest Request = FAngelscriptCodeModeRequest::ForCodeMode(
				Source,
				EAngelscriptCodeModeSourceMode::FullSource);
			Request.Label = TEXT("CodeModeContracts");
			FAngelscriptEngineScope Scope(*Owner);
			return FAngelscriptCodeModeRunner::Execute(*Owner, Request);
		}

		bool SeedStillExecutes(FAutomationTestBase& Test)
		{
			AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, *Seed, TEXT("int Seed()"));
			return Invoke.IsValid()
				&& Test.TestEqual(
					TEXT("Transient Code Mode runs leave original active module executable"),
					Invoke.CallAndReturn<int32>(INDEX_NONE),
					37);
		}
	};

	struct FSink
	{
		FString Name = TEXT("as.test.codemode.contract.") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
		IConsoleVariable* Variable = nullptr;

		explicit FSink(FAutomationTestBase& Test)
		{
			Variable = IConsoleManager::Get().RegisterConsoleVariable(
				*Name,
				0,
				TEXT("Code Mode execution observer"));
			Test.TestNotNull(TEXT("Actual Code Mode output sink"), Variable);
		}

		~FSink()
		{
			if (Variable != nullptr)
			{
				IConsoleManager::Get().UnregisterConsoleObject(Variable);
			}
		}

		FString Set(int32 Value) const
		{
			return FString::Printf(
				TEXT("FConsoleVariable Sink(\"%s\", 0, \"native sink\"); Sink.SetInt(%d);"),
				*Name,
				Value);
		}
	};

	static void VerifyDiscarded(
		FAutomationTestBase& Test,
		FProgram& Program,
		const FAngelscriptCodeModeResult& Result)
	{
		Test.TestFalse(
			TEXT("Discarded transient module has no active module descriptor"),
			Program.Owner->GetModule(Result.ModuleName).IsValid());
		Test.TestNull(
			TEXT("Discarded transient module has no public SDK module shell"),
			Program.Owner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(*Result.ModuleName)));
	}

public:
	TEST_METHOD(StatementEntryExecutesRealNativeSideEffectAndDiscards)
	{
		FProgram Program(*TestRunner);
		ASSERT_THAT(IsNotNull(Program.Owner));
		if (Program.Owner == nullptr)
		{
			return;
		}
		FSink Sink(*TestRunner);
		if (Sink.Variable == nullptr)
		{
			return;
		}

		FAngelscriptCodeModeRequest Request;
		Request.SourceText = Sink.Set(71);
		Request.Label = TEXT("ActualCodeModeStatement");
		FAngelscriptCodeModeResult Result;
		{
			FAngelscriptEngineScope Scope(*Program.Owner);
			Result = FAngelscriptCodeModeRunner::Execute(*Program.Owner, Request);
		}

		ASSERT_THAT(IsTrue(Result.bSucceeded, *Result.ErrorMessage));
		ASSERT_THAT(AreEqual(71, Sink.Variable->GetInt()));
		ASSERT_THAT(IsTrue(Result.EntryPointDeclaration.StartsWith(TEXT("void __CodeModeMain_"))));
		VerifyDiscarded(*TestRunner, Program, Result);
		ASSERT_THAT(IsTrue(Program.SeedStillExecutes(*TestRunner)));
	}

	TEST_METHOD(FullSourceSelectsExactGlobalVoidEntryAmongOtherSignatures)
	{
		FProgram Program(*TestRunner);
		ASSERT_THAT(IsNotNull(Program.Owner));
		if (Program.Owner == nullptr)
		{
			return;
		}
		FSink Sink(*TestRunner);
		if (Sink.Variable == nullptr)
		{
			return;
		}

		const FString Source = TEXT("namespace Other { void Main() { ") + Sink.Set(99)
			+ TEXT(" } }\nvoid Main(int Value) { ") + Sink.Set(88)
			+ TEXT(" }\nvoid Main() { ") + Sink.Set(73) + TEXT(" }");
		const FAngelscriptCodeModeResult Result = Program.Execute(Source);

		ASSERT_THAT(IsTrue(Result.bSucceeded, *Result.ErrorMessage));
		ASSERT_THAT(AreEqual(73, Sink.Variable->GetInt()));
		ASSERT_THAT(AreEqual(FString(TEXT("void Main()")), Result.EntryPointDeclaration));
		VerifyDiscarded(*TestRunner, Program, Result);
	}

	TEST_METHOD(RejectsParameterReturnNamespaceAndTypeDeclEntriesThenRetries)
	{
		FProgram Program(*TestRunner);
		ASSERT_THAT(IsNotNull(Program.Owner));
		if (Program.Owner == nullptr)
		{
			return;
		}
		FSink Sink(*TestRunner);
		if (Sink.Variable == nullptr)
		{
			return;
		}

		const FString EntryPointSources[] = {
			TEXT("void Main(int Value = 1) { ") + Sink.Set(99) + TEXT(" }"),
			TEXT("int Main() { ") + Sink.Set(99) + TEXT(" return 7; }"),
			TEXT("namespace Other { void Main() { ") + Sink.Set(99) + TEXT(" } }"),
		};

		ASSERT_THAT(IsTrue(
			GEditor == nullptr || GEditor->PlayWorld == nullptr,
			TEXT("Code Mode metadata rejection runs outside PIE")));

		for (const FString& Source : EntryPointSources)
		{
			const FAngelscriptCodeModeResult Result = Program.Execute(Source);
			ASSERT_THAT(IsFalse(Result.bSucceeded));
			ASSERT_THAT(AreEqual(EAngelscriptCodeModeResultCode::EntryPointMissing, Result.ResultCode));
			ASSERT_THAT(AreEqual(0, Sink.Variable->GetInt()));
			VerifyDiscarded(*TestRunner, Program, Result);
			ASSERT_THAT(IsTrue(Program.SeedStillExecutes(*TestRunner)));
			ASSERT_THAT(IsTrue(
				GEditor == nullptr || GEditor->PlayWorld == nullptr,
				TEXT("Rejected Code Mode run does not create a PIE world")));
		}

		// Type declaration in transient Code Mode is rejected fail-closed by default
		{
			const FString ClassSource = TEXT("class EntryObject { void Main() { ") + Sink.Set(99) + TEXT(" } }");
			const FAngelscriptCodeModeResult ClassResult = Program.Execute(ClassSource);
			ASSERT_THAT(IsFalse(ClassResult.bSucceeded));
			ASSERT_THAT(AreEqual(EAngelscriptCodeModeResultCode::DisallowedDeclaration, ClassResult.ResultCode));
			ASSERT_THAT(AreEqual(0, Sink.Variable->GetInt()));
			VerifyDiscarded(*TestRunner, Program, ClassResult);
			ASSERT_THAT(IsTrue(Program.SeedStillExecutes(*TestRunner)));
		}

		const FAngelscriptCodeModeResult Retry = Program.Execute(TEXT("void Main() { ") + Sink.Set(79) + TEXT(" }"));
		ASSERT_THAT(IsTrue(Retry.bSucceeded, *Retry.ErrorMessage));
		ASSERT_THAT(AreEqual(79, Sink.Variable->GetInt()));
		VerifyDiscarded(*TestRunner, Program, Retry);
	}
};

#endif // WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
