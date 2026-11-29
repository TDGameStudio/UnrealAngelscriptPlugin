#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Engine/CollisionProfile.h"
#include "Engine/EngineTypes.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeCollisionProfileBindingsCoverageTests_CollisionProfileBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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

public:
	void ObjectTypeConversion()
	{

		// Compute native baselines
		UCollisionProfile* CP = UCollisionProfile::Get();
		if (!TestRunner->TestNotNull(TEXT("CollisionProfile singleton should be available"), CP))
		{
			return;
		}

		const int32 WorldStaticObjType = static_cast<int32>(CP->ConvertToObjectType(ECC_WorldStatic));
		const int32 WorldDynamicObjType = static_cast<int32>(CP->ConvertToObjectType(ECC_WorldDynamic));
		const int32 WorldStaticChannel = static_cast<int32>(ECC_WorldStatic);
		const int32 WorldDynamicChannel = static_cast<int32>(ECC_WorldDynamic);

		FString ObjectTypeConversionSource = TEXT(R"AS(
			int ObjType_WorldStatic()
			{
				return int(UCollisionProfile::ConvertToObjectType(ECollisionChannel::ECC_WorldStatic));
			}

			int ObjType_WorldDynamic()
			{
				return int(UCollisionProfile::ConvertToObjectType(ECollisionChannel::ECC_WorldDynamic));
			}

			int ObjType_WorldStaticRoundTrip()
			{
				return int(UCollisionProfile::ConvertToCollisionChannel(false, $WORLD_STATIC_OBJ_TYPE$));
			}

			int ObjType_WorldDynamicRoundTrip()
			{
				return int(UCollisionProfile::ConvertToCollisionChannel(false, $WORLD_DYNAMIC_OBJ_TYPE$));
			}
			)AS");

		ObjectTypeConversionSource.ReplaceInline(TEXT("$WORLD_STATIC_OBJ_TYPE$"), *LexToString(WorldStaticObjType));
		ObjectTypeConversionSource.ReplaceInline(TEXT("$WORLD_DYNAMIC_OBJ_TYPE$"), *LexToString(WorldDynamicObjType));

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASCollisionProfile_ObjType"), ObjectTypeConversionSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M, TEXT("int ObjType_WorldStatic()"), TEXT("ConvertToObjectType(WorldStatic) should match native baseline"), WorldStaticObjType),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M, TEXT("int ObjType_WorldDynamic()"), TEXT("ConvertToObjectType(WorldDynamic) should match native baseline"), WorldDynamicObjType),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M, TEXT("int ObjType_WorldStaticRoundTrip()"), TEXT("WorldStatic object type should round-trip back to ECC_WorldStatic"), WorldStaticChannel),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M, TEXT("int ObjType_WorldDynamicRoundTrip()"), TEXT("WorldDynamic object type should round-trip back to ECC_WorldDynamic"), WorldDynamicChannel),
			TEXT("ExpectGlobalInt should pass")));
	}

	void TraceTypeConversion()
	{

		// Compute native baselines
		UCollisionProfile* CP = UCollisionProfile::Get();
		if (!TestRunner->TestNotNull(TEXT("CollisionProfile singleton should be available"), CP))
		{
			return;
		}

		const int32 VisibilityTraceType = static_cast<int32>(CP->ConvertToTraceType(ECC_Visibility));
		const int32 CameraTraceType = static_cast<int32>(CP->ConvertToTraceType(ECC_Camera));
		const int32 VisibilityChannel = static_cast<int32>(ECC_Visibility);
		const int32 CameraChannel = static_cast<int32>(ECC_Camera);
		const int32 WorldStaticChannel = static_cast<int32>(ECC_WorldStatic);

		FString TraceTypeConversionSource = TEXT(R"AS(
			int TraceType_Visibility()
			{
				return int(UCollisionProfile::ConvertToTraceType(ECollisionChannel::ECC_Visibility));
			}

			int TraceType_Camera()
			{
				return int(UCollisionProfile::ConvertToTraceType(ECollisionChannel::ECC_Camera));
			}

			int TraceType_VisibilityRoundTrip()
			{
				return int(UCollisionProfile::ConvertToCollisionChannel(true, $VISIBILITY_TRACE_TYPE$));
			}

			int TraceType_CameraRoundTrip()
			{
				return int(UCollisionProfile::ConvertToCollisionChannel(true, $CAMERA_TRACE_TYPE$));
			}

			int Composite_ObjTypeRoundTrip()
			{
				return int(UCollisionProfile::ConvertToCollisionChannel(false, int(UCollisionProfile::ConvertToObjectType(ECollisionChannel::ECC_WorldStatic))));
			}

			int Composite_TraceTypeRoundTrip()
			{
				return int(UCollisionProfile::ConvertToCollisionChannel(true, int(UCollisionProfile::ConvertToTraceType(ECollisionChannel::ECC_Visibility))));
			}
			)AS");

		TraceTypeConversionSource.ReplaceInline(TEXT("$VISIBILITY_TRACE_TYPE$"), *LexToString(VisibilityTraceType));
		TraceTypeConversionSource.ReplaceInline(TEXT("$CAMERA_TRACE_TYPE$"), *LexToString(CameraTraceType));

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASCollisionProfile_TraceType"), TraceTypeConversionSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M, TEXT("int TraceType_Visibility()"), TEXT("ConvertToTraceType(Visibility) should match native baseline"), VisibilityTraceType),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M, TEXT("int TraceType_Camera()"), TEXT("ConvertToTraceType(Camera) should match native baseline"), CameraTraceType),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M, TEXT("int TraceType_VisibilityRoundTrip()"), TEXT("Visibility trace type should round-trip back to ECC_Visibility"), VisibilityChannel),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M, TEXT("int TraceType_CameraRoundTrip()"), TEXT("Camera trace type should round-trip back to ECC_Camera"), CameraChannel),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M, TEXT("int Composite_ObjTypeRoundTrip()"), TEXT("Composite WorldStatic object-type round-trip should return ECC_WorldStatic"), WorldStaticChannel),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M, TEXT("int Composite_TraceTypeRoundTrip()"), TEXT("Composite Visibility trace-type round-trip should return ECC_Visibility"), VisibilityChannel),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.CollisionProfileBindingsCoverage.ObjectTypeConversion", "[Bindings][CollisionProfileBindingsCoverage]")
{
	FBindFixture_RuntimeCollisionProfileBindingsCoverageTests_CollisionProfileBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ObjectTypeConversion();
}
TEST_CASE("AngelscriptBind.Bindings.CollisionProfileBindingsCoverage.TraceTypeConversion", "[Bindings][CollisionProfileBindingsCoverage]")
{
	FBindFixture_RuntimeCollisionProfileBindingsCoverageTests_CollisionProfileBindingsCoverage_0 FixtureInstance;
	FixtureInstance.TraceTypeConversion();
}

#endif
