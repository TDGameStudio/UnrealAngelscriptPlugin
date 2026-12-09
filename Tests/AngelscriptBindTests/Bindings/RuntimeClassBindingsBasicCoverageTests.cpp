#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeClassBindingsBasicCoverageTests_ClassBindingsBasicCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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

	bool VerifyClassLookup(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASClass_Lookup"), TEXT(R"AS(
			int FindClass_NotNull()
			{
				UClass C = FindClass("AActor");
				return (C == null) ? 0 : 1;
			}

			int FindClass_MissingIsNull()
			{
				UClass C = FindClass("DefinitelyNotAClass_xyz_42");
				return (C == null) ? 1 : 0;
			}

			int GetAllClasses_NonEmpty()
			{
				TArray<UClass> All;
				GetAllClasses(All);
				return (All.Num() > 0) ? 1 : 0;
			}

			int GetAllClasses_ContainsActor()
			{
				UClass ActorClass = FindClass("AActor");
				TArray<UClass> All;
				GetAllClasses(All);
				for (UClass C : All)
				{
					if (C == ActorClass)
					{
						return 1;
					}
				}
				return 0;
			}

			int IsChildOf_ChildToParent()
			{
				UClass Camera = ACameraActor::StaticClass();
				UClass Actor = AActor::StaticClass();
				return Camera.IsChildOf(Actor) ? 1 : 0;
			}

			int IsChildOf_ParentToChildFalse()
			{
				UClass Camera = ACameraActor::StaticClass();
				UClass Actor = AActor::StaticClass();
				return Actor.IsChildOf(Camera) ? 1 : 0;
			}

			int GetSuperClass_CameraIsActor()
			{
				UClass Camera = ACameraActor::StaticClass();
				return (Camera.GetSuperClass() == AActor::StaticClass()) ? 1 : 0;
			}

			int GetSuperClass_ActorNotNull()
			{
				UClass Actor = AActor::StaticClass();
				return (Actor.GetSuperClass() != null) ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int FindClass_NotNull()"),         TEXT("FindClass(AActor) should not be null"),               1 },
			{ TEXT("int FindClass_MissingIsNull()"),    TEXT("FindClass on missing name should return null"),       1 },
			{ TEXT("int GetAllClasses_NonEmpty()"),     TEXT("GetAllClasses should populate at least one entry"),    1 },
			{ TEXT("int GetAllClasses_ContainsActor()"),TEXT("GetAllClasses should include AActor"),                  1 },
			{ TEXT("int IsChildOf_ChildToParent()"),    TEXT("ACameraActor should be child of AActor"),              1 },
			{ TEXT("int IsChildOf_ParentToChildFalse()"),TEXT("AActor should NOT be child of ACameraActor"),         0 },
			{ TEXT("int GetSuperClass_CameraIsActor()"),TEXT("ACameraActor.GetSuperClass() should be AActor"),       1 },
			{ TEXT("int GetSuperClass_ActorNotNull()"), TEXT("AActor.GetSuperClass() should not be null"),           1 },
		};
		return ExpectGlobalInts(Test, Module,  Cases);
	}

	bool VerifyTSubclassOf(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASClass_TSubclassOf"), TEXT(R"AS(
			TSubclassOf<AActor> EchoSubclass(TSubclassOf<AActor> Value)
			{
				return Value;
			}

			UClass EchoSubclassClass(TSubclassOf<AActor> Value)
			{
				return Value;
			}

			int Empty_IsValid()
			{
				TSubclassOf<AActor> S;
				return S.IsValid() ? 1 : 0;
			}

			int Empty_GetIsNull()
			{
				TSubclassOf<AActor> S;
				return (S.Get() == null) ? 1 : 0;
			}

			int AssignActor_IsValid()
			{
				TSubclassOf<AActor> S;
				S = AActor::StaticClass();
				return S.IsValid() ? 1 : 0;
			}

			int AssignActor_GetMatch()
			{
				TSubclassOf<AActor> S;
				S = AActor::StaticClass();
				return (S.Get() == AActor::StaticClass()) ? 1 : 0;
			}

			int AssignActor_OpEqualsClass()
			{
				TSubclassOf<AActor> S;
				S = AActor::StaticClass();
				return (S == AActor::StaticClass()) ? 1 : 0;
			}

			int ImplicitFromClassArg_OpEquals()
			{
				TSubclassOf<AActor> R = EchoSubclass(AActor::StaticClass());
				return (R == AActor::StaticClass()) ? 1 : 0;
			}

			int ImplicitClassArg_RoundTrip()
			{
				UClass R = EchoSubclassClass(ACameraActor::StaticClass());
				return (R == ACameraActor::StaticClass()) ? 1 : 0;
			}

			int Narrowed_CopyOpEquals()
			{
				TSubclassOf<AActor> N = ACameraActor::StaticClass();
				TSubclassOf<AActor> Copy = N;
				return (Copy == ACameraActor::StaticClass()) ? 1 : 0;
			}

			int GetDefaultObject_IsValid()
			{
				TSubclassOf<AActor> N = ACameraActor::StaticClass();
				AActor D = N.GetDefaultObject();
				return IsValid(D) ? 1 : 0;
			}

			int GetDefaultObject_IsACameraActor()
			{
				TSubclassOf<AActor> N = ACameraActor::StaticClass();
				AActor D = N.GetDefaultObject();
				return D.IsA(ACameraActor::StaticClass()) ? 1 : 0;
			}

			int Array_LiteralNum()
			{
				TArray<TSubclassOf<AActor>> H;
				H.Add(AActor::StaticClass());
				H.Add(ACameraActor::StaticClass());
				return H.Num();
			}

			int Array_LiteralIndex()
			{
				TArray<TSubclassOf<AActor>> H;
				H.Add(AActor::StaticClass());
				H.Add(ACameraActor::StaticClass());
				return (H[1] == ACameraActor::StaticClass()) ? 1 : 0;
			}

			int IsChildOf_CameraToActor()
			{
				TSubclassOf<AActor> S = ACameraActor::StaticClass();
				return S.IsChildOf(AActor::StaticClass()) ? 1 : 0;
			}

			int IsChildOf_ActorToCameraFalse()
			{
				TSubclassOf<AActor> S = AActor::StaticClass();
				return S.IsChildOf(ACameraActor::StaticClass()) ? 1 : 0;
			}

			int OpEquals_TwoSubclassOf()
			{
				TSubclassOf<AActor> A = AActor::StaticClass();
				TSubclassOf<AActor> B = AActor::StaticClass();
				return (A == B) ? 1 : 0;
			}

			int SetKey_Contains()
			{
				TSet<TSubclassOf<AActor>> S;
				S.Add(AActor::StaticClass());
				S.Add(ACameraActor::StaticClass());
				return S.Contains(ACameraActor::StaticClass()) ? 1 : 0;
			}

			int MapKey_FindValue()
			{
				TMap<TSubclassOf<AActor>, int> M;
				M.Add(AActor::StaticClass(), 42);
				M.Add(ACameraActor::StaticClass(), 99);
				int Value = 0;
				if (M.Find(ACameraActor::StaticClass(), Value))
				{
					return Value;
				}
				return 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int Empty_IsValid()"),                TEXT("Empty TSubclassOf should not be valid"),                  0 },
			{ TEXT("int Empty_GetIsNull()"),               TEXT("Empty TSubclassOf.Get() should be null"),                  1 },
			{ TEXT("int AssignActor_IsValid()"),           TEXT("Assign(AActor) should make TSubclassOf valid"),            1 },
			{ TEXT("int AssignActor_GetMatch()"),          TEXT("Assign(AActor).Get() should equal AActor::StaticClass()"), 1 },
			{ TEXT("int AssignActor_OpEqualsClass()"),     TEXT("opEquals should compare TSubclassOf with raw UClass"),     1 },
			{ TEXT("int ImplicitFromClassArg_OpEquals()"), TEXT("Implicit conversion from UClass arg should round-trip"),   1 },
			{ TEXT("int ImplicitClassArg_RoundTrip()"),    TEXT("TSubclassOf -> UClass arg should round-trip"),             1 },
			{ TEXT("int Narrowed_CopyOpEquals()"),         TEXT("Copy ctor should preserve narrowed class"),                1 },
			{ TEXT("int GetDefaultObject_IsValid()"),      TEXT("GetDefaultObject of camera class should be valid"),        1 },
			{ TEXT("int GetDefaultObject_IsACameraActor()"),TEXT("GetDefaultObject should be a ACameraActor"),                1 },
			{ TEXT("int Array_LiteralNum()"),              TEXT("TArray<TSubclassOf<AActor>> Num after Add x2 should be 2"), 2 },
			{ TEXT("int Array_LiteralIndex()"),            TEXT("Array index access should preserve narrowed class"),       1 },
			{ TEXT("int IsChildOf_CameraToActor()"),       TEXT("TSubclassOf(Camera).IsChildOf(Actor) should be true"),     1 },
			{ TEXT("int IsChildOf_ActorToCameraFalse()"),  TEXT("TSubclassOf(Actor).IsChildOf(Camera) should be false"),    0 },
			{ TEXT("int OpEquals_TwoSubclassOf()"),        TEXT("Two TSubclassOf with same class should be equal"),          1 },
			{ TEXT("int SetKey_Contains()"),                TEXT("TSet<TSubclassOf<AActor>> should support Contains"),        1 },
			{ TEXT("int MapKey_FindValue()"),               TEXT("TMap<TSubclassOf<AActor>, int> should find value by key"),  99 },
		};
		return ExpectGlobalInts(Test, Module,  Cases);
	}

	bool VerifyTSoftClassPtr(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASClass_TSoftClassPtr"), TEXT(R"AS(
			TSoftClassPtr<AActor> EchoSoftClass(TSoftClassPtr<AActor> Value)
			{
				return Value;
			}

			UClass EchoSoftClassClass(TSoftClassPtr<AActor> Value)
			{
				return Value.Get();
			}

			int Empty_IsNull()
			{
				TSoftClassPtr<AActor> S;
				return S.IsNull() ? 1 : 0;
			}

			int Empty_IsValid()
			{
				TSoftClassPtr<AActor> S;
				return S.IsValid() ? 1 : 0;
			}

			int Constructed_OpEquals()
			{
				TSoftClassPtr<AActor> S(AActor::StaticClass());
				return (S == AActor::StaticClass()) ? 1 : 0;
			}

			int Constructed_GetMatch()
			{
				TSoftClassPtr<AActor> S(AActor::StaticClass());
				return (S.Get() == AActor::StaticClass()) ? 1 : 0;
			}

			int Constructed_IsValid()
			{
				TSoftClassPtr<AActor> S(AActor::StaticClass());
				return S.IsValid() ? 1 : 0;
			}

			int Constructed_ToStringNonEmpty()
			{
				TSoftClassPtr<AActor> S(AActor::StaticClass());
				return S.ToString().IsEmpty() ? 0 : 1;
			}

			int ImplicitArg_OpEquals()
			{
				TSoftClassPtr<AActor> R = EchoSoftClass(TSoftClassPtr<AActor>(AActor::StaticClass()));
				return (R == AActor::StaticClass()) ? 1 : 0;
			}

			int Echo_GetMatch()
			{
				UClass R = EchoSoftClassClass(TSoftClassPtr<AActor>(ACameraActor::StaticClass()));
				return (R == ACameraActor::StaticClass()) ? 1 : 0;
			}

			int Assigned_OpEquals()
			{
				TSoftClassPtr<AActor> A;
				A = AActor::StaticClass();
				return (A == AActor::StaticClass()) ? 1 : 0;
			}

			int Array_LiteralNum()
			{
				TArray<TSoftClassPtr<AActor>> H;
				H.Add(TSoftClassPtr<AActor>(AActor::StaticClass()));
				H.Add(TSoftClassPtr<AActor>(ACameraActor::StaticClass()));
				return H.Num();
			}

			int Array_LiteralIndex()
			{
				TArray<TSoftClassPtr<AActor>> H;
				H.Add(TSoftClassPtr<AActor>(AActor::StaticClass()));
				H.Add(TSoftClassPtr<AActor>(ACameraActor::StaticClass()));
				return (H[1] == ACameraActor::StaticClass()) ? 1 : 0;
			}

			int Reset_IsNull()
			{
				TSoftClassPtr<AActor> A(AActor::StaticClass());
				A.Reset();
				return A.IsNull() ? 1 : 0;
			}

			int FromTSubclassOf_Ctor()
			{
				TSubclassOf<AActor> Sub = AActor::StaticClass();
				TSoftClassPtr<AActor> S(Sub);
				return (S == AActor::StaticClass()) ? 1 : 0;
			}

			int FromTSubclassOf_Assign()
			{
				TSubclassOf<AActor> Sub = ACameraActor::StaticClass();
				TSoftClassPtr<AActor> S;
				S = Sub;
				return (S == ACameraActor::StaticClass()) ? 1 : 0;
			}

			int OpEquals_TSubclassOf()
			{
				TSubclassOf<AActor> Sub = AActor::StaticClass();
				TSoftClassPtr<AActor> S(AActor::StaticClass());
				return (S == Sub) ? 1 : 0;
			}

			int Get_ReturnsSubclassOf_IsValid()
			{
				TSoftClassPtr<AActor> S(AActor::StaticClass());
				TSubclassOf<AActor> G = S.Get();
				return G.IsValid() ? 1 : 0;
			}

			int ToSoftObjectPath_NonEmpty()
			{
				TSoftClassPtr<AActor> S(AActor::StaticClass());
				FSoftObjectPath P = S.ToSoftObjectPath();
				return P.ToString().IsEmpty() ? 0 : 1;
			}

			int GetAssetName_NonEmpty()
			{
				TSoftClassPtr<AActor> S(AActor::StaticClass());
				return S.GetAssetName().IsEmpty() ? 0 : 1;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int Empty_IsNull()"),               TEXT("Empty TSoftClassPtr should be null"),               1 },
			{ TEXT("int Empty_IsValid()"),               TEXT("Empty TSoftClassPtr should not be valid"),         0 },
			{ TEXT("int Constructed_OpEquals()"),        TEXT("Constructed TSoftClassPtr opEquals UClass"),        1 },
			{ TEXT("int Constructed_GetMatch()"),        TEXT("Constructed TSoftClassPtr.Get() should match"),     1 },
			{ TEXT("int Constructed_IsValid()"),         TEXT("Constructed TSoftClassPtr should be valid"),        1 },
			{ TEXT("int Constructed_ToStringNonEmpty()"),TEXT("Constructed ToString should not be empty"),         1 },
			{ TEXT("int ImplicitArg_OpEquals()"),        TEXT("Implicit construction in arg should round-trip"),   1 },
			{ TEXT("int Echo_GetMatch()"),               TEXT("Echo via .Get() should preserve narrowed class"),   1 },
			{ TEXT("int Assigned_OpEquals()"),           TEXT("opAssign(UClass) should make value equal"),         1 },
			{ TEXT("int Array_LiteralNum()"),            TEXT("TArray<TSoftClassPtr<AActor>> Num should be 2"),    2 },
			{ TEXT("int Array_LiteralIndex()"),          TEXT("Array element [1] should equal camera class"),       1 },
			{ TEXT("int Reset_IsNull()"),                TEXT("Reset should make TSoftClassPtr null"),              1 },
			{ TEXT("int FromTSubclassOf_Ctor()"),        TEXT("TSoftClassPtr from TSubclassOf ctor should match"), 1 },
			{ TEXT("int FromTSubclassOf_Assign()"),      TEXT("TSoftClassPtr = TSubclassOf should match"),         1 },
			{ TEXT("int OpEquals_TSubclassOf()"),         TEXT("TSoftClassPtr == TSubclassOf should be true"),      1 },
			{ TEXT("int Get_ReturnsSubclassOf_IsValid()"),TEXT("TSoftClassPtr.Get() as TSubclassOf should be valid"), 1 },
			{ TEXT("int ToSoftObjectPath_NonEmpty()"),    TEXT("ToSoftObjectPath().ToString() should not be empty"), 1 },
			{ TEXT("int GetAssetName_NonEmpty()"),        TEXT("GetAssetName() should not be empty"),                1 },
		};
		return ExpectGlobalInts(Test, Module,  Cases);
	}

	bool VerifyNativeStaticTypeGlobal(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASClass_StaticTypeGlobal"), TEXT(R"AS(
			int StaticType_IsValid()
			{
				return __StaticType_AActor.IsValid() ? 1 : 0;
			}

			int StaticType_GetMatch()
			{
				return (__StaticType_AActor.Get() == AActor::StaticClass()) ? 1 : 0;
			}

			int StaticType_OpEqualsClass()
			{
				return (__StaticType_AActor == AActor::StaticClass()) ? 1 : 0;
			}

			int StaticType_IsChildOfSelf()
			{
				return __StaticType_AActor.IsChildOf(AActor::StaticClass()) ? 1 : 0;
			}

			int StaticType_DefaultObjectIsValid()
			{
				return IsValid(__StaticType_AActor.GetDefaultObject()) ? 1 : 0;
			}

			int StaticType_RoundTrip_MatchNamespace()
			{
				return (__StaticType_AActor.Get() == AActor::StaticClass()) ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int StaticType_IsValid()"),              TEXT("__StaticType_AActor should be valid"),               1 },
			{ TEXT("int StaticType_GetMatch()"),             TEXT("__StaticType_AActor.Get() should equal AActor::StaticClass()"), 1 },
			{ TEXT("int StaticType_OpEqualsClass()"),         TEXT("__StaticType_AActor opEquals AActor::StaticClass()"),  1 },
			{ TEXT("int StaticType_IsChildOfSelf()"),         TEXT("__StaticType_AActor.IsChildOf(self) should be true"),  1 },
			{ TEXT("int StaticType_DefaultObjectIsValid()"),  TEXT("__StaticType_AActor.GetDefaultObject should be valid"),1 },
			{ TEXT("int StaticType_RoundTrip_MatchNamespace()"),TEXT("__StaticType_AActor.Get() should match AActor::StaticClass() round-trip"), 1 },
		};
		return ExpectGlobalInts(Test, Module,  Cases);
	}

	bool VerifyClassReturnType(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASClass_ReturnType"), TEXT(R"AS(
			bool ClassRet_Bool_FindClassIsValid()
			{
				UClass C = FindClass("AActor");
				return C != null;
			}

			bool ClassRet_Bool_IsChildOf()
			{
				UClass Camera = ACameraActor::StaticClass();
				return Camera.IsChildOf(AActor::StaticClass());
			}

			int ClassRet_FString_ClassNameLen()
			{
				UClass C = AActor::StaticClass();
				FString Name = C.GetName().ToString();
				return Name.Len();
			}

			int ClassRet_FString_SuperClassNameLen()
			{
				UClass C = ACameraActor::StaticClass();
				UClass Super = C.GetSuperClass();
				return Super.GetName().ToString().Len();
			}

			int ClassRet_UClass_Echo()
			{
				UClass C = AActor::StaticClass();
				return (C == AActor::StaticClass()) ? 1 : 0;
			}

			int ClassRet_SubclassOf_Echo()
			{
				TSubclassOf<AActor> S = ACameraActor::StaticClass();
				return (S.Get() == ACameraActor::StaticClass()) ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		bool bPassed = true;
		bPassed &= ExpectGlobalReturnBool(Test, Module,
			TEXT("bool ClassRet_Bool_FindClassIsValid()"),
			TEXT("FindClass should return valid (bool return path)"),
			true);
		bPassed &= ExpectGlobalReturnBool(Test, Module,
			TEXT("bool ClassRet_Bool_IsChildOf()"),
			TEXT("IsChildOf should return true (bool return path)"),
			true);

		// FString return — verify via length proxy (> 0)
		bPassed &= ExpectGlobalIntAtLeast(Test, Module,
			TEXT("int ClassRet_FString_ClassNameLen()"),
			TEXT("AActor class name length should be > 0"),
			1);
		bPassed &= ExpectGlobalIntAtLeast(Test, Module,
			TEXT("int ClassRet_FString_SuperClassNameLen()"),
			TEXT("CameraActor super class name length should be > 0"),
			1);

		// UClass / TSubclassOf echo paths
		bPassed &= ExpectGlobalInt(Test, Module,
			TEXT("int ClassRet_UClass_Echo()"),
			TEXT("UClass echo should round-trip"),
			1);
		bPassed &= ExpectGlobalInt(Test, Module,
			TEXT("int ClassRet_SubclassOf_Echo()"),
			TEXT("TSubclassOf echo should round-trip"),
			1);

		return bPassed;
	}

	bool VerifyClassLogDiagnostic(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASClass_LogDiag"), TEXT(R"AS(
			int ClassLog_Types()
			{
				UClass C = AActor::StaticClass();
				TSubclassOf<AActor> S = AActor::StaticClass();
				TSoftClassPtr<AActor> Soft(AActor::StaticClass());

				UE_LOGFMT(LogAngelscript, Log, "{}", "UClass: " + C);
				UE_LOGFMT(LogAngelscript, Log, "{}", "TSubclassOf: " + S);
				UE_LOGFMT(LogAngelscript, Log, "{}", "TSoftClassPtr: " + Soft.ToString());

				return 1;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		return ExpectGlobalInt(Test, Module,
			TEXT("int ClassLog_Types()"),
			TEXT("Log() with class string diagnostics should succeed"),
			1);
	}
public:
	void ClassLookup()
	{
		ASSERT_THAT(IsTrue(
			VerifyClassLookup(*TestRunner),
			TEXT("VerifyClassLookup should pass")));
	}

	void TSubclassOfPaths()
	{
		ASSERT_THAT(IsTrue(
			VerifyTSubclassOf(*TestRunner),
			TEXT("VerifyTSubclassOf should pass")));
	}

	void TSoftClassPtrPaths()
	{
		ASSERT_THAT(IsTrue(
			VerifyTSoftClassPtr(*TestRunner),
			TEXT("VerifyTSoftClassPtr should pass")));
	}

	void NativeStaticTypeGlobal()
	{
		ASSERT_THAT(IsTrue(
			VerifyNativeStaticTypeGlobal(*TestRunner),
			TEXT("VerifyNativeStaticTypeGlobal should pass")));
	}

	void ClassReturnTypeAndLogDiag()
	{
		if (!VerifyClassReturnType(*TestRunner))
		{
			return;
		}
		ASSERT_THAT(IsTrue(
			VerifyClassLogDiagnostic(*TestRunner),
			TEXT("VerifyClassLogDiagnostic should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ClassBindingsBasicCoverage.ClassLookup", "[Bindings][ClassBindingsBasicCoverage]")
{
	FBindFixture_RuntimeClassBindingsBasicCoverageTests_ClassBindingsBasicCoverage_0 FixtureInstance;
	FixtureInstance.ClassLookup();
}
TEST_CASE("AngelscriptBind.Bindings.ClassBindingsBasicCoverage.TSubclassOfPaths", "[Bindings][ClassBindingsBasicCoverage]")
{
	FBindFixture_RuntimeClassBindingsBasicCoverageTests_ClassBindingsBasicCoverage_0 FixtureInstance;
	FixtureInstance.TSubclassOfPaths();
}
TEST_CASE("AngelscriptBind.Bindings.ClassBindingsBasicCoverage.TSoftClassPtrPaths", "[Bindings][ClassBindingsBasicCoverage]")
{
	FBindFixture_RuntimeClassBindingsBasicCoverageTests_ClassBindingsBasicCoverage_0 FixtureInstance;
	FixtureInstance.TSoftClassPtrPaths();
}
TEST_CASE("AngelscriptBind.Bindings.ClassBindingsBasicCoverage.NativeStaticTypeGlobal", "[Bindings][ClassBindingsBasicCoverage]")
{
	FBindFixture_RuntimeClassBindingsBasicCoverageTests_ClassBindingsBasicCoverage_0 FixtureInstance;
	FixtureInstance.NativeStaticTypeGlobal();
}
TEST_CASE("AngelscriptBind.Bindings.ClassBindingsBasicCoverage.ClassReturnTypeAndLogDiag", "[Bindings][ClassBindingsBasicCoverage]")
{
	FBindFixture_RuntimeClassBindingsBasicCoverageTests_ClassBindingsBasicCoverage_0 FixtureInstance;
	FixtureInstance.ClassReturnTypeAndLogDiag();
}

#endif
