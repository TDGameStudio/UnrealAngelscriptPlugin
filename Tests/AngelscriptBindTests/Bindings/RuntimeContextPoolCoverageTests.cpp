#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"
#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "as_engine_compile_registration.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
namespace ContextPoolCoveragePrivate
{
    struct FCurrentContextPoolRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentContextPoolRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start(const TCHAR* Name)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int ContextPoolSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
struct FBindFixture_RuntimeContextPoolCoverageTests_ContextPoolCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ContextPoolCoverage = FBindFixture_RuntimeContextPoolCoverageTests_ContextPoolCoverage_0;

private:
	struct FContextPoolEngineStackGuard
	{
		TArray<FAngelscriptEngine*> SavedStack;

		FContextPoolEngineStackGuard()
		{
			SavedStack = FAngelscriptEngineContextStack::SnapshotAndClear();
		}

		~FContextPoolEngineStackGuard()
		{
			FAngelscriptEngineContextStack::RestoreSnapshot(MoveTemp(SavedStack));
		}
	};

	static FString MakeContextPoolModuleName(const TCHAR* Prefix)
	{
		return FString::Printf(TEXT("%s_%s"), Prefix, *FGuid::NewGuid().ToString(EGuidFormats::Digits));
	}

	static asIScriptFunction* CompileContextPoolFunction(
		FAutomationTestBase& Test,FAngelscriptEngine& Engine,const FString& ModuleName,
		const ANSICHAR* Source,const ANSICHAR* Declaration)
	{
		FAngelscriptEngineScope Scope(Engine);
		const FString Path=TEXT("/Angelscript/Memory/ContextPool/")+ModuleName+TEXT(".as");
		FAngelscriptSource Input;FString Error;
		if(!Test.TestTrue(TEXT("Original context-pool source is accepted"),FAngelscriptSource::TryFromMemorySource(Path,UTF8_TO_TCHAR(Source),Input,&Error)))return nullptr;
		Input.Path=ModuleName;Input.ModuleName=ModuleName;
		TArray<TSharedRef<const FAngelscriptSource,ESPMode::ThreadSafe>> Sources;
		Sources.Add(MakeShared<FAngelscriptSource,ESPMode::ThreadSafe>(MoveTemp(Input)));
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;Options.StableScope=ModuleName;
		asCBuilder Builder(Sources,Options);
		if(!Test.TestTrue(TEXT("Actual current Builder compiles original void Run source"),Builder.RunThrough()))return nullptr;
		const auto* Output=Builder.GetCompileOutput();
		if(!Test.TestNotNull(TEXT("Current Builder produces executable output"),Output))return nullptr;
		TArray<TUniquePtr<asCDefinitions>> Sets;Sets.Add(Builder.TakeDefinitions());
		asCEngineCompileRegistration Registration(static_cast<asCScriptEngine&>(*Engine.GetScriptEngine()));
		if(!Test.TestTrue(TEXT("Current registration publishes original module bytecode"),Registration.Register(MoveTemp(Sets),*Output)==asERegistrationResult::Succeeded))return nullptr;
		auto* Module=Engine.GetScriptEngine()->GetModule(TCHAR_TO_UTF8(*ModuleName));
		if(!Test.TestNotNull(TEXT("Actual current context-pool module is present"),Module))return nullptr;
		asIScriptFunction* Found=nullptr;
		for(asUINT Index=0;Index<Module->GetFunctionCount();++Index)
		{
			auto* Function=Module->GetFunctionByIndex(Index);
			if(Function&&!Function->GetObjectType()&&!*Function->GetNamespace()&&FCStringAnsi::Strcmp(Function->GetName(),"Run")==0&&Function->GetParamCount()==0&&Function->GetReturnTypeId()==asTYPEID_VOID)
			{
				if(Found){Test.AddError(TEXT("Original void Run entry must be unique"));return nullptr;}
				Found=Function;
			}
		}
		if(!Test.TestNotNull(FString::Printf(TEXT("Current metadata resolves exact original %s"),UTF8_TO_TCHAR(Declaration)),Found))return nullptr;
		Found->AddRef();return Found;
	}

	static int32 GetLocalPooledContextCount(asIScriptEngine* ScriptEngine)
	{
		return FAngelscriptEngine::GetLocalPooledContextCountForTesting(ScriptEngine);
	}

public:
	void ReuseAndResetPerEngine()
	{
		FContextPoolEngineStackGuard ContextStackGuard;

		FCurrentContextPoolRuntime RuntimeA(*TestRunner),RuntimeB(*TestRunner);
		FAngelscriptEngine* EngineA=RuntimeA.Start(TEXT("ASContextPoolA"));
		FAngelscriptEngine* EngineB=RuntimeB.Start(TEXT("ASContextPoolB"));

		ASSERT_THAT(IsNotNull(EngineA, TEXT("ContextPool.ReuseAndResetPerEngine should create EngineA")));
		ASSERT_THAT(IsNotNull(EngineB, TEXT("ContextPool.ReuseAndResetPerEngine should create EngineB")));

		asIScriptFunction* RunFunction = CompileContextPoolFunction(
			*TestRunner,
			*EngineA,
			MakeContextPoolModuleName(TEXT("ContextPoolReuseAndResetPerEngine")),
			"void Run() {}",
			"void Run()");
		ASSERT_THAT(IsNotNull(RunFunction, TEXT("ContextPool.ReuseAndResetPerEngine should compile the EngineA helper function")));

		ON_SCOPE_EXIT
		{
			RunFunction->Release();
		};

		const int32 EngineABaselineCount = GetLocalPooledContextCount(EngineA->GetScriptEngine());
		ASSERT_THAT(AreEqual(0, EngineABaselineCount, TEXT("ContextPool.ReuseAndResetPerEngine should start EngineA with an empty local pool")));

		asIScriptContext* SeedContext = nullptr;
		{
			FAngelscriptEngineScope EngineScope(*EngineA);
			SeedContext = EngineA->GetScriptEngine()->RequestContext();
			ASSERT_THAT(IsNotNull(SeedContext, TEXT("ContextPool.ReuseAndResetPerEngine should request a seed context from EngineA")));

			ASSERT_THAT(AreEqual(0, GetLocalPooledContextCount(EngineA->GetScriptEngine()), TEXT("ContextPool.ReuseAndResetPerEngine should keep EngineA pool empty while the seed context is checked out")));

			const int32 PrepareResult = SeedContext->Prepare(RunFunction);
			ASSERT_THAT(AreEqual(asSUCCESS, PrepareResult, TEXT("ContextPool.ReuseAndResetPerEngine should prepare the EngineA seed context successfully")));

			const int32 ExecuteResult = PrepareResult == asSUCCESS ? SeedContext->Execute() : PrepareResult;
			ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, ExecuteResult, TEXT("ContextPool.ReuseAndResetPerEngine should execute the EngineA seed context successfully")));

			EngineA->GetScriptEngine()->ReturnContext(SeedContext);
		}

		ASSERT_THAT(AreEqual(1, GetLocalPooledContextCount(EngineA->GetScriptEngine()), TEXT("ContextPool.ReuseAndResetPerEngine should pool the returned EngineA context")));

		asIScriptContext* ReusedContext = nullptr;
		{
			FAngelscriptEngineScope EngineScope(*EngineA);
			ReusedContext = EngineA->GetScriptEngine()->RequestContext();
			ASSERT_THAT(IsNotNull(ReusedContext, TEXT("ContextPool.ReuseAndResetPerEngine should request a reused context from EngineA")));

			ASSERT_THAT(IsTrue(ReusedContext == SeedContext, TEXT("ContextPool.ReuseAndResetPerEngine should reuse the same pooled EngineA context")));
			ASSERT_THAT(AreEqual(0, GetLocalPooledContextCount(EngineA->GetScriptEngine()), TEXT("ContextPool.ReuseAndResetPerEngine should pop EngineA pool count back to zero when re-borrowing")));
			ASSERT_THAT(AreEqual(static_cast<int32>(asEXECUTION_UNINITIALIZED), static_cast<int32>(ReusedContext->GetState()), TEXT("ContextPool.ReuseAndResetPerEngine should reset the reused EngineA context to the uninitialized state")));

			EngineA->GetScriptEngine()->ReturnContext(ReusedContext);
		}

		ASSERT_THAT(AreEqual(1, GetLocalPooledContextCount(EngineA->GetScriptEngine()), TEXT("ContextPool.ReuseAndResetPerEngine should restore EngineA pooled count after returning the reused context")));
		ASSERT_THAT(AreEqual(0, GetLocalPooledContextCount(EngineB->GetScriptEngine()), TEXT("ContextPool.ReuseAndResetPerEngine should keep EngineB baseline pool count at zero before it borrows a context")));

		{
			FAngelscriptEngineScope EngineScope(*EngineB);
			asIScriptContext* EngineBContext = EngineB->GetScriptEngine()->RequestContext();
			ASSERT_THAT(IsNotNull(EngineBContext, TEXT("ContextPool.ReuseAndResetPerEngine should request a context from EngineB")));

			ASSERT_THAT(IsTrue(EngineBContext != SeedContext, TEXT("ContextPool.ReuseAndResetPerEngine should never hand EngineB the pooled EngineA context")));

			EngineB->GetScriptEngine()->ReturnContext(EngineBContext);
		}

		ASSERT_THAT(AreEqual(1, GetLocalPooledContextCount(EngineA->GetScriptEngine()), TEXT("ContextPool.ReuseAndResetPerEngine should keep EngineA pooled count unchanged after EngineB returns its context")));
		ASSERT_THAT(AreEqual(1, GetLocalPooledContextCount(EngineB->GetScriptEngine()), TEXT("ContextPool.ReuseAndResetPerEngine should track EngineB pooled count independently after its own return")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ContextPoolCoverage.ReuseAndResetPerEngine", "[Bindings][ContextPoolCoverage]")
{
	FBindFixture_RuntimeContextPoolCoverageTests_ContextPoolCoverage_0 FixtureInstance;
	FixtureInstance.ReuseAndResetPerEngine();
}

}
#endif
