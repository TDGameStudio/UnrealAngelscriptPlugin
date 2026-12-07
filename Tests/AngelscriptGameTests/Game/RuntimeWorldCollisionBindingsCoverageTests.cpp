#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Components/BoxComponent.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Actor.h"
#include "Templates/Function.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeWorldCollisionBindingsCoverageTests_WorldCollisionBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using WorldCollisionBindingsCoverage = FBindFixture_RuntimeWorldCollisionBindingsCoverageTests_WorldCollisionBindingsCoverage_0;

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
    struct FExpectedGlobalInt { const TCHAR* Declaration; const TCHAR* Label; int32 Expected; };
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }
    static bool ExpectGlobalInts(FAutomationTestBase& Test, asIScriptModule& Module, TConstArrayView<FExpectedGlobalInt> Cases)
    {
        bool Passed = true;
        for (const auto& Case : Cases) Passed &= ExpectGlobalInt(Test, Module, Case.Declaration, Case.Label, Case.Expected);
        return Passed;
    }
    static bool ExpectGlobalReturnBool(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, bool Expected)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<bool>(!Expected), Expected);
    }
    static bool ExpectGlobalIntAtLeast(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Minimum)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label, Invoke.CallAndReturn<int32>(MIN_int32) >= Minimum);
    }

	static UBoxComponent* AddCollisionBox(
		AActor& Owner,
		const FName ComponentName,
		const FVector& BoxExtent,
		const FVector& WorldLocation)
	{
		UBoxComponent* BoxComponent = NewObject<UBoxComponent>(&Owner, ComponentName);
		check(BoxComponent != nullptr);

		Owner.AddInstanceComponent(BoxComponent);
		Owner.SetRootComponent(BoxComponent);
		BoxComponent->RegisterComponent();
		BoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		BoxComponent->SetCollisionObjectType(ECC_WorldDynamic);
		BoxComponent->SetCollisionResponseToAllChannels(ECR_Block);
		BoxComponent->SetGenerateOverlapEvents(true);
		BoxComponent->SetBoxExtent(BoxExtent);
		BoxComponent->SetWorldLocation(WorldLocation);
		return BoxComponent;
	}

    static bool WorldCollisionSetArgObjectChecked(FAutomationTestBase& Test,asIScriptContext& Context,asUINT Index,void* Object,const TCHAR* Label)
    {return Test.TestEqual(*FString::Printf(TEXT("%s should bind object argument %u"),Label,Index),Context.SetArgObject(Index,Object),int32(asSUCCESS));}
    static bool WorldCollisionExecuteIntFunction(FAutomationTestBase& Test,asIScriptModule& Module,const TCHAR* Declaration,TFunctionRef<bool(asIScriptContext&)> Arguments,const TCHAR* Label,int32& Result)
    {
        auto& SDK=*Module.GetEngine();auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(&SDK);if(!Test.TestNotNull(TEXT("Owning world-collision Runtime"),Owner))return false;
        asIScriptFunction* Function=nullptr;for(asUINT Index=0;Index<Module.GetFunctionCount();++Index){auto* Candidate=Module.GetFunctionByIndex(Index);if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"VerifySyncQueryEntrypointSmoke")==0){if(!Test.TestNull(TEXT("Unique original sync entrypoint"),Function))return false;Function=Candidate;}}
        if(!Test.TestNotNull(Declaration,Function)||!Test.TestEqual(TEXT("Original int32 sync result"),Function->GetReturnTypeId(),int32(asTYPEID_INT32))||!Test.TestEqual(TEXT("One original query component parameter"),Function->GetParamCount(),asUINT(1)))return false;
        int32 Type=0;asDWORD Flags=0;if(!Test.TestTrue(TEXT("Original query component metadata"),Function->GetParam(0,&Type,&Flags)>=0 && !(Flags&asTM_INOUTREF)))return false;auto* Info=SDK.GetTypeInfoById(Type);if(!Test.TestNotNull(TEXT("Original native query component type"),Info)||!Test.TestTrue(TEXT("Original UPrimitiveComponent identity"),FCStringAnsi::Strcmp(Info->GetName(),"UPrimitiveComponent")==0))return false;
        asIScriptContext* Context=SDK.CreateContext();if(!Test.TestNotNull(TEXT("Actual world-collision execution context"),Context))return false;ON_SCOPE_EXIT{Context->Release();};
        if(!Test.TestEqual(TEXT("Prepare original world-collision function"),Context->Prepare(Function),int32(asSUCCESS))||!Arguments(*Context)||!Test.TestEqual(TEXT("Execute original world-collision function"),Context->Execute(),int32(asEXECUTION_FINISHED)))return false;
        Result=int32(Context->GetReturnDWord());return true;
    }

public:
	void SyncQueryEntrypointSmoke()
	{
		FScopedAngelscriptModule ModuleScope(
			*TestRunner,
			TEXT("ASWorldCollisionSyncEntrypointSmoke"),
			TEXT(R"AS(
				int VerifySyncQueryEntrypointSmoke(UPrimitiveComponent QueryComponent)
				{
					FHitResult LineHit;
					FHitResult SweepHit;
					TArray<FOverlapResult> Overlaps;
					FCollisionShape Shape = FCollisionShape::MakeBox(FVector(30.0f, 30.0f, 30.0f));

					UWorld World = QueryComponent.GetWorld();
					const bool bLineTraceCalled = World.LineTraceSingleByChannel(
						LineHit,
						FVector(-200.0f, 0.0f, 0.0f),
						FVector(200.0f, 0.0f, 0.0f),
						ECollisionChannel::ECC_Visibility);

					const bool bSweepCalled = World.SweepSingleByChannel(
						SweepHit,
						FVector(-200.0f, 0.0f, 0.0f),
						FVector(200.0f, 0.0f, 0.0f),
						FQuat::Identity,
						ECollisionChannel::ECC_Visibility,
						Shape);

					const bool bOverlapCalled = World.ComponentOverlapMultiByChannel(
						Overlaps,
						QueryComponent,
						FVector::ZeroVector,
						FQuat::Identity,
						ECollisionChannel::ECC_Visibility);

					return bLineTraceCalled
						&& bSweepCalled
						&& bOverlapCalled
						&& Overlaps.Num() > 0 ? 1 : 0;
				}
				)AS"));
		asIScriptModule* Module=ModuleScope.IsValid()?&ModuleScope.GetModule():nullptr;
		if (Module == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();

		AActor& TargetActor = Spawner.SpawnActor<AActor>();
		UBoxComponent* TargetBox = AddCollisionBox(
			TargetActor,
			FName(TEXT("WorldCollisionContractTarget")),
			FVector(50.0f, 50.0f, 50.0f),
			FVector::ZeroVector);
		AActor& QueryActor = Spawner.SpawnActor<AActor>();
		UBoxComponent* QueryBox = AddCollisionBox(
			QueryActor,
			FName(TEXT("WorldCollisionContractQuery")),
			FVector(30.0f, 30.0f, 30.0f),
			FVector(300.0f, 0.0f, 0.0f));

		ASSERT_THAT(IsNotNull(TargetBox, TEXT("World collision contract target component should be created")));
		ASSERT_THAT(IsNotNull(QueryBox, TEXT("World collision contract query component should be created")));

		FAngelscriptEngine* Owner=FAngelscriptEngine::TryGetByScriptEngine(Module->GetEngine());
		ASSERT_THAT(IsNotNull(Owner));if(!Owner)return;
		FAngelscriptEngineScope WorldContextScope(*Owner,&TargetActor);

		int32 Result = 0;
		if (!WorldCollisionExecuteIntFunction(
			*TestRunner,
			*Module,
			TEXT("int VerifySyncQueryEntrypointSmoke(UPrimitiveComponent QueryComponent)"),
			[this, QueryBox](asIScriptContext& Context)
			{
				return WorldCollisionSetArgObjectChecked(*TestRunner, Context, 0, QueryBox, TEXT("VerifySyncQueryEntrypointSmoke"));
			},
			TEXT("VerifySyncQueryEntrypointSmoke"),
			Result))
		{
			return;
		}

		ASSERT_THAT(AreEqual(1, Result, TEXT("LineTrace, Sweep, and Overlap sync query bindings should dispatch")));
	}
};

TEST_CASE("AngelscriptBind.Game.WorldCollisionBindingsCoverage.SyncQueryEntrypointSmoke", "[Game][WorldCollisionBindingsCoverage]")
{
	FBindFixture_RuntimeWorldCollisionBindingsCoverageTests_WorldCollisionBindingsCoverage_0 FixtureInstance;
	FixtureInstance.SyncQueryEntrypointSmoke();
}

#endif
