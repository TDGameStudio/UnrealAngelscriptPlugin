#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Misc/ScopeExit.h"
#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "as_engine_compile_registration.h"
#include "as_scriptengine.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
namespace ExecutionGuardCoveragePrivate
{
    struct FCurrentExecutionGuardRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentExecutionGuardRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start(const TCHAR* Name)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int ExecutionGuardSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static asIScriptModule* BuildModule(FAutomationTestBase& Test,FAngelscriptEngine& Engine,const ANSICHAR* Name,const TCHAR* Code)
    {
        FAngelscriptEngineScope Scope(Engine);
        const FString ModuleName=UTF8_TO_TCHAR(Name);
        FAngelscriptSource Input;FString Error;
        if(!Test.TestTrue(TEXT("Original context guard source is accepted"),FAngelscriptSource::TryFromMemorySource(TEXT("/Angelscript/Memory/ExecutionGuard/")+ModuleName+TEXT(".as"),Code,Input,&Error)))return nullptr;
        Input.Path=ModuleName;Input.ModuleName=ModuleName;
        TArray<TSharedRef<const FAngelscriptSource,ESPMode::ThreadSafe>> Sources;
        Sources.Add(MakeShared<FAngelscriptSource,ESPMode::ThreadSafe>(MoveTemp(Input)));
        AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;Options.StableScope=ModuleName;
        asCBuilder Builder(Sources,Options);
        if(!Test.TestTrue(TEXT("Current Builder compiles original context guard source"),Builder.RunThrough()))return nullptr;
        const auto* Output=Builder.GetCompileOutput();
        if(!Test.TestNotNull(TEXT("Context guard Builder output exists"),Output))return nullptr;
        TArray<TUniquePtr<asCDefinitions>> Sets;Sets.Add(Builder.TakeDefinitions());
        asCEngineCompileRegistration Registration(static_cast<asCScriptEngine&>(*Engine.GetScriptEngine()));
        if(!Test.TestTrue(TEXT("Current registration publishes context guard bytecode"),Registration.Register(MoveTemp(Sets),*Output)==asERegistrationResult::Succeeded))return nullptr;
        return Engine.GetScriptEngine()->GetModule(Name);
    }
    static asIScriptFunction* GetFunctionByDecl(FAutomationTestBase& Test,asIScriptModule& Module,const FString& Declaration)
    {
        if(!Test.TestEqual(TEXT("Original context guard entry contract"),Declaration,FString(TEXT("int Entry()"))))return nullptr;
        asIScriptFunction* Found=nullptr;
        for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
        {
            auto* Function=Module.GetFunctionByIndex(Index);
            if(Function&&!Function->GetObjectType()&&!*Function->GetNamespace()&&FCStringAnsi::Strcmp(Function->GetName(),"Entry")==0&&Function->GetParamCount()==0&&Function->GetReturnTypeId()==asTYPEID_INT32)
            {
                if(Found){Test.AddError(TEXT("Original int Entry must be unique"));return nullptr;}
                Found=Function;
            }
        }
        return Found;
    }
struct FBindFixture_RuntimeExecutionGuardCoverageTests_ExecutionGuardCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ExecutionGuardCoverage = FBindFixture_RuntimeExecutionGuardCoverageTests_ExecutionGuardCoverage_0;

private:
struct FEngineExecutionGuardContextStackGuard
{
	TArray<FAngelscriptEngine*> SavedStack;

	FEngineExecutionGuardContextStackGuard()
	{
		SavedStack = FAngelscriptEngineContextStack::SnapshotAndClear();
	}

	~FEngineExecutionGuardContextStackGuard()
	{
		FAngelscriptEngineContextStack::RestoreSnapshot(MoveTemp(SavedStack));
	}

	void DiscardSavedStack()
	{
		SavedStack.Reset();
	}
};

template<typename TObjectType>
struct TScopedAsRelease
{
	TObjectType* Object = nullptr;

	explicit TScopedAsRelease(TObjectType* InObject)
		: Object(InObject)
	{
	}

	~TScopedAsRelease()
	{
		if (Object != nullptr)
		{
			Object->Release();
		}
	}
};

public:
	void PrepareContextLogsCrossEngineMismatch()
	{
		FScopedAngelscriptEngineResolutionSuppressionForTesting NoCurrentEngineScope;
FEngineExecutionGuardContextStackGuard ContextGuard;
        FCurrentExecutionGuardRuntime RuntimeA(*TestRunner),RuntimeB(*TestRunner);
        FAngelscriptEngine* EngineA=RuntimeA.Start(TEXT("ASExecutionGuardA"));
        FAngelscriptEngine* EngineB=RuntimeB.Start(TEXT("ASExecutionGuardB"));
		if (!this->Assert.IsNotNull(EngineA, TEXT("PrepareContext cross-engine mismatch test should create the source full engine"))
			|| !this->Assert.IsNotNull(EngineB, TEXT("PrepareContext cross-engine mismatch test should create the target full engine")))
		{
			return;
		}

		asIScriptModule* ModuleA = BuildModule(
			*TestRunner,
			*EngineA,
			"ASPrepareContextMismatchSource",
			TEXT("int Entry() { return 1; }"));
		if (!this->Assert.IsNotNull(ModuleA, TEXT("PrepareContext cross-engine mismatch test should compile the source module")))
		{
			return;
		}

		asIScriptFunction* EntryA = GetFunctionByDecl(*TestRunner, *ModuleA, TEXT("int Entry()"));
		if (!this->Assert.IsNotNull(EntryA, TEXT("PrepareContext cross-engine mismatch test should resolve the source Entry() function")))
		{
			return;
		}

		asIScriptContext* ContextB = EngineB->CreateContext();
		if (!this->Assert.IsNotNull(ContextB, TEXT("PrepareContext cross-engine mismatch test should create a target-engine context")))
		{
			return;
		}

		TScopedAsRelease<asIScriptContext> ContextBScope(ContextB);

        const FString OriginalSdkDiagnosticFragment=TEXT("Failed in call to function 'Prepare' with 'int Entry()' (Code: asINVALID_ARG");
		TestRunner->AddExpectedErrorPlain(
			TEXT("Failed to prepare Angelscript context for 'Automation.PrepareMismatch'"),
			EAutomationExpectedErrorFlags::Contains,
			1);

		bool bMismatchPrepared = false;
		{
			FAngelscriptEngineScope PrepareScope(*EngineB);
			bMismatchPrepared = PrepareAngelscriptContextWithLog(
				ContextB,
				EntryA,
				TEXT("Automation.PrepareMismatch"));
		}
		if (!this->Assert.IsFalse(
				bMismatchPrepared,
				TEXT("PrepareContext cross-engine mismatch test should fail closed when a context prepares a function from another engine")))
		{
			return;
		}

        int32 TargetDiagnosticMatches=0,SourceDiagnosticMatches=0;
        for(const auto& Bucket:EngineB->Diagnostics)
        for(const auto& Diagnostic:Bucket.Value.Diagnostics)
        {
            if(Diagnostic.bIsError&&Diagnostic.Message.Contains(OriginalSdkDiagnosticFragment))
            {
                ++TargetDiagnosticMatches;
                TestRunner->AddInfo(TEXT("ActualCrossEnginePrepareDiagnostic: ")+Diagnostic.Message);
            }
        }
        for(const auto& Bucket:EngineA->Diagnostics)
        for(const auto& Diagnostic:Bucket.Value.Diagnostics)
            if(Diagnostic.bIsError&&Diagnostic.Message.Contains(OriginalSdkDiagnosticFragment))++SourceDiagnosticMatches;
        TestRunner->TestEqual(TEXT("The exact original invalid-argument SDK diagnostic is captured once by the receiving Engine"),TargetDiagnosticMatches,1);
        TestRunner->TestEqual(TEXT("The source Engine does not receive the target context diagnostic"),SourceDiagnosticMatches,0);
		const asEContextState MismatchState = ContextB->GetState();
		if (!this->Assert.IsTrue(
				MismatchState != asEXECUTION_ACTIVE && MismatchState != asEXECUTION_SUSPENDED,
				TEXT("PrepareContext cross-engine mismatch test should not leave the mismatched context active or suspended")))
		{
			return;
		}

		if (!this->Assert.IsNull(
				FAngelscriptEngine::TryGetCurrentEngine(),
				TEXT("PrepareContext cross-engine mismatch test should not leak a current engine after the mismatch path")))
		{
			return;
		}

		asIScriptModule* ModuleB = BuildModule(
			*TestRunner,
			*EngineB,
			"ASPrepareContextMismatchControl",
			TEXT("int Entry() { return 2; }"));
		if (!this->Assert.IsNotNull(ModuleB, TEXT("PrepareContext cross-engine mismatch test should compile the control module on the target engine")))
		{
			return;
		}

		asIScriptFunction* EntryB = GetFunctionByDecl(*TestRunner, *ModuleB, TEXT("int Entry()"));
		if (!this->Assert.IsNotNull(EntryB, TEXT("PrepareContext cross-engine mismatch test should resolve the control Entry() function")))
		{
			return;
		}

		asIScriptContext* ContextB2 = EngineB->CreateContext();
		if (!this->Assert.IsNotNull(ContextB2, TEXT("PrepareContext cross-engine mismatch test should create a fresh control context")))
		{
			return;
		}

		TScopedAsRelease<asIScriptContext> ContextB2Scope(ContextB2);

		bool bControlPrepared = false;
		int32 ExecuteResult = asERROR;
		{
			FAngelscriptEngineScope PrepareAndExecuteScope(*EngineB);
			bControlPrepared = PrepareAngelscriptContextWithLog(
				ContextB2,
				EntryB,
				TEXT("Automation.PrepareControl"));
			if (bControlPrepared)
			{
				ExecuteResult = ContextB2->Execute();
			}
		}
		if (!this->Assert.IsTrue(
				bControlPrepared,
				TEXT("PrepareContext cross-engine mismatch test should still prepare a same-engine control function after the mismatch")))
		{
			return;
		}

		if (!this->Assert.AreEqual(
				static_cast<int32>(asEXECUTION_FINISHED),
				ExecuteResult,
				TEXT("PrepareContext cross-engine mismatch test should execute the control function successfully after the mismatch")))
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			2,
			static_cast<int32>(ContextB2->GetReturnDWord()),
			TEXT("PrepareContext cross-engine mismatch test should preserve a working control context return value after the mismatch")));
        TestRunner->AddInfo(TEXT("CompleteOriginalContextMismatchAndControlReturn2"));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ExecutionGuardCoverage.PrepareContextLogsCrossEngineMismatch", "[Bindings][ExecutionGuardCoverage]")
{
	FBindFixture_RuntimeExecutionGuardCoverageTests_ExecutionGuardCoverage_0 FixtureInstance;
	FixtureInstance.PrepareContextLogsCrossEngineMismatch();
}

}
#endif
