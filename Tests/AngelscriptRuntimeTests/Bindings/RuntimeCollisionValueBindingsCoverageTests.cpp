#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Components/BoxComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeCollisionValueBindingsCoverageTests_CollisionValueBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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

    class FNativeCollisionResultInvoker
    {
        FAutomationTestBase& Test;
        FAngelscriptEngine* Owner=nullptr;
        asIScriptContext* Context=nullptr;
        asUINT NextArg=0;
        bool Valid=false;
    public:
        FNativeCollisionResultInvoker(FAutomationTestBase& InTest,asIScriptModule& Module,const TCHAR* Declaration):Test(InTest)
        {
            auto& SDK=*Module.GetEngine();Owner=FAngelscriptEngine::TryGetByScriptEngine(&SDK);
            if(!Test.TestNotNull(TEXT("Owning native collision-result Runtime SDK"),Owner))return;
            asIScriptFunction* Function=nullptr;
            for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
            {
                auto* Candidate=Module.GetFunctionByIndex(Index);
                if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"PopulateCollisionResults")==0)
                {if(!Test.TestNull(TEXT("Unique collision-result function"),Function))return;Function=Candidate;}
            }
            if(!Test.TestNotNull(Declaration,Function) || !Test.TestEqual(TEXT("Four original collision-result parameters"),Function->GetParamCount(),asUINT(4)) || !Test.TestEqual(TEXT("Original int32 mismatch mask return"),Function->GetReturnTypeId(),int32(asTYPEID_INT32)))return;
            const ANSICHAR* Types[]={"FHitResult","FOverlapResult","AActor","UPrimitiveComponent"};
            for(asUINT Index=0;Index<4;++Index)
            {
                int32 TypeId=0;asDWORD Flags=0;
                if(!Test.TestTrue(TEXT("Original collision-result parameter metadata"),Function->GetParam(Index,&TypeId,&Flags)>=0))return;
                auto* Info=SDK.GetTypeInfoById(TypeId);
                if(!Test.TestNotNull(TEXT("Native collision-result parameter type"),Info) || !Test.TestTrue(TEXT("Exact native collision-result parameter identity"),FCStringAnsi::Strcmp(Info->GetName(),Types[Index])==0) || !Test.TestTrue(TEXT("Two mutable native references then two UObject values"),Index<2?(Flags&asTM_INOUTREF)==asTM_INOUTREF:!(Flags&asTM_INOUTREF)))return;
            }
            FAngelscriptEngineScope Scope(*Owner);Context=SDK.CreateContext();
            if(Test.TestNotNull(TEXT("Create native collision-result context"),Context))Valid=Test.TestEqual(TEXT("Prepare original collision-result function"),Context->Prepare(Function),int32(asSUCCESS));
        }
        ~FNativeCollisionResultInvoker(){if(Context){FAngelscriptEngineScope Scope(*Owner);Context->Release();}}
        FNativeCollisionResultInvoker(const FNativeCollisionResultInvoker&)=delete;
        FNativeCollisionResultInvoker& operator=(const FNativeCollisionResultInvoker&)=delete;
        bool IsValid()const{return Valid;}
        template<typename T> void AddArgRef(T& Value)
        {
            if(!Valid)return;FAngelscriptEngineScope Scope(*Owner);
            Valid=Test.TestTrue(TEXT("Only first two parameters accept native references"),NextArg<2) && Test.TestEqual(TEXT("Borrow original native collision result"),Context->SetArgAddress(NextArg++,&Value),int32(asSUCCESS));
        }
        void AddArgObject(UObject* Value)
        {
            if(!Valid)return;FAngelscriptEngineScope Scope(*Owner);
            Valid=Test.TestTrue(TEXT("Only final two parameters accept original UObject inputs"),NextArg>=2 && NextArg<4) && Test.TestEqual(TEXT("Set original collision-result object"),Context->SetArgObject(NextArg++,Value),int32(asSUCCESS));
        }
        template<typename T> T CallAndReturn(T Fallback)
        {
            static_assert(std::is_same_v<T,int32>);if(!Valid || !Test.TestEqual(TEXT("Supply all four original collision-result arguments"),NextArg,asUINT(4)))return Fallback;
            FAngelscriptEngineScope Scope(*Owner);
            if(!Test.TestEqual(TEXT("Execute original collision-result script"),Context->Execute(),int32(asEXECUTION_FINISHED)))return Fallback;
            return static_cast<T>(Context->GetReturnDWord());
        }
    };

public:
	void CollisionShape()
	{

		const FString CollisionShapeSource = TEXT(R"AS(
			bool MatchesVector(const FVector InValue, const float X, const float Y, const float Z)
			{
				return InValue.X == X && InValue.Y == Y && InValue.Z == Z;
			}

			int Shape_DefaultIsLine()
			{
				FCollisionShape Shape;
				return (Shape.IsLine() && Shape.IsNearlyZero() && MatchesVector(Shape.GetExtent(), 0.0f, 0.0f, 0.0f)) ? 1 : 0;
			}

			int Shape_SetBox()
			{
				FCollisionShape Shape;
				Shape.SetBox(FVector(10.0f, 20.0f, 30.0f));
				return (Shape.IsBox() && MatchesVector(Shape.GetBox(), 10.0f, 20.0f, 30.0f) && MatchesVector(Shape.GetExtent(), 10.0f, 20.0f, 30.0f)) ? 1 : 0;
			}

			int Shape_SetSphere()
			{
				FCollisionShape Shape;
				Shape.SetSphere(15.0f);
				return (Shape.IsSphere() && Shape.GetSphereRadius() == 15.0f) ? 1 : 0;
			}

			int Shape_SetCapsule()
			{
				FCollisionShape Shape;
				Shape.SetCapsule(7.0f, 12.0f);
				return (Shape.IsCapsule() && Shape.GetCapsuleRadius() == 7.0f && Shape.GetCapsuleHalfHeight() == 12.0f) ? 1 : 0;
			}

			int Shape_MakeBox()
			{
				FCollisionShape BoxFactory = FCollisionShape::MakeBox(FVector(10.0f, 20.0f, 30.0f));
				return (BoxFactory.IsBox() && MatchesVector(BoxFactory.GetBox(), 10.0f, 20.0f, 30.0f)) ? 1 : 0;
			}

			int Shape_MakeSphere()
			{
				FCollisionShape SphereFactory = FCollisionShape::MakeSphere(15.0f);
				return (SphereFactory.IsSphere() && SphereFactory.GetSphereRadius() == 15.0f) ? 1 : 0;
			}

			int Shape_MakeCapsule()
			{
				FCollisionShape CapsuleFactory = FCollisionShape::MakeCapsule(7.0f, 12.0f);
				return (CapsuleFactory.IsCapsule() && CapsuleFactory.GetCapsuleRadius() == 7.0f && CapsuleFactory.GetCapsuleHalfHeight() == 12.0f) ? 1 : 0;
			}

			int Shape_MinExtents()
			{
				return (FCollisionShape::MinBoxExtent() > 0.0f
				&& FCollisionShape::MinSphereRadius() > 0.0f
				&& FCollisionShape::MinCapsuleRadius() > 0.0f
				&& FCollisionShape::MinCapsuleAxisHalfHeight() > 0.0f) ? 1 : 0;
			}
			)AS");

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASCollisionValue_CollisionShape"), CollisionShapeSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M, TEXT("int Shape_DefaultIsLine()"), TEXT("default FCollisionShape should be line with zero extent"), 1), TEXT("default FCollisionShape should be line with zero extent")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M, TEXT("int Shape_SetBox()"), TEXT("SetBox should configure box shape with correct extents"), 1), TEXT("SetBox should configure box shape with correct extents")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M, TEXT("int Shape_SetSphere()"), TEXT("SetSphere should configure sphere shape with correct radius"), 1), TEXT("SetSphere should configure sphere shape with correct radius")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M, TEXT("int Shape_SetCapsule()"), TEXT("SetCapsule should configure capsule with correct radius and half-height"), 1), TEXT("SetCapsule should configure capsule with correct radius and half-height")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M, TEXT("int Shape_MakeBox()"), TEXT("MakeBox factory should produce a valid box shape"), 1), TEXT("MakeBox factory should produce a valid box shape")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M, TEXT("int Shape_MakeSphere()"), TEXT("MakeSphere factory should produce a valid sphere shape"), 1), TEXT("MakeSphere factory should produce a valid sphere shape")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M, TEXT("int Shape_MakeCapsule()"), TEXT("MakeCapsule factory should produce a valid capsule shape"), 1), TEXT("MakeCapsule factory should produce a valid capsule shape")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M, TEXT("int Shape_MinExtents()"), TEXT("min-extent queries should all return positive values"), 1), TEXT("min-extent queries should all return positive values")));
	}

	void CollisionResultAccessors()
	{

		const FString CollisionResultAccessorsSource = TEXT(R"AS(
			bool MatchesVector(const FVector InValue, const float X, const float Y, const float Z)
			{
				return InValue.X == X && InValue.Y == Y && InValue.Z == Z;
			}

			int PopulateCollisionResults(FHitResult& OutHit, FOverlapResult& OutOverlap, AActor ExpectedActor, UPrimitiveComponent ExpectedComponent)
			{
				int MismatchMask = 0;

				OutHit = FHitResult(FVector(-1.0f, 0.0f, 0.0f), FVector(1.0f, 0.0f, 0.0f));
				OutHit.FaceIndex = 1;
				OutHit.ElementIndex = 2;
				OutHit.Item = 3;
				OutHit.MyItem = 4;
				OutHit.TraceStart = FVector(-2.0f, 1.0f, 0.0f);
				OutHit.TraceEnd = FVector(3.0f, 4.0f, 5.0f);
				OutHit.ImpactPoint = FVector(6.0f, 7.0f, 8.0f);
				OutHit.ImpactNormal = FVector(0.0f, 0.0f, 1.0f);
				OutHit.BoneName = FName("Bone");
				OutHit.MyBoneName = FName("MyBone");

				if (OutHit.FaceIndex != 1)
				{
					MismatchMask |= 1;
				}
				if (OutHit.ElementIndex != 2)
				{
					MismatchMask |= 2;
				}
				if (OutHit.Item != 3)
				{
					MismatchMask |= 4;
				}
				if (OutHit.MyItem != 4)
				{
					MismatchMask |= 8;
				}
				if (!MatchesVector(OutHit.TraceStart, -2.0f, 1.0f, 0.0f))
				{
					MismatchMask |= 16;
				}
				if (!MatchesVector(OutHit.TraceEnd, 3.0f, 4.0f, 5.0f))
				{
					MismatchMask |= 32;
				}
				if (!MatchesVector(OutHit.ImpactPoint, 6.0f, 7.0f, 8.0f))
				{
					MismatchMask |= 64;
				}
				if (!MatchesVector(OutHit.ImpactNormal, 0.0f, 0.0f, 1.0f))
				{
					MismatchMask |= 128;
				}
				if (OutHit.BoneName != FName("Bone"))
				{
					MismatchMask |= 256;
				}
				if (OutHit.MyBoneName != FName("MyBone"))
				{
					MismatchMask |= 512;
				}

				OutOverlap.ItemIndex = 9;
				OutOverlap.SetActor(ExpectedActor);
				OutOverlap.SetComponent(ExpectedComponent);
				OutOverlap.SetBlockingHit(true);

				if (OutOverlap.GetActor() != ExpectedActor)
				{
					MismatchMask |= 1024;
				}
				if (OutOverlap.GetComponent() != ExpectedComponent)
				{
					MismatchMask |= 2048;
				}
				if (!OutOverlap.GetbBlockingHit())
				{
					MismatchMask |= 4096;
				}
				if (OutOverlap.ItemIndex != 9)
				{
					MismatchMask |= 8192;
				}

				OutOverlap.SetBlockingHit(false);
				if (OutOverlap.GetbBlockingHit())
				{
					MismatchMask |= 16384;
				}

				return MismatchMask;
			}
			)AS");

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASCollisionValue_CollisionResultAccessors"), CollisionResultAccessorsSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		AActor* TestActor = NewObject<AActor>(GetTransientPackage(), NAME_None, RF_Transient);
		UBoxComponent* TestComponent = NewObject<UBoxComponent>(TestActor, NAME_None, RF_Transient);
		if (!TestRunner->TestNotNull(TEXT("CollisionResultAccessors should create a transient actor"), TestActor) ||
			!TestRunner->TestNotNull(TEXT("CollisionResultAccessors should create a transient primitive component"), TestComponent))
		{
			return;
		}

		TStrongObjectPtr<AActor> ActorReference(TestActor);
		TStrongObjectPtr<UBoxComponent> ComponentReference(TestComponent);

		FHitResult ScriptHit(FVector::ZeroVector, FVector::ZeroVector);
		FOverlapResult ScriptOverlap;

		// Use FASGlobalFunctionInvoker with AddArgRef/AddArgObject for parameterised call
		FNativeCollisionResultInvoker Invoker(*TestRunner, M,
			TEXT("int PopulateCollisionResults(FHitResult&, FOverlapResult&, AActor, UPrimitiveComponent)"));
		if (!Invoker.IsValid()) return;

		Invoker.AddArgRef(ScriptHit);
		Invoker.AddArgRef(ScriptOverlap);
		Invoker.AddArgObject(TestActor);
		Invoker.AddArgObject(TestComponent);

		const int32 ResultMask = Invoker.CallAndReturn<int32>(INDEX_NONE);

		ASSERT_THAT(AreEqual(0, ResultMask, TEXT("CollisionResultAccessors should preserve script-side round-trip checks")));
		ASSERT_THAT(AreEqual(1, ScriptHit.FaceIndex, TEXT("CollisionResultAccessors should write FaceIndex into native FHitResult state")));
		ASSERT_THAT(AreEqual(static_cast<uint8>(2), ScriptHit.ElementIndex, TEXT("CollisionResultAccessors should write ElementIndex into native FHitResult state")));
		ASSERT_THAT(AreEqual(3, ScriptHit.Item, TEXT("CollisionResultAccessors should write Item into native FHitResult state")));
		ASSERT_THAT(AreEqual(4, ScriptHit.MyItem, TEXT("CollisionResultAccessors should write MyItem into native FHitResult state")));
		ASSERT_THAT(IsTrue(ScriptHit.TraceStart.Equals(FVector(-2.0f, 1.0f, 0.0f)), TEXT("CollisionResultAccessors should write TraceStart into native FHitResult state")));
		ASSERT_THAT(IsTrue(ScriptHit.TraceEnd.Equals(FVector(3.0f, 4.0f, 5.0f)), TEXT("CollisionResultAccessors should write TraceEnd into native FHitResult state")));
		ASSERT_THAT(IsTrue(ScriptHit.ImpactPoint.Equals(FVector(6.0f, 7.0f, 8.0f)), TEXT("CollisionResultAccessors should write ImpactPoint into native FHitResult state")));
		ASSERT_THAT(IsTrue(ScriptHit.ImpactNormal.Equals(FVector(0.0f, 0.0f, 1.0f)), TEXT("CollisionResultAccessors should write ImpactNormal into native FHitResult state")));
		ASSERT_THAT(AreEqual(FName(TEXT("Bone")), ScriptHit.BoneName, TEXT("CollisionResultAccessors should write BoneName into native FHitResult state")));
		ASSERT_THAT(AreEqual(FName(TEXT("MyBone")), ScriptHit.MyBoneName, TEXT("CollisionResultAccessors should write MyBoneName into native FHitResult state")));
		ASSERT_THAT(AreEqual(9, ScriptOverlap.ItemIndex, TEXT("CollisionResultAccessors should write ItemIndex into native FOverlapResult state")));
		ASSERT_THAT(AreEqual(TestActor, ScriptOverlap.GetActor(), TEXT("CollisionResultAccessors should round-trip actor handle through native FOverlapResult state")));
		ASSERT_THAT(AreEqual(static_cast<UPrimitiveComponent*>(TestComponent), ScriptOverlap.GetComponent(), TEXT("CollisionResultAccessors should round-trip component handle through native FOverlapResult state")));
		ASSERT_THAT(IsFalse(ScriptOverlap.bBlockingHit, TEXT("CollisionResultAccessors should leave bBlockingHit cleared after final SetBlockingHit(false)")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.CollisionValueBindingsCoverage.CollisionShape", "[Bindings][CollisionValueBindingsCoverage]")
{
	FBindFixture_RuntimeCollisionValueBindingsCoverageTests_CollisionValueBindingsCoverage_0 FixtureInstance;
	FixtureInstance.CollisionShape();
}
TEST_CASE("AngelscriptBind.Bindings.CollisionValueBindingsCoverage.CollisionResultAccessors", "[Bindings][CollisionValueBindingsCoverage]")
{
	FBindFixture_RuntimeCollisionValueBindingsCoverageTests_CollisionValueBindingsCoverage_0 FixtureInstance;
	FixtureInstance.CollisionResultAccessors();
}

#endif
