#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASStruct.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimeStructuralStructFailureTests
{
    struct FStructFailureFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/struct-failure") / Id);
        FAngelscriptRuntime Runtime;
        bool Write(const FString& Source)
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / TEXT("StructFailure.as")));
        }
        bool Start()
        {
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASStructFailure_") + Id;
            Runtime.Start(Request);
            return Runtime.IsReady();
        }
        FAngelscriptEngine& Context() const
        {
            auto* Engine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
            check(Engine); return *Engine;
        }
        UASStruct* FindStruct() const
        {
            auto Desc = Context().GetClass(TEXT("FStructuralFailurePayload"));
            return Desc.IsValid() ? Cast<UASStruct>(Desc->Struct) : nullptr;
        }
        static FString Code(bool Changed = false, bool GlobalFailure = false, bool DefaultFailure = false)
        {
            return FString(TEXT("int Zero = 0;\nint Trigger() { return 100 / Zero; }\n"))
                + (GlobalFailure ? TEXT("int Candidate = Trigger();\n") : TEXT(""))
                + TEXT("int DefaultSeed() { ")
                + (DefaultFailure ? TEXT("return Trigger();") : Changed ? TEXT("return 5;") : TEXT("return 3;"))
                + TEXT(" }\nUSTRUCT()\nstruct FStructuralFailurePayload {\nUPROPERTY() int Value = 3;\nUPROPERTY() FString Label = \"initial\";\n")
                + (Changed ? TEXT("UPROPERTY() int Bonus = 7;\n") : TEXT(""))
                + TEXT("}\nclass UStructFailureProbe : UObject {\nUPROPERTY() FStructuralFailurePayload Payload;\ndefault Payload.Value = DefaultSeed();\nUFUNCTION() int Read() { return Payload.Value")
                + (Changed ? TEXT(" + Payload.Bonus") : TEXT("")) + TEXT("; }\n}\n");
        }
    };
}
using namespace AngelscriptRuntimeStructuralStructFailureTests;

// The original three scenes prove successful replacement only. Rejection must
// preserve both UE reflection and existing native-owned value operations.
TEST_CLASS_WITH_FLAGS(StructuralStructFailure, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    void Verify(bool GlobalFailure)
    {
        FStructFailureFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(FStructFailureFixture::Code())));
        ASSERT_THAT(IsTrue(Fixture.Start(), *Fixture.Runtime.GetDiagnostic()));
        auto* Sdk = Fixture.Runtime.GetScriptEngine();
        TStrongObjectPtr<UASStruct> OldStruct(Fixture.FindStruct());
        ASSERT_THAT(IsNotNull(OldStruct.Get()));
        const auto* OldType = OldStruct->ScriptType;
        auto* OldOps = OldStruct->GetCppStructOps();
        const int32 OldSize = OldStruct->GetStructureSize();
        const FString OldStructPath = OldStruct->GetPathName();
        FIntProperty* Value = FindFProperty<FIntProperty>(OldStruct.Get(), TEXT("Value"));
        FStrProperty* Label = FindFProperty<FStrProperty>(OldStruct.Get(), TEXT("Label"));
        ASSERT_THAT(IsNotNull(Value)); ASSERT_THAT(IsNotNull(Label));
        ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(OldStruct.Get(), TEXT("Bonus"))));
        const int32 OldValueOffset = Value->GetOffset_ForInternal(), OldLabelOffset = Label->GetOffset_ForInternal();
        UClass* OldClass = Fixture.Runtime.FindScriptClass(TEXT("UStructFailureProbe"));
        ASSERT_THAT(IsNotNull(OldClass));
        FStructProperty* Payload = FindFProperty<FStructProperty>(OldClass, TEXT("Payload"));
        ASSERT_THAT(IsNotNull(Payload));
        ASSERT_THAT(IsTrue(Payload->Struct == OldStruct.Get()));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), OldClass));
        ASSERT_THAT(IsNotNull(Object.Get()));
        const FString OldObjectPath = Object->GetPathName();
        void* ObjectPayload = Payload->ContainerPtrToValuePtr<void>(Object.Get());
        Value->SetPropertyValue_InContainer(ObjectPayload, 42);
        Label->SetPropertyValue_InContainer(ObjectPayload, FString(TEXT("retained")));
        UFunction* OldRead = OldClass->FindFunctionByName(TEXT("Read"));
        ASSERT_THAT(IsNotNull(OldRead));
        auto NativeBefore = MakeUnique<FStructOnScope>(OldStruct.Get());
        ASSERT_THAT(IsNotNull(NativeBefore->GetStructMemory()));
        Value->SetPropertyValue_InContainer(NativeBefore->GetStructMemory(), 71);
        Label->SetPropertyValue_InContainer(NativeBefore->GetStructMemory(), FString(TEXT("native-before")));
        int32 StructEvents = 0, FullEvents = 0, PostEvents = 0;
        auto& Context = Fixture.Context();
        FDelegateHandle StructHandle = Context.GetOnStructReload().AddLambda([&](UScriptStruct*, UScriptStruct*) { ++StructEvents; });
        FDelegateHandle FullHandle = Context.GetOnFullReload().AddLambda([&]() { ++FullEvents; });
        FDelegateHandle PostHandle = Context.GetOnPostReload().AddLambda([&](bool) { ++PostEvents; });
        ON_SCOPE_EXIT
        {
            Context.GetOnStructReload().Remove(StructHandle);
            Context.GetOnFullReload().Remove(FullHandle);
            Context.GetOnPostReload().Remove(PostHandle);
        };
        if (!GlobalFailure)
        {
            TestRunner->AddExpectedError(TEXT("Angelscript: Divide by zero"), EAutomationExpectedErrorFlags::Exact, 0);
            TestRunner->AddExpectedError(TEXT("^Angelscript: (StructFailure|  (int (Trigger|DefaultSeed)\\(\\)|(?:void )?UStructFailureProbe::(UStructFailureProbe|__InitDefaults)\\(\\)) \\| Line [0-9]+ \\| Col [0-9]+)?$"), EAutomationExpectedErrorFlags::Contains, 0);
        }
        ASSERT_THAT(IsTrue(Fixture.Write(FStructFailureFixture::Code(true, GlobalFailure, !GlobalFailure))));
        const auto Result = Fixture.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
        TestRunner->AddInfo(FString::Printf(TEXT("Structural struct failure outcome: global=%d result=%d sameStruct=%d newestSelf=%d size=%d oldSize=%d events=%d,%d,%d diagnostic=%s"),
            GlobalFailure, int32(Result), Fixture.FindStruct() == OldStruct.Get(), OldStruct->GetNewestVersion() == OldStruct.Get(),
            OldStruct->GetStructureSize(), OldSize, StructEvents, FullEvents, PostEvents, *Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Failed, Result, *Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
        ASSERT_THAT(IsTrue(Sdk == Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(IsTrue(Fixture.FindStruct() == OldStruct.Get()));
        ASSERT_THAT(IsTrue(OldStruct->GetNewestVersion() == OldStruct.Get()));
        ASSERT_THAT(IsTrue(OldStruct->ScriptType == OldType));
        ASSERT_THAT(IsTrue(OldStruct->GetCppStructOps() == OldOps));
        ASSERT_THAT(AreEqual(OldStructPath, OldStruct->GetPathName()));
        ASSERT_THAT(AreEqual(OldSize, OldStruct->GetStructureSize()));
        ASSERT_THAT(IsTrue(Value == FindFProperty<FIntProperty>(OldStruct.Get(), TEXT("Value"))));
        ASSERT_THAT(IsTrue(Label == FindFProperty<FStrProperty>(OldStruct.Get(), TEXT("Label"))));
        ASSERT_THAT(AreEqual(OldValueOffset, Value->GetOffset_ForInternal()));
        ASSERT_THAT(AreEqual(OldLabelOffset, Label->GetOffset_ForInternal()));
        ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(OldStruct.Get(), TEXT("Bonus"))));
        ASSERT_THAT(IsTrue(Fixture.Runtime.FindScriptClass(TEXT("UStructFailureProbe")) == OldClass));
        ASSERT_THAT(IsTrue(Payload == FindFProperty<FStructProperty>(OldClass, TEXT("Payload"))));
        ASSERT_THAT(IsTrue(Payload->Struct == OldStruct.Get()));
        ASSERT_THAT(IsTrue(Object->GetClass() == OldClass));
        ASSERT_THAT(AreEqual(OldObjectPath, Object->GetPathName()));
        ASSERT_THAT(AreEqual(42, Value->GetPropertyValue_InContainer(ObjectPayload)));
        ASSERT_THAT(AreEqual(FString(TEXT("retained")), Label->GetPropertyValue_InContainer(ObjectPayload)));
        void* CdoPayload = Payload->ContainerPtrToValuePtr<void>(OldClass->GetDefaultObject());
        ASSERT_THAT(AreEqual(3, Value->GetPropertyValue_InContainer(CdoPayload)));
        ASSERT_THAT(AreEqual(FString(TEXT("initial")), Label->GetPropertyValue_InContainer(CdoPayload)));
        ASSERT_THAT(IsTrue(OldRead == OldClass->FindFunctionByName(TEXT("Read"))));
        int32 Read = 0; Object->ProcessEvent(OldRead, &Read);
        ASSERT_THAT(AreEqual(42, Read));
        ASSERT_THAT(AreEqual(0, StructEvents)); ASSERT_THAT(AreEqual(0, FullEvents)); ASSERT_THAT(AreEqual(0, PostEvents));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Divide by zero"))));
        auto NativeAfter = MakeUnique<FStructOnScope>(OldStruct.Get());
        OldStruct->CopyScriptStruct(NativeAfter->GetStructMemory(), NativeBefore->GetStructMemory());
        ASSERT_THAT(AreEqual(71, Value->GetPropertyValue_InContainer(NativeAfter->GetStructMemory())));
        ASSERT_THAT(AreEqual(FString(TEXT("native-before")), Label->GetPropertyValue_InContainer(NativeAfter->GetStructMemory())));
        NativeAfter.Reset(); NativeBefore.Reset();
        ASSERT_THAT(IsTrue(Fixture.Write(FStructFailureFixture::Code(true))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied,
            Fixture.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural), *Fixture.Runtime.GetDiagnostic()));
        UASStruct* NewStruct = Fixture.FindStruct();
        ASSERT_THAT(IsNotNull(NewStruct)); ASSERT_THAT(IsTrue(NewStruct != OldStruct.Get()));
        ASSERT_THAT(IsTrue(OldStruct->GetNewestVersion() == NewStruct));
        UClass* NewClass = Fixture.Runtime.FindScriptClass(TEXT("UStructFailureProbe"));
        ASSERT_THAT(IsNotNull(NewClass)); ASSERT_THAT(IsTrue(NewClass != OldClass));
        FStructProperty* NewPayload = FindFProperty<FStructProperty>(NewClass, TEXT("Payload"));
        ASSERT_THAT(IsNotNull(NewPayload)); ASSERT_THAT(IsTrue(NewPayload->Struct == NewStruct));
        TStrongObjectPtr<UObject> Fresh(NewObject<UObject>(GetTransientPackage(), NewClass));
        ASSERT_THAT(IsNotNull(Fresh.Get()));
        UFunction* NewRead = NewClass->FindFunctionByName(TEXT("Read"));
        ASSERT_THAT(IsNotNull(NewRead));
        Read = 0; Fresh->ProcessEvent(NewRead, &Read);
        ASSERT_THAT(AreEqual(12, Read));
        ASSERT_THAT(AreEqual(1, StructEvents)); ASSERT_THAT(AreEqual(1, FullEvents)); ASSERT_THAT(AreEqual(1, PostEvents));
        ASSERT_THAT(IsTrue(Sdk == Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineCreateCount()));
        TestRunner->AddInfo(FString::Printf(TEXT("Structural struct recovery: global=%d oldLayout=1 oldObject=42,retained oldCdo=3,initial nativeCopy=71,native-before rejectedEvents=0 retryVersion=1 freshCode=12 retryEvents=1,1,1 sameRuntime=1"), GlobalFailure));
    }
    TEST_METHOD(GlobalInitializerFailureRetainsStructLayoutValuesAndOperations) { Verify(true); }
    TEST_METHOD(DefaultFailureRetainsStructLayoutValuesAndOperations) { Verify(false); }
};
#endif
