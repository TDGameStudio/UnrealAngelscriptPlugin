#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Curves/CurveFloat.h"
#include "GameFramework/Actor.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeObjectQueryAndClassConversionTests_ObjectQueryAndClassConversion_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    bool Compile(FRuntimeLiteralFixture& Runtime, const TCHAR* Source)
    {
        FCompileObservation Observation;
        return TestRunner->TestTrue(TEXT("Actual object query/class conversion source must publish"),
            Runtime.Compile(TEXT("ObjectSurfaceProbe"), TEXT("ObjectSurfaceProbe.as"), Source, Observation));
    }

    struct FCall
    {
        UObject* Target;
        UFunction* Function;
        FStructOnScope Parameters;
        FCall(UObject* InTarget, const TCHAR* Name)
            : Target(InTarget), Function(InTarget->FindFunction(Name)), Parameters(Function) {}
        bool SetObject(FAutomationTestBase& Test, const TCHAR* Name, UObject* Value)
        {
            auto* Property = FindFProperty<FObjectPropertyBase>(Function, Name);
            if (!Test.TestNotNull(Name, Property)) return false;
            Property->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Value);
            return true;
        }
        void Invoke() { Target->ProcessEvent(Function, Parameters.GetStructMemory()); }
    };

    void ConstObjectQueriesKeepTheirNativeClassAndIsAResult()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        const bool Ready = Compile(Runtime, TEXT(R"AS(
            UCLASS() class UObjectSurfaceProbe : UObject
            {
                UFUNCTION() bool Probe(const UObject Input)
                {
                    UClass Actual = Input.GetClass();
                    return Actual == UCurveFloat::StaticClass() &&
                        Input.IsA(UCurveFloat::StaticClass()) && !Input.IsA(AActor::StaticClass());
                }
            }
        )AS"));
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("UObjectSurfaceProbe"));
        ASSERT_THAT(IsNotNull(Class)); if (!Class) return;
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UCurveFloat> Value(NewObject<UCurveFloat>());
        FCall Call(Instance.Get(), TEXT("Probe")); ASSERT_THAT(IsNotNull(Call.Function)); if (!Call.Function) return;
        if (!Call.SetObject(*TestRunner, TEXT("Input"), Value.Get())) return;
        Call.Invoke();
        auto* Return = CastField<FBoolProperty>(Call.Function->GetReturnProperty());
        ASSERT_THAT(IsNotNull(Return)); if (!Return) return;
        ASSERT_THAT(IsTrue(Return->GetPropertyValue_InContainer(Call.Parameters.GetStructMemory())));
    }

    void TransientAndTransactionalFlagsReflectNativeMutation()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        const bool Ready = Compile(Runtime, TEXT(R"AS(
            UCLASS() class UObjectSurfaceProbe : UObject
            {
                UFUNCTION() bool IsTransientOf(const UObject Input) { return Input.IsTransient(); }
                UFUNCTION() void SetTransaction(UObject Input, bool Enabled) { Input.SetTransactional(Enabled); }
            }
        )AS"));
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("UObjectSurfaceProbe"));
        ASSERT_THAT(IsNotNull(Class)); if (!Class) return;
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UCurveFloat> Value(NewObject<UCurveFloat>(GetTransientPackage(), NAME_None, RF_Transient));
        Value->ClearFlags(RF_Transactional);
        FCall Query(Instance.Get(), TEXT("IsTransientOf"));
        ASSERT_THAT(IsNotNull(Query.Function)); if (!Query.Function || !Query.SetObject(*TestRunner, TEXT("Input"), Value.Get())) return;
        Query.Invoke();
        auto* QueryReturn = CastField<FBoolProperty>(Query.Function->GetReturnProperty());
        ASSERT_THAT(IsNotNull(QueryReturn)); if (!QueryReturn) return;
        ASSERT_THAT(IsTrue(QueryReturn->GetPropertyValue_InContainer(Query.Parameters.GetStructMemory())));
        for (bool Enabled : {true, false})
        {
            FCall Set(Instance.Get(), TEXT("SetTransaction"));
            ASSERT_THAT(IsNotNull(Set.Function)); if (!Set.Function || !Set.SetObject(*TestRunner, TEXT("Input"), Value.Get())) return;
            auto* Flag = FindFProperty<FBoolProperty>(Set.Function, TEXT("Enabled"));
            ASSERT_THAT(IsNotNull(Flag)); if (!Flag) return;
            Flag->SetPropertyValue_InContainer(Set.Parameters.GetStructMemory(), Enabled);
            Set.Invoke();
            ASSERT_THAT(AreEqual(Enabled, Value->HasAnyFlags(RF_Transactional)));
            ASSERT_THAT(IsTrue(Value->HasAnyFlags(RF_Transient)));
        }
    }

    void OutermostAndPathQueriesPreserveTheirStopOuter()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        const bool Ready = Compile(Runtime, TEXT(R"AS(
            UCLASS() class UObjectSurfaceProbe : UObject
            {
                UFUNCTION() UObject ReadPackage(const UObject Input) { return Input.GetOutermost(); }
                UFUNCTION() FString FullPath(const UObject Input) { return Input.GetPathName(); }
                UFUNCTION() FString RelativePath(const UObject Input, const UObject Stop) { return Input.GetPathName(Stop); }
            }
        )AS"));
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("UObjectSurfaceProbe"));
        ASSERT_THAT(IsNotNull(Class)); if (!Class) return;
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UCurveFloat> Root(NewObject<UCurveFloat>());
        TStrongObjectPtr<UCurveFloat> Leaf(NewObject<UCurveFloat>(Root.Get()));
        FCall Package(Instance.Get(), TEXT("ReadPackage"));
        ASSERT_THAT(IsNotNull(Package.Function)); if (!Package.Function || !Package.SetObject(*TestRunner, TEXT("Input"), Leaf.Get())) return;
        Package.Invoke();
        auto* PackageReturn = CastField<FObjectPropertyBase>(Package.Function->GetReturnProperty());
        ASSERT_THAT(IsNotNull(PackageReturn)); if (!PackageReturn) return;
        ASSERT_THAT(AreEqual(static_cast<UObject*>(GetTransientPackage()), PackageReturn->GetObjectPropertyValue_InContainer(Package.Parameters.GetStructMemory())));
        for (const TCHAR* Name : {TEXT("FullPath"), TEXT("RelativePath")})
        {
            FCall Path(Instance.Get(), Name);
            ASSERT_THAT(IsNotNull(Path.Function)); if (!Path.Function || !Path.SetObject(*TestRunner, TEXT("Input"), Leaf.Get())) return;
            const bool Relative = FCString::Strcmp(Name, TEXT("RelativePath")) == 0;
            if (Relative && !Path.SetObject(*TestRunner, TEXT("Stop"), Root.Get())) return;
            Path.Invoke();
            auto* Return = CastField<FStrProperty>(Path.Function->GetReturnProperty());
            ASSERT_THAT(IsNotNull(Return)); if (!Return) return;
            ASSERT_THAT(AreEqual(Leaf->GetPathName(Relative ? Root.Get() : nullptr),
                Return->GetPropertyValue_InContainer(Path.Parameters.GetStructMemory())));
        }
    }

    void VerifySubclassConversion(bool Argument)
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        const bool Ready = Compile(Runtime, Argument ? TEXT(R"AS(
            UCLASS() class UObjectSurfaceProbe : UObject
            {
                UClass Identity(UClass Value) { return Value; }
                UFUNCTION() UClass Probe(TSubclassOf<AActor> Type) { return Identity(Type); }
            }
        )AS") : TEXT(R"AS(
            UCLASS() class UObjectSurfaceProbe : UObject
            {
                UFUNCTION() UClass Probe(TSubclassOf<AActor> Type) { UClass Value = Type; return Value; }
            }
        )AS"));
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("UObjectSurfaceProbe"));
        ASSERT_THAT(IsNotNull(Class)); if (!Class) return;
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Class));
        FCall Call(Instance.Get(), TEXT("Probe"));
        ASSERT_THAT(IsNotNull(Call.Function)); if (!Call.Function || !Call.SetObject(*TestRunner, TEXT("Type"), AActor::StaticClass())) return;
        Call.Invoke();
        auto* Return = CastField<FObjectPropertyBase>(Call.Function->GetReturnProperty());
        ASSERT_THAT(IsNotNull(Return)); if (!Return) return;
        ASSERT_THAT(AreEqual(static_cast<UObject*>(AActor::StaticClass()),
            Return->GetObjectPropertyValue_InContainer(Call.Parameters.GetStructMemory())));
    }
    void SubclassValueConvertsToItsClassHandle() { VerifySubclassConversion(false); }
    void SubclassInputUsesItsDeclaredImplicitClassConversion() { VerifySubclassConversion(true); }

    void GetOnlyWrapperDoesNotAcquireImplicitObjectConversion()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("GetOnlyConversionBoundary"), TEXT("GetOnlyConversionBoundary.as"), TEXT(R"AS(
            UCLASS() class UObjectSurfaceProbe : UObject
            {
                UObject Identity(UObject Input) { return Input; }
                UFUNCTION() UObject Probe(TWeakObjectPtr<UObject> Input) { return Identity(Input); }
            }
        )AS"), Observation);
        ASSERT_THAT(IsFalse(Ready));
        ASSERT_THAT(IsNotNull(Runtime.CompiledOwner)); if (!Runtime.CompiledOwner) return;
        ASSERT_THAT(IsTrue(Runtime.CompiledOwner->GetDiagnostic().Contains(TEXT("Identity"))));
        ASSERT_THAT(IsNull(Runtime.CompiledOwner->FindScriptClass(TEXT("UObjectSurfaceProbe"))));
    }

    void OutputClassReferenceCannotBindThroughSubclassConversion()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("ClassOutputConversionBoundary"), TEXT("ClassOutputConversionBoundary.as"), TEXT(R"AS(
            UCLASS() class UObjectSurfaceProbe : UObject
            {
                void Fill(UClass& Output) { Output = AActor::StaticClass(); }
                UFUNCTION() void Probe(TSubclassOf<AActor> Input) { Fill(Input); }
            }
        )AS"), Observation);
        ASSERT_THAT(IsFalse(Ready));
        ASSERT_THAT(IsNotNull(Runtime.CompiledOwner)); if (!Runtime.CompiledOwner) return;
        ASSERT_THAT(IsTrue(Runtime.CompiledOwner->GetDiagnostic().Contains(TEXT("Fill"))));
        ASSERT_THAT(IsNull(Runtime.CompiledOwner->FindScriptClass(TEXT("UObjectSurfaceProbe"))));
    }
};

TEST_CASE("AngelscriptBind.Bindings.ObjectQueryAndClassConversion.ConstObjectQueriesKeepTheirNativeClassAndIsAResult", "[Bindings][ObjectQueryAndClassConversion]")
{
	FBindFixture_RuntimeObjectQueryAndClassConversionTests_ObjectQueryAndClassConversion_0 FixtureInstance;
	FixtureInstance.ConstObjectQueriesKeepTheirNativeClassAndIsAResult();
}
TEST_CASE("AngelscriptBind.Bindings.ObjectQueryAndClassConversion.TransientAndTransactionalFlagsReflectNativeMutation", "[Bindings][ObjectQueryAndClassConversion]")
{
	FBindFixture_RuntimeObjectQueryAndClassConversionTests_ObjectQueryAndClassConversion_0 FixtureInstance;
	FixtureInstance.TransientAndTransactionalFlagsReflectNativeMutation();
}
TEST_CASE("AngelscriptBind.Bindings.ObjectQueryAndClassConversion.OutermostAndPathQueriesPreserveTheirStopOuter", "[Bindings][ObjectQueryAndClassConversion]")
{
	FBindFixture_RuntimeObjectQueryAndClassConversionTests_ObjectQueryAndClassConversion_0 FixtureInstance;
	FixtureInstance.OutermostAndPathQueriesPreserveTheirStopOuter();
}
TEST_CASE("AngelscriptBind.Bindings.ObjectQueryAndClassConversion.SubclassValueConvertsToItsClassHandle", "[Bindings][ObjectQueryAndClassConversion]")
{
	FBindFixture_RuntimeObjectQueryAndClassConversionTests_ObjectQueryAndClassConversion_0 FixtureInstance;
	FixtureInstance.SubclassValueConvertsToItsClassHandle();
}
TEST_CASE("AngelscriptBind.Bindings.ObjectQueryAndClassConversion.SubclassInputUsesItsDeclaredImplicitClassConversion", "[Bindings][ObjectQueryAndClassConversion]")
{
	FBindFixture_RuntimeObjectQueryAndClassConversionTests_ObjectQueryAndClassConversion_0 FixtureInstance;
	FixtureInstance.SubclassInputUsesItsDeclaredImplicitClassConversion();
}
TEST_CASE("AngelscriptBind.Bindings.ObjectQueryAndClassConversion.GetOnlyWrapperDoesNotAcquireImplicitObjectConversion", "[Bindings][ObjectQueryAndClassConversion]")
{
	FBindFixture_RuntimeObjectQueryAndClassConversionTests_ObjectQueryAndClassConversion_0 FixtureInstance;
	FixtureInstance.GetOnlyWrapperDoesNotAcquireImplicitObjectConversion();
}
TEST_CASE("AngelscriptBind.Bindings.ObjectQueryAndClassConversion.OutputClassReferenceCannotBindThroughSubclassConversion", "[Bindings][ObjectQueryAndClassConversion]")
{
	FBindFixture_RuntimeObjectQueryAndClassConversionTests_ObjectQueryAndClassConversion_0 FixtureInstance;
	FixtureInstance.OutputClassReferenceCannotBindThroughSubclassConversion();
}

#endif
