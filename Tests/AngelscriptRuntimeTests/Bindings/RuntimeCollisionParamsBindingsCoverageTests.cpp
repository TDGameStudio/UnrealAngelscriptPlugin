#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"
#include "Templates/Function.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeCollisionParamsBindingsCoverageTests_CollisionParamsBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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

	static constexpr ANSICHAR CollisionParamsModuleName[] = "ASCollisionQueryParamsBehaviour";

	template <typename IdArrayType>
	static TArray<uint32> CopyIgnoredIds(const IdArrayType& Source)
	{
		TArray<uint32> Result;
		Result.Reserve(Source.Num());
		for (uint32 Id : Source)
		{
			Result.Add(Id);
		}
		return Result;
	}

	static FCollisionQueryParams BuildNativeCollisionQueryParams(const AActor* IgnoredActor, const UPrimitiveComponent* IgnoredComponent)
	{
		FCollisionQueryParams QueryParams;
		QueryParams.TraceTag = TEXT("TraceTag");
		QueryParams.OwnerTag = TEXT("OwnerTag");
		QueryParams.bTraceComplex = true;
		QueryParams.bFindInitialOverlaps = true;
		QueryParams.bReturnFaceIndex = true;
		QueryParams.bReturnPhysicalMaterial = true;
		QueryParams.bIgnoreBlocks = true;
		QueryParams.bIgnoreTouches = true;
		QueryParams.bSkipNarrowPhase = true;
		QueryParams.MobilityType = EQueryMobilityType::Dynamic;
		QueryParams.IgnoreMask = 17;
		QueryParams.AddIgnoredActor(IgnoredActor);
		QueryParams.AddIgnoredComponent(IgnoredComponent);
		QueryParams.ClearIgnoredSourceObjects();
		QueryParams.ClearIgnoredComponents();
		QueryParams.AddIgnoredActor(IgnoredActor);
		QueryParams.AddIgnoredComponent(IgnoredComponent);
		return QueryParams;
	}

	static FComponentQueryParams BuildNativeComponentQueryParams(const AActor* IgnoredActor, const UPrimitiveComponent* IgnoredComponent)
	{
		FComponentQueryParams QueryParams;
		QueryParams.TraceTag = TEXT("ComponentTrace");
		QueryParams.OwnerTag = TEXT("ComponentOwner");
		QueryParams.bTraceComplex = true;
		QueryParams.bReturnFaceIndex = true;
		QueryParams.MobilityType = EQueryMobilityType::Static;
		QueryParams.IgnoreMask = 23;
		QueryParams.ShapeCollisionMask.Bits = 3;
		QueryParams.AddIgnoredActor(IgnoredActor);
		QueryParams.AddIgnoredComponent(IgnoredComponent);
		QueryParams.ClearIgnoredSourceObjects();
		QueryParams.ClearIgnoredComponents();
		QueryParams.AddIgnoredActor(IgnoredActor);
		QueryParams.AddIgnoredComponent(IgnoredComponent);
		return QueryParams;
	}

	static FCollisionObjectQueryParams BuildNativeObjectQueryParams()
	{
		FCollisionObjectQueryParams QueryParams;
		QueryParams.IgnoreMask = 29;
		QueryParams.AddObjectTypesToQuery(ECC_WorldStatic);
		QueryParams.AddObjectTypesToQuery(ECC_Camera);
		QueryParams.AddObjectTypesToQuery(ECC_Pawn);
		QueryParams.RemoveObjectTypesToQuery(ECC_Pawn);
		return QueryParams;
	}

	static FCollisionResponseContainer BuildNativeResponseContainer()
	{
		FCollisionResponseContainer ResponseContainer(ECR_Ignore);
		ResponseContainer.SetResponse(ECC_Visibility, ECR_Block);
		ResponseContainer.SetResponse(ECC_Camera, ECR_Overlap);
		return ResponseContainer;
	}

	static FCollisionResponseContainer BuildNativeMinResponseContainer()
	{
		FCollisionResponseContainer ResponseContainer = BuildNativeResponseContainer();

		FCollisionResponseContainer OtherContainer(ECR_Block);
		OtherContainer.SetResponse(ECC_Visibility, ECR_Overlap);
		OtherContainer.SetResponse(ECC_WorldStatic, ECR_Ignore);

		return FCollisionResponseContainer::CreateMinContainer(ResponseContainer, OtherContainer);
	}

	static bool ExpectSingleIgnoredId(
		FAutomationTestBase& Test,
		const TCHAR* ContextLabel,
		const TArray<uint32>& ActualIds,
		const uint32 ExpectedId)
	{
		FNoDiscardAsserter LocalAssert(Test);
		bool bPassed = true;
		bPassed &= LocalAssert.AreEqual(
			1,
			ActualIds.Num(),
			*FString::Printf(TEXT("%s should contain exactly one ignored entry"), ContextLabel));

		if (ActualIds.Num() == 1)
		{
			bPassed &= LocalAssert.AreEqual(
				ExpectedId,
				ActualIds[0],
				*FString::Printf(TEXT("%s should preserve the ignored object ID"), ContextLabel));
		}

		return bPassed;
	}

	static bool ExpectCollisionQueryParamsParity(
		FAutomationTestBase& Test,
		const TCHAR* ContextLabel,
		const FCollisionQueryParams& ScriptParams,
		const FCollisionQueryParams& NativeParams,
		const uint32 ExpectedActorId,
		const uint32 ExpectedComponentId)
	{
		FNoDiscardAsserter LocalAssert(Test);
		bool bPassed = true;
		bPassed &= LocalAssert.AreEqual(NativeParams.TraceTag, ScriptParams.TraceTag, *FString::Printf(TEXT("%s should preserve TraceTag"), ContextLabel));
		bPassed &= LocalAssert.AreEqual(NativeParams.OwnerTag, ScriptParams.OwnerTag, *FString::Printf(TEXT("%s should preserve OwnerTag"), ContextLabel));
		bPassed &= LocalAssert.AreEqual(NativeParams.bTraceComplex, ScriptParams.bTraceComplex, *FString::Printf(TEXT("%s should preserve bTraceComplex"), ContextLabel));
		bPassed &= LocalAssert.AreEqual(NativeParams.bFindInitialOverlaps, ScriptParams.bFindInitialOverlaps, *FString::Printf(TEXT("%s should preserve bFindInitialOverlaps"), ContextLabel));
		bPassed &= LocalAssert.AreEqual(NativeParams.bReturnFaceIndex, ScriptParams.bReturnFaceIndex, *FString::Printf(TEXT("%s should preserve bReturnFaceIndex"), ContextLabel));
		bPassed &= LocalAssert.AreEqual(NativeParams.bReturnPhysicalMaterial, ScriptParams.bReturnPhysicalMaterial, *FString::Printf(TEXT("%s should preserve bReturnPhysicalMaterial"), ContextLabel));
		bPassed &= LocalAssert.AreEqual(NativeParams.bIgnoreBlocks, ScriptParams.bIgnoreBlocks, *FString::Printf(TEXT("%s should preserve bIgnoreBlocks"), ContextLabel));
		bPassed &= LocalAssert.AreEqual(NativeParams.bIgnoreTouches, ScriptParams.bIgnoreTouches, *FString::Printf(TEXT("%s should preserve bIgnoreTouches"), ContextLabel));
		bPassed &= LocalAssert.AreEqual(NativeParams.bSkipNarrowPhase, ScriptParams.bSkipNarrowPhase, *FString::Printf(TEXT("%s should preserve bSkipNarrowPhase"), ContextLabel));
		bPassed &= LocalAssert.AreEqual(NativeParams.MobilityType, ScriptParams.MobilityType, *FString::Printf(TEXT("%s should preserve MobilityType"), ContextLabel));
		bPassed &= LocalAssert.AreEqual(NativeParams.IgnoreMask, ScriptParams.IgnoreMask, *FString::Printf(TEXT("%s should preserve IgnoreMask"), ContextLabel));
		bPassed &= ExpectSingleIgnoredId(Test, *FString::Printf(TEXT("%s ignored actors"), ContextLabel), CopyIgnoredIds(ScriptParams.GetIgnoredSourceObjects()), ExpectedActorId);
		bPassed &= ExpectSingleIgnoredId(Test, *FString::Printf(TEXT("%s ignored components"), ContextLabel), CopyIgnoredIds(ScriptParams.GetIgnoredComponents()), ExpectedComponentId);
		return bPassed;
	}

	static bool ExpectComponentQueryParamsParity(
		FAutomationTestBase& Test,
		const FComponentQueryParams& ScriptParams,
		const FComponentQueryParams& NativeParams,
		const uint32 ExpectedActorId,
		const uint32 ExpectedComponentId)
	{
		bool bPassed = ExpectCollisionQueryParamsParity(
			Test,
			TEXT("CollisionQueryParamsBehaviour component query params"),
			static_cast<const FCollisionQueryParams&>(ScriptParams),
			static_cast<const FCollisionQueryParams&>(NativeParams),
			ExpectedActorId,
			ExpectedComponentId);
		FNoDiscardAsserter LocalAssert(Test);
		bPassed &= LocalAssert.AreEqual(
			NativeParams.ShapeCollisionMask.Bits,
			ScriptParams.ShapeCollisionMask.Bits,
			TEXT("CollisionQueryParamsBehaviour should preserve ShapeCollisionMask.Bits"));
		return bPassed;
	}

    static bool WorldCollisionSetArgAddressChecked(FAutomationTestBase& Test,asIScriptContext& Context,asUINT Index,void* Address,const TCHAR* Label)
    {return Test.TestEqual(*FString::Printf(TEXT("%s should bind address argument %u"),Label,Index),Context.SetArgAddress(Index,Address),int32(asSUCCESS));}
    static bool WorldCollisionSetArgObjectChecked(FAutomationTestBase& Test,asIScriptContext& Context,asUINT Index,void* Object,const TCHAR* Label)
    {return Test.TestEqual(*FString::Printf(TEXT("%s should bind object argument %u"),Label,Index),Context.SetArgObject(Index,Object),int32(asSUCCESS));}
    static bool WorldCollisionExecuteIntFunction(FAutomationTestBase& Test,asIScriptModule& Module,const TCHAR* Declaration,TFunctionRef<bool(asIScriptContext&)> Arguments,const TCHAR* Label,int32& Result)
    {
        auto& SDK=*Module.GetEngine();auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(&SDK);
        if(!Test.TestNotNull(TEXT("Owning collision-parameter Runtime"),Owner))return false;
        const FString Decl(Declaration);int32 Open=INDEX_NONE,Space=INDEX_NONE;
        if(!Decl.FindChar(TEXT('('),Open)||!Decl.Left(Open).FindLastChar(TEXT(' '),Space))return Test.TestTrue(TEXT("Original collision-parameter declaration"),false);
        const FString Name=Decl.Mid(Space+1,Open-Space-1);asIScriptFunction* Function=nullptr;
        for(asUINT Index=0;Index<Module.GetFunctionCount();++Index){auto* Candidate=Module.GetFunctionByIndex(Index);if(Candidate && Name==UTF8_TO_TCHAR(Candidate->GetName())){if(!Test.TestNull(TEXT("Unique original parameter function"),Function))return false;Function=Candidate;}}
        if(!Test.TestNotNull(Declaration,Function)||!Test.TestEqual(TEXT("Original int32 mismatch-mask return"),Function->GetReturnTypeId(),int32(asTYPEID_INT32)))return false;
        TArray<const ANSICHAR*> Types;asUINT ObjectCount=0;
        if(Name==TEXT("PopulateCollisionBindings")){Types={"AActor","UPrimitiveComponent","FCollisionQueryParams","FComponentQueryParams","FCollisionObjectQueryParams","FCollisionResponseContainer","FCollisionResponseContainer"};ObjectCount=2;}
        else if(Name==TEXT("PopulateIgnoredArrayOverloads")){Types={"AActor","UPrimitiveComponent","FCollisionQueryParams","FComponentQueryParams"};ObjectCount=2;}
        else if(Name==TEXT("ExerciseCollisionParameterConstruction")){Types={"AActor","FCollisionQueryParams","FComponentQueryParams","FCollisionObjectQueryParams","FCollisionResponseContainer"};ObjectCount=1;}
        else return Test.TestTrue(TEXT("Only original parameter scenarios use this transport"),false);
        if(!Test.TestEqual(TEXT("Exact original parameter count"),Function->GetParamCount(),asUINT(Types.Num())))return false;
        for(asUINT Index=0;Index<asUINT(Types.Num());++Index){int32 TypeId=0;asDWORD Flags=0;if(!Test.TestTrue(TEXT("Original parameter metadata exists"),Function->GetParam(Index,&TypeId,&Flags)>=0))return false;auto* Info=SDK.GetTypeInfoById(TypeId);if(!Test.TestNotNull(TEXT("Original native parameter type"),Info)||!Test.TestTrue(TEXT("Exact original native parameter identity"),FCStringAnsi::Strcmp(Info->GetName(),Types[Index])==0)||!Test.TestTrue(TEXT("Original object values followed by mutable native references"),Index<ObjectCount?!(Flags&asTM_INOUTREF):(Flags&asTM_INOUTREF)==asTM_INOUTREF))return false;}
        FAngelscriptEngineScope Scope(*Owner);asIScriptContext* Context=SDK.CreateContext();if(!Test.TestNotNull(TEXT("Create original parameter execution context"),Context))return false;ON_SCOPE_EXIT{Context->Release();};
        if(!Test.TestEqual(TEXT("Prepare original parameter function"),Context->Prepare(Function),int32(asSUCCESS))||!Arguments(*Context)||!Test.TestEqual(TEXT("Execute original parameter function"),Context->Execute(),int32(asEXECUTION_FINISHED)))return false;
        Result=int32(Context->GetReturnDWord());return true;
    }
    static bool ExpectOriginalNoDiscardWarnings(FAutomationTestBase& Test,asIScriptModule& Module,int32 Expected)
    {
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Module.GetEngine());if(!Test.TestNotNull(TEXT("Owning Runtime warning diagnostics"),Owner))return false;
        int32 Count=0;TSet<int32> Rows;bool Good=true;
        for(const auto& File:Owner->Diagnostics)
        {
            for(const auto& Diagnostic:File.Value.Diagnostics)
            {
                if(Diagnostic.bIsError || Diagnostic.bIsInfo || !Diagnostic.Message.Contains(TEXT("nodiscard"),ESearchCase::IgnoreCase))continue;
                ++Count;Rows.Add(Diagnostic.Row);
                Good&=Test.TestTrue(TEXT("Original unused constructor warning identifies its actual source file"),File.Key.EndsWith(TEXT("ASCollisionParams_NoDiscardConstructors.as"),ESearchCase::CaseSensitive));
                Good&=Test.TestTrue(TEXT("Original unused constructor warning has a real source position"),Diagnostic.Row>0 && Diagnostic.Column>0);
                Test.AddInfo(FString::Printf(TEXT("OriginalNoDiscardWarning %s:%d:%d %s"),*File.Key,Diagnostic.Row,Diagnostic.Column,*Diagnostic.Message));
            }
        }
        Good&=Test.TestEqual(TEXT("Original contract requires exactly two unused constructor warnings"),Count,Expected);
        Good&=Test.TestEqual(TEXT("Each original constructor statement has its own warning"),Rows.Num(),Expected);
        return Good;
    }

public:
	void CollisionQueryParamsBehaviour()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASCollisionParams_Behaviour"), TEXT(R"AS(
			int PopulateCollisionBindings(
			AActor IgnoredActor,
			UPrimitiveComponent IgnoredComponent,
			FCollisionQueryParams& OutQueryParams,
			FComponentQueryParams& OutComponentQueryParams,
			FCollisionObjectQueryParams& OutObjectQueryParams,
			FCollisionResponseContainer& OutResponseContainer,
			FCollisionResponseContainer& OutMinResponseContainer)
			{
				int Failures = 0;

				FCollisionQueryParams QueryParams;
				QueryParams.TraceTag = FName("TraceTag");
				QueryParams.OwnerTag = FName("OwnerTag");
				QueryParams.bTraceComplex = true;
				QueryParams.bFindInitialOverlaps = true;
				QueryParams.bReturnFaceIndex = true;
				QueryParams.bReturnPhysicalMaterial = true;
				QueryParams.bIgnoreBlocks = true;
				QueryParams.bIgnoreTouches = true;
				QueryParams.bSkipNarrowPhase = true;
				QueryParams.MobilityType = EQueryMobilityType::Dynamic;
				QueryParams.IgnoreMask = 17;
				QueryParams.AddIgnoredActor(IgnoredActor);
				QueryParams.AddIgnoredComponent(IgnoredComponent);
				if (QueryParams.GetIgnoredActors().Num() != 1)
				{
					Failures |= 1;
				}
				if (QueryParams.GetIgnoredComponents().Num() != 1)
				{
					Failures |= 2;
				}
				QueryParams.ClearIgnoredActors();
				QueryParams.ClearIgnoredComponents();
				if (QueryParams.GetIgnoredActors().Num() != 0)
				{
					Failures |= 4;
				}
				if (QueryParams.GetIgnoredComponents().Num() != 0)
				{
					Failures |= 8;
				}
				QueryParams.AddIgnoredActor(IgnoredActor);
				QueryParams.AddIgnoredComponent(IgnoredComponent);

				FComponentQueryParams ComponentQueryParams;
				ComponentQueryParams.TraceTag = FName("ComponentTrace");
				ComponentQueryParams.OwnerTag = FName("ComponentOwner");
				ComponentQueryParams.bTraceComplex = true;
				ComponentQueryParams.bReturnFaceIndex = true;
				ComponentQueryParams.MobilityType = EQueryMobilityType::Static;
				ComponentQueryParams.IgnoreMask = 23;
				ComponentQueryParams.ShapeCollisionMask.Bits = 3;
				ComponentQueryParams.AddIgnoredActor(IgnoredActor);
				ComponentQueryParams.AddIgnoredComponent(IgnoredComponent);
				if (ComponentQueryParams.GetIgnoredActors().Num() != 1)
				{
					Failures |= 16;
				}
				if (ComponentQueryParams.GetIgnoredComponents().Num() != 1)
				{
					Failures |= 32;
				}
				ComponentQueryParams.ClearIgnoredActors();
				ComponentQueryParams.ClearIgnoredComponents();
				if (ComponentQueryParams.GetIgnoredActors().Num() != 0)
				{
					Failures |= 64;
				}
				if (ComponentQueryParams.GetIgnoredComponents().Num() != 0)
				{
					Failures |= 128;
				}
				ComponentQueryParams.AddIgnoredActor(IgnoredActor);
				ComponentQueryParams.AddIgnoredComponent(IgnoredComponent);

				FCollisionObjectQueryParams ObjectQueryParams;
				ObjectQueryParams.IgnoreMask = 29;
				ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldStatic);
				ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_Camera);
				ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_Pawn);
				ObjectQueryParams.RemoveObjectTypesToQuery(ECollisionChannel::ECC_Pawn);
				if (!ObjectQueryParams.IsValid())
				{
					Failures |= 256;
				}

				FCollisionResponseContainer ResponseContainer(ECollisionResponse::ECR_Ignore);
				if (!ResponseContainer.SetResponse(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block))
				{
					Failures |= 512;
				}
				if (!ResponseContainer.SetResponse(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Overlap))
				{
					Failures |= 1024;
				}

				FCollisionResponseContainer OtherContainer(ECollisionResponse::ECR_Block);
				OtherContainer.SetResponse(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Overlap);
				OtherContainer.SetResponse(ECollisionChannel::ECC_WorldStatic, ECollisionResponse::ECR_Ignore);

				OutQueryParams = QueryParams;
				OutComponentQueryParams = ComponentQueryParams;
				OutObjectQueryParams = ObjectQueryParams;
				OutResponseContainer = ResponseContainer;
				OutMinResponseContainer = FCollisionResponseContainer::CreateMinContainer(ResponseContainer, OtherContainer);

				return Failures;
			}
			)AS"));
		if (!Mod.IsValid()) return;

		AActor* TestActor = NewObject<AActor>(GetTransientPackage(), NAME_None, RF_Transient);
		TStrongObjectPtr<AActor> ActorReference(TestActor);
		UBoxComponent* TestComponent = NewObject<UBoxComponent>(TestActor, NAME_None, RF_Transient);
		TStrongObjectPtr<UBoxComponent> ComponentReference(TestComponent);
		ASSERT_THAT(IsNotNull(TestActor, TEXT("CollisionQueryParamsBehaviour should create a transient actor")));
		ASSERT_THAT(IsNotNull(TestComponent, TEXT("CollisionQueryParamsBehaviour should create a transient primitive component")));

		FCollisionQueryParams ScriptQueryParams;
		FComponentQueryParams ScriptComponentQueryParams;
		FCollisionObjectQueryParams ScriptObjectQueryParams;
		FCollisionResponseContainer ScriptResponseContainer;
		FCollisionResponseContainer ScriptMinResponseContainer;
		int32 ResultMask = INDEX_NONE;

		auto& M = Mod.GetModule();
		if (!WorldCollisionExecuteIntFunction(
			*TestRunner,
			M,
			TEXT("int PopulateCollisionBindings(AActor IgnoredActor, UPrimitiveComponent IgnoredComponent, FCollisionQueryParams& OutQueryParams, FComponentQueryParams& OutComponentQueryParams, FCollisionObjectQueryParams& OutObjectQueryParams, FCollisionResponseContainer& OutResponseContainer, FCollisionResponseContainer& OutMinResponseContainer)"),
			[this, TestActor, TestComponent, &ScriptQueryParams, &ScriptComponentQueryParams, &ScriptObjectQueryParams, &ScriptResponseContainer, &ScriptMinResponseContainer](asIScriptContext& Context)
			{
				return WorldCollisionSetArgObjectChecked(*TestRunner, Context, 0, TestActor, TEXT("PopulateCollisionBindings"))
					&& WorldCollisionSetArgObjectChecked(*TestRunner, Context, 1, TestComponent, TEXT("PopulateCollisionBindings"))
					&& WorldCollisionSetArgAddressChecked(*TestRunner, Context, 2, &ScriptQueryParams, TEXT("PopulateCollisionBindings"))
					&& WorldCollisionSetArgAddressChecked(*TestRunner, Context, 3, &ScriptComponentQueryParams, TEXT("PopulateCollisionBindings"))
					&& WorldCollisionSetArgAddressChecked(*TestRunner, Context, 4, &ScriptObjectQueryParams, TEXT("PopulateCollisionBindings"))
					&& WorldCollisionSetArgAddressChecked(*TestRunner, Context, 5, &ScriptResponseContainer, TEXT("PopulateCollisionBindings"))
					&& WorldCollisionSetArgAddressChecked(*TestRunner, Context, 6, &ScriptMinResponseContainer, TEXT("PopulateCollisionBindings"));
			},
			TEXT("PopulateCollisionBindings"),
			ResultMask))
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			0,
			ResultMask,
			TEXT("CollisionQueryParamsBehaviour should preserve script-side ignored-list and response mutation checks")));

		const uint32 ExpectedActorId = TestActor->GetUniqueID();
		const uint32 ExpectedComponentId = TestComponent->GetUniqueID();
		const FCollisionQueryParams NativeQueryParams = BuildNativeCollisionQueryParams(TestActor, TestComponent);
		const FComponentQueryParams NativeComponentQueryParams = BuildNativeComponentQueryParams(TestActor, TestComponent);
		const FCollisionObjectQueryParams NativeObjectQueryParams = BuildNativeObjectQueryParams();
		const FCollisionResponseContainer NativeResponseContainer = BuildNativeResponseContainer();
		const FCollisionResponseContainer NativeMinResponseContainer = BuildNativeMinResponseContainer();

		ExpectCollisionQueryParamsParity(
			*TestRunner,
			TEXT("CollisionQueryParamsBehaviour query params"),
			ScriptQueryParams,
			NativeQueryParams,
			ExpectedActorId,
			ExpectedComponentId);
		ExpectComponentQueryParamsParity(
			*TestRunner,
			ScriptComponentQueryParams,
			NativeComponentQueryParams,
			ExpectedActorId,
			ExpectedComponentId);

		ASSERT_THAT(AreEqual(
			NativeObjectQueryParams.GetQueryBitfield64(),
			ScriptObjectQueryParams.GetQueryBitfield64(),
			TEXT("CollisionQueryParamsBehaviour should preserve the object-query bitfield")));
		ASSERT_THAT(AreEqual(
			NativeObjectQueryParams.GetObjectTypesToQuery(),
			ScriptObjectQueryParams.GetObjectTypesToQuery(),
			TEXT("CollisionQueryParamsBehaviour should preserve ObjectTypesToQuery")));
		ASSERT_THAT(AreEqual(
			NativeObjectQueryParams.IgnoreMask,
			ScriptObjectQueryParams.IgnoreMask,
			TEXT("CollisionQueryParamsBehaviour should preserve object-query IgnoreMask")));
		ASSERT_THAT(AreEqual(
			NativeObjectQueryParams.IsValid(),
			ScriptObjectQueryParams.IsValid(),
			TEXT("CollisionQueryParamsBehaviour should preserve object-query validity")));

		ASSERT_THAT(IsTrue(
			ScriptResponseContainer == NativeResponseContainer,
			TEXT("CollisionQueryParamsBehaviour should preserve the response container state")));
		ASSERT_THAT(AreEqual(
			NativeResponseContainer.GetResponse(ECC_Visibility),
			ScriptResponseContainer.GetResponse(ECC_Visibility),
			TEXT("CollisionQueryParamsBehaviour should preserve Visibility response")));
		ASSERT_THAT(AreEqual(
			NativeResponseContainer.GetResponse(ECC_Camera),
			ScriptResponseContainer.GetResponse(ECC_Camera),
			TEXT("CollisionQueryParamsBehaviour should preserve Camera response")));
		ASSERT_THAT(IsTrue(
			ScriptMinResponseContainer == NativeMinResponseContainer,
			TEXT("CollisionQueryParamsBehaviour should preserve CreateMinContainer results")));
		ASSERT_THAT(AreEqual(
			NativeMinResponseContainer.GetResponse(ECC_Visibility),
			ScriptMinResponseContainer.GetResponse(ECC_Visibility),
			TEXT("CollisionQueryParamsBehaviour should preserve min Visibility response")));
		ASSERT_THAT(AreEqual(
			NativeMinResponseContainer.GetResponse(ECC_Camera),
			ScriptMinResponseContainer.GetResponse(ECC_Camera),
			TEXT("CollisionQueryParamsBehaviour should preserve min Camera response")));
		ASSERT_THAT(AreEqual(
			NativeMinResponseContainer.GetResponse(ECC_WorldStatic),
			ScriptMinResponseContainer.GetResponse(ECC_WorldStatic),
			TEXT("CollisionQueryParamsBehaviour should preserve min WorldStatic response")));
	}

	void IgnoredActorAndComponentArrayOverloadsRoundTripIds()
	{

		const FString ScriptSource = TEXT(R"AS(
			int PopulateIgnoredArrayOverloads(
				AActor IgnoredActor,
				UPrimitiveComponent IgnoredComponent,
				FCollisionQueryParams& OutQueryParams,
				FComponentQueryParams& OutComponentQueryParams)
			{
				TArray<AActor> IgnoredActors;
				IgnoredActors.Add(IgnoredActor);

				TArray<UPrimitiveComponent> IgnoredComponents;
				IgnoredComponents.Add(IgnoredComponent);

				FCollisionQueryParams QueryParams;
				QueryParams.AddIgnoredActors(IgnoredActors);
				QueryParams.AddIgnoredComponents(IgnoredComponents);

				FComponentQueryParams ComponentQueryParams;
				ComponentQueryParams.AddIgnoredActors(IgnoredActors);
				ComponentQueryParams.AddIgnoredComponents(IgnoredComponents);

				OutQueryParams = QueryParams;
				OutComponentQueryParams = ComponentQueryParams;

				return QueryParams.GetIgnoredActors().Num() == 1
					&& QueryParams.GetIgnoredComponents().Num() == 1
					&& ComponentQueryParams.GetIgnoredActors().Num() == 1
					&& ComponentQueryParams.GetIgnoredComponents().Num() == 1 ? 0 : 1;
			}
			)AS");

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASCollisionParams_IgnoredArrayOverloads"), ScriptSource);
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Ignored actor and component array overload module should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		AActor* TestActor = NewObject<AActor>(GetTransientPackage(), NAME_None, RF_Transient);
		TStrongObjectPtr<AActor> ActorReference(TestActor);
		UBoxComponent* TestComponent = NewObject<UBoxComponent>(TestActor, NAME_None, RF_Transient);
		TStrongObjectPtr<UBoxComponent> ComponentReference(TestComponent);
		ASSERT_THAT(IsNotNull(TestActor, TEXT("Ignored actor and component array overload test should create a transient actor")));
		ASSERT_THAT(IsNotNull(TestComponent, TEXT("Ignored actor and component array overload test should create a transient primitive component")));
		if (TestActor == nullptr || TestComponent == nullptr)
		{
			return;
		}

		FCollisionQueryParams ScriptQueryParams;
		FComponentQueryParams ScriptComponentQueryParams;
		int32 ResultMask = INDEX_NONE;
		asIScriptModule& Module = ModuleScope.GetModule();
		if (!WorldCollisionExecuteIntFunction(
			*TestRunner,
			Module,
			TEXT("int PopulateIgnoredArrayOverloads(AActor IgnoredActor, UPrimitiveComponent IgnoredComponent, FCollisionQueryParams& OutQueryParams, FComponentQueryParams& OutComponentQueryParams)"),
			[this, TestActor, TestComponent, &ScriptQueryParams, &ScriptComponentQueryParams](asIScriptContext& Context)
			{
				return WorldCollisionSetArgObjectChecked(*TestRunner, Context, 0, TestActor, TEXT("PopulateIgnoredArrayOverloads"))
					&& WorldCollisionSetArgObjectChecked(*TestRunner, Context, 1, TestComponent, TEXT("PopulateIgnoredArrayOverloads"))
					&& WorldCollisionSetArgAddressChecked(*TestRunner, Context, 2, &ScriptQueryParams, TEXT("PopulateIgnoredArrayOverloads"))
					&& WorldCollisionSetArgAddressChecked(*TestRunner, Context, 3, &ScriptComponentQueryParams, TEXT("PopulateIgnoredArrayOverloads"));
			},
			TEXT("PopulateIgnoredArrayOverloads"),
			ResultMask))
		{
			return;
		}

		ASSERT_THAT(AreEqual(0, ResultMask, TEXT("Ignored actor and component array overloads should be callable from AngelScript")));

		const uint32 ExpectedActorId = TestActor->GetUniqueID();
		const uint32 ExpectedComponentId = TestComponent->GetUniqueID();
		ASSERT_THAT(IsTrue(ExpectSingleIgnoredId(
			*TestRunner,
			TEXT("Ignored actor array overload query params"),
			CopyIgnoredIds(ScriptQueryParams.GetIgnoredSourceObjects()),
			ExpectedActorId), TEXT("Ignored actor array overload query params should preserve the actor ID")));
		ASSERT_THAT(IsTrue(ExpectSingleIgnoredId(
			*TestRunner,
			TEXT("Ignored component array overload query params"),
			CopyIgnoredIds(ScriptQueryParams.GetIgnoredComponents()),
			ExpectedComponentId), TEXT("Ignored component array overload query params should preserve the component ID")));
		ASSERT_THAT(IsTrue(ExpectSingleIgnoredId(
			*TestRunner,
			TEXT("Ignored actor array overload component query params"),
			CopyIgnoredIds(ScriptComponentQueryParams.GetIgnoredSourceObjects()),
			ExpectedActorId), TEXT("Ignored actor array overload component query params should preserve the actor ID")));
		ASSERT_THAT(IsTrue(ExpectSingleIgnoredId(
			*TestRunner,
			TEXT("Ignored component array overload component query params"),
			CopyIgnoredIds(ScriptComponentQueryParams.GetIgnoredComponents()),
			ExpectedComponentId), TEXT("Ignored component array overload component query params should preserve the component ID")));
	}

	void ConstructorsDefaultsAssignmentsAndNamespaceHelpersDispatch()
	{

		const FString ScriptSource = TEXT(R"AS(
			int ExerciseCollisionParameterConstruction(
				AActor IgnoredActor,
				FCollisionQueryParams& OutDefaultQueryParams,
				FComponentQueryParams& OutDefaultComponentParams,
				FCollisionObjectQueryParams& OutDefaultObjectParams,
				FCollisionResponseContainer& OutDefaultResponseContainer)
			{
				FCollisionQueryParams QueryParams(FName("ConstructorQuery"), true, IgnoredActor);
				FCollisionQueryParams QueryCopy(QueryParams);
				FCollisionQueryParams QueryAssignment;
				QueryAssignment = QueryCopy;

				FCollisionEnabledMask EmptyMask;
				FCollisionEnabledMask QueryOnlyMask(ECollisionEnabled::QueryOnly);
				FComponentQueryParams ComponentQueryParams(FName("ConstructorComponent"), IgnoredActor, QueryOnlyMask);
				FComponentQueryParams ComponentCopy(ComponentQueryParams);
				FComponentQueryParams ComponentAssignment;
				ComponentAssignment = ComponentCopy;

				FCollisionResponseContainer ResponseContainer(ECollisionResponse::ECR_Ignore);
				ResponseContainer.SetResponse(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
				FCollisionResponseParams DefaultResponseParams;
				FCollisionResponseParams BlockResponseParams(ECollisionResponse::ECR_Block);
				FCollisionResponseParams ContainerResponseParams(ResponseContainer);

				FCollisionObjectQueryParams EmptyObjectParams;
				FCollisionObjectQueryParams ChannelObjectParams(ECollisionChannel::ECC_WorldStatic);
				FCollisionObjectQueryParams AllObjects(ECollisionObjectQueryInitType::AllObjects);
				FCollisionObjectQueryParams AllStaticObjects(ECollisionObjectQueryInitType::AllStaticObjects);
				FCollisionObjectQueryParams AllDynamicObjects(ECollisionObjectQueryInitType::AllDynamicObjects);
				FCollisionObjectQueryParams BitfieldObjectParams(1);

				FCollisionQueryParams DefaultQueryParams = FCollisionQueryParams::DefaultQueryParam;
				FComponentQueryParams DefaultComponentParams = FComponentQueryParams::DefaultComponentQueryParams;
				FCollisionResponseParams DefaultResponseParam = FCollisionResponseParams::DefaultResponseParam;
				FCollisionObjectQueryParams DefaultObjectParams = FCollisionObjectQueryParams::DefaultObjectQueryParam;
				FCollisionResponseContainer DefaultResponseContainer = FCollisionResponseContainer::GetDefaultResponseContainer();
				OutDefaultQueryParams = DefaultQueryParams;
				OutDefaultComponentParams = DefaultComponentParams;
				OutDefaultObjectParams = DefaultObjectParams;
				OutDefaultResponseContainer = DefaultResponseContainer;

				const bool bAssignmentsPreservedValues =
					QueryAssignment.TraceTag == FName("ConstructorQuery")
					&& QueryAssignment.bTraceComplex
					&& QueryAssignment.GetIgnoredActors().Num() == 1
					&& ComponentAssignment.TraceTag == FName("ConstructorComponent")
					&& ComponentAssignment.ShapeCollisionMask.Bits == QueryOnlyMask.Bits
					&& ComponentAssignment.GetIgnoredActors().Num() == 1;
				const bool bQueryConstructorsAreUsable =
					EmptyMask.Bits == 0
					&& QueryOnlyMask.Bits != 0
					&& ChannelObjectParams.IsValid()
					&& AllObjects.IsValid()
					&& AllStaticObjects.IsValid()
					&& AllDynamicObjects.IsValid()
					&& BitfieldObjectParams.IsValid();
				const bool bNamespaceHelpersAreUsable =
					FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_WorldStatic)
					&& FCollisionObjectQueryParams::GetCollisionChannelFromOverlapFilter(EOverlapFilterOption::OverlapFilter_All) == ECollisionObjectQueryInitType::AllObjects
					&& DefaultResponseContainer.GetResponse(ECollisionChannel::ECC_Visibility) == FCollisionResponseContainer::GetDefaultResponseContainer().GetResponse(ECollisionChannel::ECC_Visibility);
				return bAssignmentsPreservedValues && bQueryConstructorsAreUsable && bNamespaceHelpersAreUsable ? 0 : 1;
			}
			)AS");

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASCollisionParams_ConstructorsDefaultsHelpers"), ScriptSource);
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Collision parameter constructors, defaults, assignments, and namespace helpers should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		AActor* TestActor = NewObject<AActor>(GetTransientPackage(), NAME_None, RF_Transient);
		TStrongObjectPtr<AActor> ActorReference(TestActor);
		ASSERT_THAT(IsNotNull(TestActor, TEXT("Collision parameter constructor test should create a transient actor")));
		if (TestActor == nullptr)
		{
			return;
		}

		FCollisionQueryParams ScriptDefaultQueryParams;
		FComponentQueryParams ScriptDefaultComponentParams;
		FCollisionObjectQueryParams ScriptDefaultObjectParams;
		FCollisionResponseContainer ScriptDefaultResponseContainer;
		int32 ResultMask = INDEX_NONE;
		asIScriptModule& Module = ModuleScope.GetModule();
		if (!WorldCollisionExecuteIntFunction(
			*TestRunner,
			Module,
			TEXT("int ExerciseCollisionParameterConstruction(AActor IgnoredActor, FCollisionQueryParams& OutDefaultQueryParams, FComponentQueryParams& OutDefaultComponentParams, FCollisionObjectQueryParams& OutDefaultObjectParams, FCollisionResponseContainer& OutDefaultResponseContainer)"),
			[this, TestActor, &ScriptDefaultQueryParams, &ScriptDefaultComponentParams, &ScriptDefaultObjectParams, &ScriptDefaultResponseContainer](asIScriptContext& Context)
			{
				return WorldCollisionSetArgObjectChecked(*TestRunner, Context, 0, TestActor, TEXT("ExerciseCollisionParameterConstruction"))
					&& WorldCollisionSetArgAddressChecked(*TestRunner, Context, 1, &ScriptDefaultQueryParams, TEXT("ExerciseCollisionParameterConstruction"))
					&& WorldCollisionSetArgAddressChecked(*TestRunner, Context, 2, &ScriptDefaultComponentParams, TEXT("ExerciseCollisionParameterConstruction"))
					&& WorldCollisionSetArgAddressChecked(*TestRunner, Context, 3, &ScriptDefaultObjectParams, TEXT("ExerciseCollisionParameterConstruction"))
					&& WorldCollisionSetArgAddressChecked(*TestRunner, Context, 4, &ScriptDefaultResponseContainer, TEXT("ExerciseCollisionParameterConstruction"));
			},
			TEXT("ExerciseCollisionParameterConstruction"),
			ResultMask))
		{
			return;
		}

		ASSERT_THAT(AreEqual(0, ResultMask, TEXT("Collision parameter constructors, defaults, assignments, and namespace helpers should dispatch successfully")));
		ASSERT_THAT(AreEqual(
			FCollisionQueryParams::DefaultQueryParam.TraceTag,
			ScriptDefaultQueryParams.TraceTag,
			TEXT("DefaultQueryParam should round-trip through its AngelScript namespace global")));
		ASSERT_THAT(AreEqual(
			CopyIgnoredIds(FCollisionQueryParams::DefaultQueryParam.GetIgnoredSourceObjects()),
			CopyIgnoredIds(ScriptDefaultQueryParams.GetIgnoredSourceObjects()),
			TEXT("DefaultQueryParam should preserve ignored actor IDs through its AngelScript namespace global")));
		ASSERT_THAT(AreEqual(
			FComponentQueryParams::DefaultComponentQueryParams.ShapeCollisionMask.Bits,
			ScriptDefaultComponentParams.ShapeCollisionMask.Bits,
			TEXT("DefaultComponentQueryParams should round-trip through its AngelScript namespace global")));
		ASSERT_THAT(AreEqual(
			CopyIgnoredIds(FComponentQueryParams::DefaultComponentQueryParams.GetIgnoredComponents()),
			CopyIgnoredIds(ScriptDefaultComponentParams.GetIgnoredComponents()),
			TEXT("DefaultComponentQueryParams should preserve ignored component IDs through its AngelScript namespace global")));
		ASSERT_THAT(AreEqual(
			FCollisionObjectQueryParams::DefaultObjectQueryParam.GetObjectTypesToQuery(),
			ScriptDefaultObjectParams.GetObjectTypesToQuery(),
			TEXT("DefaultObjectQueryParam should round-trip through its AngelScript namespace global")));
		ASSERT_THAT(IsTrue(
			ScriptDefaultResponseContainer == FCollisionResponseContainer::GetDefaultResponseContainer(),
			TEXT("GetDefaultResponseContainer should round-trip through its AngelScript namespace helper")));
	}

	void NoDiscardConstructorsWarnWhenTemporaryValuesAreUnused()
	{

		const FString ScriptSource = TEXT(R"AS(
			void ConstructUnusedCollisionParams(AActor IgnoredActor)
			{
				FCollisionQueryParams(FName("UnusedQuery"), false, IgnoredActor);
				FComponentQueryParams(FName("UnusedComponent"), IgnoredActor, FCollisionEnabledMask(ECollisionEnabled::QueryOnly));
			}
			)AS");

		// Original contract: exactly two nodiscard warnings; observe current compiler diagnostics below.
		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASCollisionParams_NoDiscardConstructors"), ScriptSource);
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Unused collision parameter constructor values should compile with nodiscard warnings")));
		if(ModuleScope.IsValid())
		{
			ASSERT_THAT(IsTrue(ExpectOriginalNoDiscardWarnings(*TestRunner,ModuleScope.GetModule(),2)));
		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.CollisionParamsBindingsCoverage.CollisionQueryParamsBehaviour", "[Bindings][CollisionParamsBindingsCoverage]")
{
	FBindFixture_RuntimeCollisionParamsBindingsCoverageTests_CollisionParamsBindingsCoverage_0 FixtureInstance;
	FixtureInstance.CollisionQueryParamsBehaviour();
}
TEST_CASE("AngelscriptBind.Bindings.CollisionParamsBindingsCoverage.IgnoredActorAndComponentArrayOverloadsRoundTripIds", "[Bindings][CollisionParamsBindingsCoverage]")
{
	FBindFixture_RuntimeCollisionParamsBindingsCoverageTests_CollisionParamsBindingsCoverage_0 FixtureInstance;
	FixtureInstance.IgnoredActorAndComponentArrayOverloadsRoundTripIds();
}
TEST_CASE("AngelscriptBind.Bindings.CollisionParamsBindingsCoverage.ConstructorsDefaultsAssignmentsAndNamespaceHelpersDispatch", "[Bindings][CollisionParamsBindingsCoverage]")
{
	FBindFixture_RuntimeCollisionParamsBindingsCoverageTests_CollisionParamsBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ConstructorsDefaultsAssignmentsAndNamespaceHelpersDispatch();
}
TEST_CASE("AngelscriptBind.Bindings.CollisionParamsBindingsCoverage.NoDiscardConstructorsWarnWhenTemporaryValuesAreUnused", "[Bindings][CollisionParamsBindingsCoverage]")
{
	FBindFixture_RuntimeCollisionParamsBindingsCoverageTests_CollisionParamsBindingsCoverage_0 FixtureInstance;
	FixtureInstance.NoDiscardConstructorsWarnWhenTemporaryValuesAreUnused();
}

#endif
