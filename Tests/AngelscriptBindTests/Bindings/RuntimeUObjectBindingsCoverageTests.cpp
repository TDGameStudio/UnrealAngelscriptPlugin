#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Camera/CameraActor.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "UObject/Package.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeUObjectBindingsCoverageTests_UObjectBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    class FObjectBindingVmInvoker
    {
        FAutomationTestBase& Test;
        asIScriptEngine& SDK;
        FAngelscriptEngine* Owner = nullptr;
        asIScriptFunction* Function = nullptr;
        asIScriptContext* Context = nullptr;
        asUINT Arguments = 0;
        bool bValid = false;
        bool bExecuted = false;
        FString TypeName(int32 TypeId) const
        {
            if (TypeId == asTYPEID_INT32) return TEXT("int");
            const asITypeInfo* Type = SDK.GetTypeInfoById(TypeId);
            return Type ? FString(UTF8_TO_TCHAR(Type->GetName())) : FString();
        }
    public:
        FObjectBindingVmInvoker(FAutomationTestBase& InTest, asIScriptModule& Module, const TCHAR* Declaration)
            : Test(InTest), SDK(*Module.GetEngine()), Owner(FAngelscriptEngine::TryGetByScriptEngine(&SDK))
        {
            const FString Signature(Declaration);
            FString Name, ReturnType;
            asUINT Count = 0;
            if (Signature == TEXT("UObject MakeTexture()")) { Name = TEXT("MakeTexture"); ReturnType = TEXT("UObject"); }
            else if (Signature == TEXT("FString DescribeObject(UObject Obj)")) { Name = TEXT("DescribeObject"); ReturnType = TEXT("FString"); Count = 1; }
            else if (Signature == TEXT("int ReadCppObject(UObject Obj)")) { Name = TEXT("ReadCppObject"); ReturnType = TEXT("int"); Count = 1; }
            else { Test.AddError(TEXT("Unexpected original UObject test signature")); return; }
            for (asUINT Index = 0; Index < Module.GetFunctionCount(); ++Index)
            {
                asIScriptFunction* Candidate = Module.GetFunctionByIndex(Index);
                if (!Candidate || Name != UTF8_TO_TCHAR(Candidate->GetName()) || Candidate->GetParamCount() != Count
                    || TypeName(Candidate->GetReturnTypeId()) != ReturnType) continue;
                if (Count)
                {
                    int32 TypeId = 0; asDWORD Flags = 0;
                    if (Candidate->GetParam(0, &TypeId, &Flags) < 0 || TypeName(TypeId) != TEXT("UObject") || (Flags & asTM_INOUTREF)) continue;
                }
                if (Function) { Test.AddError(TEXT("Original UObject signature is ambiguous")); Function = nullptr; return; }
                Function = Candidate;
            }
            if (!Test.TestNotNull(Declaration, Function) || !Test.TestNotNull(TEXT("UObject invocation Runtime owner exists"), Owner)) return;
            FAngelscriptEngineScope Scope(*Owner);
            Context = SDK.CreateContext();
            bValid = Test.TestNotNull(TEXT("UObject invocation context exists"), Context)
                && Test.TestEqual(TEXT("Prepare original UObject function"), Context->Prepare(Function), int32(asSUCCESS));
        }
        ~FObjectBindingVmInvoker()
        {
            if (Context) { FAngelscriptEngineScope Scope(*Owner); Context->Release(); }
        }
        FObjectBindingVmInvoker(const FObjectBindingVmInvoker&) = delete;
        FObjectBindingVmInvoker& operator=(const FObjectBindingVmInvoker&) = delete;
        bool IsValid() const { return bValid; }
        void AddArgObject(UObject* Value)
        {
            if (!bValid) return;
            int32 TypeId = 0; asDWORD Flags = 0;
            bValid = Test.TestTrue(TEXT("UObject argument matches exact SDK metadata"),
                Function->GetParam(Arguments, &TypeId, &Flags) >= 0 && TypeName(TypeId) == TEXT("UObject") && !(Flags & asTM_INOUTREF));
            if (!bValid) return;
            FAngelscriptEngineScope Scope(*Owner);
            bValid = Test.TestEqual(TEXT("Pass original native UObject pointer"), Context->SetArgObject(Arguments++, Value), int32(asSUCCESS));
        }
        bool Call()
        {
            if (!bValid || !Test.TestEqual(TEXT("Supply every original UObject argument"), Arguments, Function->GetParamCount())) return false;
            FAngelscriptEngineScope Scope(*Owner);
            bExecuted = Test.TestEqual(TEXT("Execute original UObject function"), Context->Execute(), int32(asEXECUTION_FINISHED));
            return bExecuted;
        }
        template<typename T> T CallAndReturn(T Fallback)
        {
            static_assert(std::is_same_v<T, UObject*> || std::is_same_v<T, int32>);
            const FString Expected = std::is_same_v<T, UObject*> ? TEXT("UObject") : TEXT("int");
            if (!bValid || !Test.TestEqual(TEXT("Original UObject return type matches SDK metadata"), TypeName(Function->GetReturnTypeId()), Expected) || !Call()) return Fallback;
            if constexpr (std::is_same_v<T, UObject*>) return static_cast<UObject*>(Context->GetReturnObject());
            else return static_cast<int32>(Context->GetReturnDWord());
        }
        bool ReadReturnStruct(FString& Result)
        {
            if (!bExecuted || !Test.TestEqual(TEXT("Original object description returns FString"), TypeName(Function->GetReturnTypeId()), FString(TEXT("FString")))) return false;
            const FString* Value = static_cast<const FString*>(Context->GetReturnObject());
            if (!Test.TestNotNull(TEXT("Original FString result storage exists"), Value)) return false;
            Result = *Value;
            return true;
        }
    };

public:
	void NewObjectAndIdentityContractSmoke()
	{

		FScopedAngelscriptModule Module(*TestRunner, TEXT("ASUObject_NewObjectIdentitySmoke"), TEXT(R"AS(
			int NewObjectAndIdentitySmoke()
			{
				UObject Obj = NewObject(GetTransientPackage(), UTexture2D::StaticClass(), FName("UObjectBindingIdentitySmoke"), true);
				if (!IsValid(Obj))
				{
					return 0;
				}
				if (Obj.GetName() != FName("UObjectBindingIdentitySmoke"))
				{
					return 0;
				}
				if (!Obj.IsA(UTexture2D::StaticClass()))
				{
					return 0;
				}
				if (!Obj.GetFullName().Contains("Texture2D"))
				{
					return 0;
				}
				return Obj.IsTransient() ? 1 : 0;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("UObject NewObject identity smoke module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Module.GetModule(),
			TEXT("int NewObjectAndIdentitySmoke()"),
			TEXT("NewObject, GetName, GetFullName, IsA, and IsTransient should dispatch"), 1)));
	}

	void OuterContractSmoke()
	{

		FScopedAngelscriptModule Module(*TestRunner, TEXT("ASUObject_OuterSmoke"), TEXT(R"AS(
			int GetOuterSmoke()
			{
				UObject Obj = NewObject(GetTransientPackage(), UTexture2D::StaticClass(), FName("UObjectBindingOuterSmoke"));
				if (Obj == nullptr)
				{
					return 0;
				}
				if (Obj.GetOuter() != GetTransientPackage())
				{
					return 0;
				}
				return Obj.GetPathName().Contains("UObjectBindingOuterSmoke") ? 1 : 0;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("UObject outer smoke module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Module.GetModule(),
			TEXT("int GetOuterSmoke()"),
			TEXT("GetOuter and GetPathName should be callable for AS-created UObject handles"), 1)));
	}

	void NewObjectAndGetTypedOuterPreserveConcreteTypes()
	{

		const FString ScriptSource = TEXT(R"AS(
			int ExactResultOutputTypeSmoke()
			{
				UTexture2D ParentTexture = NewObject(
					GetTransientPackage(),
					UTexture2D,
					FName("UObjectBindingTypedParent"));
				UTexture2D ChildTexture = NewObject(
					ParentTexture,
					UTexture2D,
					FName("UObjectBindingTypedChild"));

				UTexture2D TypedTextureOuter = ChildTexture.GetTypedOuter(UTexture2D);
				UTexture TypedTextureBaseOuter = ChildTexture.GetTypedOuter(UTexture);

				int Result = ParentTexture != nullptr ? 1 : 0;
				Result |= TypedTextureOuter == ParentTexture ? 2 : 0;
				Result |= TypedTextureBaseOuter == ParentTexture ? 4 : 0;
				return Result;
			}
			)AS");

		FScopedAngelscriptModule Module(
			*TestRunner,
			TEXT("ASUObject_ExactResultOutputTypeSmoke"),
			ScriptSource);
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("UObject exact-result output-type module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Module.GetModule(),
			TEXT("int ExactResultOutputTypeSmoke()"),
			TEXT("NewObject and GetTypedOuter should preserve concrete output types and object identity"), 7)));
	}

	void TypeQueryAndCastContractSmoke()
	{

		FScopedAngelscriptModule Module(*TestRunner, TEXT("ASUObject_TypeCastSmoke"), TEXT(R"AS(
			int TypeQueryAndCastSmoke()
			{
				UObject Camera = NewObject(GetTransientPackage(), ACameraActor::StaticClass(), FName("UObjectBindingCameraSmoke"));
				if (Cast<AActor>(Camera) == nullptr)
				{
					return 0;
				}
				if (Cast<ACameraActor>(Camera) == nullptr)
				{
					return 0;
				}
				if (Cast<UTexture2D>(Camera) != nullptr)
				{
					return 0;
				}
				return Camera.IsA(AActor::StaticClass()) && Camera.IsA(ACameraActor::StaticClass()) ? 1 : 0;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("UObject type/cast smoke module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Module.GetModule(),
			TEXT("int TypeQueryAndCastSmoke()"),
			TEXT("Cast<T> and IsA should resolve for UObject handles"), 1)));
	}

	void FindObjectContractSmoke()
	{

		FScopedAngelscriptModule Module(*TestRunner, TEXT("ASUObject_FindObjectSmoke"), TEXT(R"AS(
			int FindObjectSmoke()
			{
				UObject Created = NewObject(GetTransientPackage(), UTexture2D::StaticClass(), FName("UObjectBindingFindSmoke"));
				if (Created == nullptr)
				{
					return 0;
				}

				UObject FoundByPath = FindObject(Created.GetPathName());
				UObject FoundByOuter = FindObject(GetTransientPackage(), "UObjectBindingFindSmoke");
				return FoundByPath == Created && FoundByOuter == Created ? 1 : 0;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("UObject FindObject smoke module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Module.GetModule(),
			TEXT("int FindObjectSmoke()"),
			TEXT("FindObject overloads should resolve and return the same UObject handle"), 1)));
	}

	void NullAndIsValidContractSmoke()
	{

		FScopedAngelscriptModule Module(*TestRunner, TEXT("ASUObject_NullValidSmoke"), TEXT(R"AS(
			int NullAndIsValidSmoke()
			{
				UObject Obj = NewObject(GetTransientPackage(), UTexture2D::StaticClass());
				UObject Empty;
				if (!IsValid(Obj))
				{
					return 0;
				}
				if (IsValid(Empty))
				{
					return 0;
				}
				if (Obj == null)
				{
					return 0;
				}
				return Empty == null ? 1 : 0;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("UObject null/IsValid smoke module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Module.GetModule(),
			TEXT("int NullAndIsValidSmoke()"),
			TEXT("null comparison and IsValid should be callable for UObject handles"), 1)));
	}

	void ClassReflectionContractSmoke()
	{

		FScopedAngelscriptModule Module(*TestRunner, TEXT("ASUObject_ClassReflectionSmoke"), TEXT(R"AS(
			int ClassReflectionSmoke()
			{
				UClass CameraClass = ACameraActor::StaticClass();
				if (CameraClass.GetSuperClass() != AActor::StaticClass())
				{
					return 0;
				}
				if (!CameraClass.IsChildOf(AActor::StaticClass()))
				{
					return 0;
				}
				if (CameraClass.GetDefaultObject() == nullptr)
				{
					return 0;
				}
				return AActor::StaticClass().FindFunctionByName(FName("ReceiveTick")) != nullptr ? 1 : 0;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("UObject class reflection smoke module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Module.GetModule(),
			TEXT("int ClassReflectionSmoke()"),
			TEXT("UClass reflection helpers should resolve and dispatch"), 1)));
	}

	void ReturnAndArgumentMarshallingContractSmoke()
	{

		FScopedAngelscriptModule Module(*TestRunner, TEXT("ASUObject_ReturnArgSmoke"), TEXT(R"AS(
			UObject MakeTexture()
			{
				return NewObject(GetTransientPackage(), UTexture2D::StaticClass(), FName("UObjectBindingReturnSmoke"));
			}

			FString DescribeObject(UObject Obj)
			{
				if (Obj == nullptr)
				{
					return "";
				}
				return Obj.GetClass().GetName().ToString() + ":" + Obj.GetName().ToString();
			}
			)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("UObject return/argument smoke module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		FObjectBindingVmInvoker MakeInvoker(*TestRunner, Module.GetModule(), TEXT("UObject MakeTexture()"));
		ASSERT_THAT(IsTrue(MakeInvoker.IsValid(), TEXT("MakeTexture should resolve")));
		UObject* Created = MakeInvoker.CallAndReturn<UObject*>(nullptr);
		ASSERT_THAT(IsNotNull(Created, TEXT("AS should return a UObject handle")));
		if (Created == nullptr)
		{
			return;
		}

		FObjectBindingVmInvoker DescribeInvoker(*TestRunner, Module.GetModule(), TEXT("FString DescribeObject(UObject Obj)"));
		ASSERT_THAT(IsTrue(DescribeInvoker.IsValid(), TEXT("DescribeObject should resolve")));
		DescribeInvoker.AddArgObject(Created);
		FString Description;
		ASSERT_THAT(IsTrue(DescribeInvoker.Call(), TEXT("DescribeObject should execute")));
		ASSERT_THAT(IsTrue(DescribeInvoker.ReadReturnStruct(Description), TEXT("DescribeObject return string should be readable")));
		ASSERT_THAT(AreEqual(
			FString(TEXT("Texture2D:UObjectBindingReturnSmoke")),
			Description,
			TEXT("UObject argument and FString return should cross the AS/C++ boundary")));
	}

	void CppToScriptPassthroughContractSmoke()
	{

		FScopedAngelscriptModule Module(*TestRunner, TEXT("ASUObject_CppToScriptSmoke"), TEXT(R"AS(
			int ReadCppObject(UObject Obj)
			{
				if (Obj == nullptr)
				{
					return 0;
				}
				if (!Obj.IsA(UTexture2D::StaticClass()))
				{
					return 0;
				}
				if (Obj.GetName() != FName("UObjectBindingCppObjectSmoke"))
				{
					return 0;
				}
				return Obj.GetOuter() == GetTransientPackage() ? 1 : 0;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("UObject C++ to script smoke module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		UObject* CppObject = NewObject<UTexture2D>(
			GetTransientPackage(),
			FName(TEXT("UObjectBindingCppObjectSmoke")),
			RF_Transient);
		ASSERT_THAT(IsNotNull(CppObject, TEXT("C++ should create object for passthrough smoke")));
		if (CppObject == nullptr)
		{
			return;
		}

		FObjectBindingVmInvoker Invoker(*TestRunner, Module.GetModule(), TEXT("int ReadCppObject(UObject Obj)"));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReadCppObject should resolve")));
		Invoker.AddArgObject(CppObject);
		ASSERT_THAT(AreEqual(
			1,
			Invoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("C++-created UObject should be readable by script")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.UObjectBindingsCoverage.NewObjectAndIdentityContractSmoke", "[Bindings][UObjectBindingsCoverage]")
{
	FBindFixture_RuntimeUObjectBindingsCoverageTests_UObjectBindingsCoverage_0 FixtureInstance;
	FixtureInstance.NewObjectAndIdentityContractSmoke();
}
TEST_CASE("AngelscriptBind.Bindings.UObjectBindingsCoverage.OuterContractSmoke", "[Bindings][UObjectBindingsCoverage]")
{
	FBindFixture_RuntimeUObjectBindingsCoverageTests_UObjectBindingsCoverage_0 FixtureInstance;
	FixtureInstance.OuterContractSmoke();
}
TEST_CASE("AngelscriptBind.Bindings.UObjectBindingsCoverage.NewObjectAndGetTypedOuterPreserveConcreteTypes", "[Bindings][UObjectBindingsCoverage]")
{
	FBindFixture_RuntimeUObjectBindingsCoverageTests_UObjectBindingsCoverage_0 FixtureInstance;
	FixtureInstance.NewObjectAndGetTypedOuterPreserveConcreteTypes();
}
TEST_CASE("AngelscriptBind.Bindings.UObjectBindingsCoverage.TypeQueryAndCastContractSmoke", "[Bindings][UObjectBindingsCoverage]")
{
	FBindFixture_RuntimeUObjectBindingsCoverageTests_UObjectBindingsCoverage_0 FixtureInstance;
	FixtureInstance.TypeQueryAndCastContractSmoke();
}
TEST_CASE("AngelscriptBind.Bindings.UObjectBindingsCoverage.FindObjectContractSmoke", "[Bindings][UObjectBindingsCoverage]")
{
	FBindFixture_RuntimeUObjectBindingsCoverageTests_UObjectBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FindObjectContractSmoke();
}
TEST_CASE("AngelscriptBind.Bindings.UObjectBindingsCoverage.NullAndIsValidContractSmoke", "[Bindings][UObjectBindingsCoverage]")
{
	FBindFixture_RuntimeUObjectBindingsCoverageTests_UObjectBindingsCoverage_0 FixtureInstance;
	FixtureInstance.NullAndIsValidContractSmoke();
}
TEST_CASE("AngelscriptBind.Bindings.UObjectBindingsCoverage.ClassReflectionContractSmoke", "[Bindings][UObjectBindingsCoverage]")
{
	FBindFixture_RuntimeUObjectBindingsCoverageTests_UObjectBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ClassReflectionContractSmoke();
}
TEST_CASE("AngelscriptBind.Bindings.UObjectBindingsCoverage.ReturnAndArgumentMarshallingContractSmoke", "[Bindings][UObjectBindingsCoverage]")
{
	FBindFixture_RuntimeUObjectBindingsCoverageTests_UObjectBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ReturnAndArgumentMarshallingContractSmoke();
}
TEST_CASE("AngelscriptBind.Bindings.UObjectBindingsCoverage.CppToScriptPassthroughContractSmoke", "[Bindings][UObjectBindingsCoverage]")
{
	FBindFixture_RuntimeUObjectBindingsCoverageTests_UObjectBindingsCoverage_0 FixtureInstance;
	FixtureInstance.CppToScriptPassthroughContractSmoke();
}

#endif
