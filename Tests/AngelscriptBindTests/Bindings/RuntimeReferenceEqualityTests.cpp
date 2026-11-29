#include "BindTestHarness.h"
#include "RuntimeInterfaceTestTypes.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeReferenceEqualityTests_ReferenceEquality_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{

    void ObjectAndInterfaceIdentityChecksPreserveNullAndAliases()
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/reference-equality") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"EQ(
class URuntimeReferenceEquality
{
    UPROPERTY() UObject Stored;
    UPROPERTY() URuntimeQueryInterface StoredQuery;
    UFUNCTION() bool ObjectsEqual(UObject First, UObject Second) { return First == Second; }
    UFUNCTION() bool ObjectsDifferent(UObject First, UObject Second) { return First != Second; }
    UFUNCTION() bool NullRight(UObject First, UObject Second) { return First == nullptr; }
    UFUNCTION() bool NullLeft(UObject First, UObject Second) { return nullptr == First; }
    UFUNCTION() bool NotNullRight(UObject First, UObject Second) { return First != nullptr; }
    UFUNCTION() bool NotNullLeft(UObject First, UObject Second) { return nullptr != First; }
    UFUNCTION() bool InterfaceEqual(UObject First, UObject Second)
    { URuntimeQueryInterface Left = Cast<URuntimeQueryInterface>(First); URuntimeQueryInterface Right = Cast<URuntimeQueryInterface>(Second); return Left == Right; }
    UFUNCTION() bool InterfaceDifferent(UObject First, UObject Second)
    { URuntimeQueryInterface Left = Cast<URuntimeQueryInterface>(First); URuntimeQueryInterface Right = Cast<URuntimeQueryInterface>(Second); return Left != Right; }
    UFUNCTION() bool InterfaceNullRight(UObject First, UObject Second)
    { URuntimeQueryInterface Value = Cast<URuntimeQueryInterface>(First); return Value == nullptr; }
    UFUNCTION() bool InterfaceNullLeft(UObject First, UObject Second)
    { URuntimeQueryInterface Value = Cast<URuntimeQueryInterface>(First); return nullptr == Value; }
    UFUNCTION() bool InterfaceNotNullRight(UObject First, UObject Second)
    { URuntimeQueryInterface Value = Cast<URuntimeQueryInterface>(First); return Value != nullptr; }
    UFUNCTION() bool InterfaceNotNullLeft(UObject First, UObject Second)
    { URuntimeQueryInterface Value = Cast<URuntimeQueryInterface>(First); return nullptr != Value; }
    UFUNCTION() bool Related(UObject First, UObject Second)
    { URuntimeQueryInterface Value = Cast<URuntimeQueryInterface>(First); return Value == Second; }
    UFUNCTION() bool ReverseRelated(UObject First, UObject Second)
    { URuntimeQueryInterface Value = Cast<URuntimeQueryInterface>(First); return Second == Value; }
    UFUNCTION() bool StoredObjectMatches(UObject First, UObject Second) { return Stored == Second; }
    UFUNCTION() bool StoredInterfaceMatches(UObject First, UObject Second)
    { URuntimeQueryInterface Value = Cast<URuntimeQueryInterface>(Second); return StoredQuery == Value; }
    UFUNCTION() bool ConstObjectsEqual(const UObject First, const UObject Second) { return First == Second; }
    UFUNCTION() bool ConstRelated(UObject First, UObject Second)
    { const URuntimeQueryInterface Value = Cast<URuntimeQueryInterface>(First); return Value == Second; }
    UFUNCTION() bool NullLiteralsEqual(UObject First, UObject Second) { return ((nullptr)) == nullptr; }
    UFUNCTION() bool NullLiteralsDifferent(UObject First, UObject Second) { return nullptr != (nullptr); }
}
)EQ");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("Equality.as")))));
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASReferenceEquality_") + Id;
        FAngelscriptRuntime Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeReferenceEquality")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Caller(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        auto* Stored = FindFProperty<FObjectPropertyBase>(Class, TEXT("Stored"));
        auto* StoredQuery = FindFProperty<FInterfaceProperty>(Class, TEXT("StoredQuery"));
        ASSERT_THAT(IsNotNull(Stored)); ASSERT_THAT(IsNotNull(StoredQuery));
        FString Error;
        const auto Check = [&](const TCHAR* Name, UObject* Left, UObject* Right, bool Expected)
        {
            UFunction* Function = Class->FindFunctionByName(Name);
            if (!Function) { Error = FString(TEXT("Missing equality function ")) + Name; return false; }
            auto* A = FindFProperty<FObjectPropertyBase>(Function, TEXT("First"));
            auto* B = FindFProperty<FObjectPropertyBase>(Function, TEXT("Second"));
            auto* Return = CastField<FBoolProperty>(Function->GetReturnProperty());
            if (!A || !B || !Return) { Error = TEXT("Wrong equality signature"); return false; }
            FStructOnScope Parameters(Function);
            A->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Left);
            B->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Right);
            Caller->ProcessEvent(Function, Parameters.GetStructMemory());
            const bool Actual = Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
            Error = FString::Printf(TEXT("%s: expected %d, got %d"), Name, Expected, Actual);
            return Actual == Expected;
        };
        struct FPair { UObject* Left; UObject* Right; };
        const FPair Pairs[] = {{First.Get(), First.Get()}, {First.Get(), Second.Get()},
            {First.Get(), nullptr}, {nullptr, First.Get()}, {nullptr, nullptr}};
        for (const FPair& Pair : Pairs)
        {
            Stored->SetObjectPropertyValue_InContainer(Caller.Get(), Pair.Left);
            auto* Interface = StoredQuery->GetPropertyValuePtr_InContainer(Caller.Get());
            Interface->SetObject(Pair.Left);
            Interface->SetInterface(Pair.Left ? Pair.Left->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()) : nullptr);
            const bool Equal = Pair.Left == Pair.Right, Null = Pair.Left == nullptr;
            struct FExpected { const TCHAR* Name; bool Value; };
            const FExpected Expectations[] = {
                {TEXT("ObjectsEqual"), Equal}, {TEXT("ObjectsDifferent"), !Equal},
                {TEXT("NullRight"), Null}, {TEXT("NullLeft"), Null}, {TEXT("NotNullRight"), !Null}, {TEXT("NotNullLeft"), !Null},
                {TEXT("InterfaceEqual"), Equal}, {TEXT("InterfaceDifferent"), !Equal},
                {TEXT("InterfaceNullRight"), Null}, {TEXT("InterfaceNullLeft"), Null},
                {TEXT("InterfaceNotNullRight"), !Null}, {TEXT("InterfaceNotNullLeft"), !Null},
                {TEXT("Related"), Equal}, {TEXT("ReverseRelated"), Equal},
                {TEXT("StoredObjectMatches"), Equal}, {TEXT("StoredInterfaceMatches"), Equal},
                {TEXT("ConstObjectsEqual"), Equal}, {TEXT("ConstRelated"), Equal},
                {TEXT("NullLiteralsEqual"), true}, {TEXT("NullLiteralsDifferent"), false},
            };
            for (const FExpected& Expected : Expectations)
            {
                const bool Matches = Check(Expected.Name, Pair.Left, Pair.Right, Expected.Value);
                ASSERT_THAT(IsTrue(Matches, *Error));
            }
        }
    }

    void ReferenceEqualityDoesNotAdmitOrderingOrScalarOperands()
    {
        for (const TCHAR* Expression : {TEXT("First < Second"), TEXT("First != 1"), TEXT("1 == nullptr")})
        {
            const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
            const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
                / TEXT("AgentTemp/ue-integration/reference-equality-reject") / Id);
            ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
            const FString Source = FString::Printf(TEXT("class URejectedReferenceComparison { UFUNCTION() bool Check(UObject First, UObject Second) { return %s; } }"), Expression);
            ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("Rejected.as")))));
            FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASReferenceEqualityReject_") + Id;
            FAngelscriptRuntime Runtime; Runtime.Start(Request);
            const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsFalse(Ready, Expression));
            ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("invalid-binary-operand-types")), *Runtime.GetDiagnostic()));
            ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URejectedReferenceComparison"))));
            ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
        }
    }

};

TEST_CASE("AngelscriptBind.Bindings.ReferenceEquality.ObjectAndInterfaceIdentityChecksPreserveNullAndAliases", "[Bindings][ReferenceEquality]")
{
	FBindFixture_RuntimeReferenceEqualityTests_ReferenceEquality_0 FixtureInstance;
	FixtureInstance.ObjectAndInterfaceIdentityChecksPreserveNullAndAliases();
}
TEST_CASE("AngelscriptBind.Bindings.ReferenceEquality.ReferenceEqualityDoesNotAdmitOrderingOrScalarOperands", "[Bindings][ReferenceEquality]")
{
	FBindFixture_RuntimeReferenceEqualityTests_ReferenceEquality_0 FixtureInstance;
	FixtureInstance.ReferenceEqualityDoesNotAdmitOrderingOrScalarOperands();
}

#endif
