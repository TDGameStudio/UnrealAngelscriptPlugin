#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    struct FRuntimeGlobalInitializationFixture
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString ClassName = TEXT("URuntimeGlobalInitialization_") + Id;
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/global-initialization") / Id);
        bool Write(const FString& Source) const
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source.Replace(TEXT("URuntimeGlobalInitialization"), *ClassName), *(Root / TEXT("Globals.as")));
        }
        FAngelscriptRuntimeStartupRequest Request() const
        {
            FAngelscriptRuntimeStartupRequest Result{true, true};
            Result.SourceRoots.Add(Root);
            Result.ScriptPackageName = TEXT("/Script/AngelscriptGlobalInitialization_") + Id;
            return Result;
        }
    };
    int32 ReadGlobalProbe(UObject* Object)
    {
        UFunction* Function = Object ? Object->FindFunction(TEXT("Read")) : nullptr;
        if (!Function) return MIN_int32;
        struct FResult { int32 ReturnValue = MIN_int32; } Result;
        Object->ProcessEvent(Function, &Result);
        return Result.ReturnValue;
    }
}

struct FBindFixture_RuntimeGlobalInitializationTests_GlobalInitialization_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void ScalarInitializerRunsBeforeClassDefaultsAndPersists()
    {
        FRuntimeGlobalInitializationFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "int Seed = 23;\n"
            "class URuntimeGlobalInitialization {\n"
            " UPROPERTY() int Captured = Seed;\n"
            " UFUNCTION() int Read() { return Seed; }\n"
            " UFUNCTION() void Advance() { Seed += 1; }\n}\n"))));
        FAngelscriptRuntime Runtime;
        Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(Fixture.ClassName);
        ASSERT_THAT(IsNotNull(Class));
        FIntProperty* Captured = FindFProperty<FIntProperty>(Class, TEXT("Captured"));
        ASSERT_THAT(IsNotNull(Captured));
        ASSERT_THAT(AreEqual(23, Captured->GetPropertyValue_InContainer(Class->GetDefaultObject()), TEXT("Globals are initialized before class default expressions execute")));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(AreEqual(23, ReadGlobalProbe(Object.Get())));
        UFunction* Advance = Class->FindFunctionByName(TEXT("Advance"));
        ASSERT_THAT(IsNotNull(Advance));
        Object->ProcessEvent(Advance, nullptr);
        ASSERT_THAT(AreEqual(24, ReadGlobalProbe(Object.Get())));
        Runtime.Start(Fixture.Request());
        ASSERT_THAT(AreEqual(24, ReadGlobalProbe(Object.Get()), TEXT("Repeated Start does not reinitialize live globals")));
        ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineCreateCount()));
    }

    void FunctionInitializersRunOnceInDeclarationOrder()
    {
        FRuntimeGlobalInitializationFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "int InitializerCalls;\n"
            "int MakeSeed() { InitializerCalls += 1; return 23; }\n"
            "int Seed = MakeSeed(); int Dependent = Seed + 4;\n"
            "class URuntimeGlobalInitialization {\n"
            " UPROPERTY() int Captured = Dependent;\n"
            " UFUNCTION() int Read() { return InitializerCalls * 1000 + Seed * 10 + Dependent; }\n}\n"))));
        FAngelscriptRuntime Runtime;
        Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(Fixture.ClassName);
        ASSERT_THAT(IsNotNull(Class));
        FIntProperty* Captured = FindFProperty<FIntProperty>(Class, TEXT("Captured"));
        ASSERT_THAT(IsNotNull(Captured));
        ASSERT_THAT(AreEqual(27, Captured->GetPropertyValue_InContainer(Class->GetDefaultObject())));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(AreEqual(1257, ReadGlobalProbe(Object.Get())));
        ASSERT_THAT(AreEqual(1257, ReadGlobalProbe(Object.Get())));
    }

    void NumericWidthsKeepTheirDeclaredStorage()
    {
        FRuntimeGlobalInitializationFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "int64 Wide = 4294967303; uint8 Small = 250; double Fraction = 9.5;\n"
            "class URuntimeGlobalInitialization { UFUNCTION() int Read() { return int(Wide - 4294967296) * 100 + int(Small) + int(Fraction * 2.0); } }\n"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(Fixture.ClassName); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(AreEqual(969, ReadGlobalProbe(Object.Get())));
    }
    void RuntimeOwnersInitializeIndependentMutableStorage()
    {
        const FString Source(TEXT("int Seed = 23; class URuntimeGlobalInitialization { UFUNCTION() int Read() { return Seed++; } }"));
        FRuntimeGlobalInitializationFixture A, B;
        ASSERT_THAT(IsTrue(A.Write(Source) && B.Write(Source)));
        FAngelscriptRuntime First, Second;
        First.Start(A.Request()); ASSERT_THAT(IsTrue(First.IsReady(), *First.GetDiagnostic()));
        UClass* FirstClass = First.FindScriptClass(A.ClassName); ASSERT_THAT(IsNotNull(FirstClass));
        TStrongObjectPtr<UObject> FirstObject(NewObject<UObject>(GetTransientPackage(), FirstClass));
        ASSERT_THAT(AreEqual(23, ReadGlobalProbe(FirstObject.Get())));
        ASSERT_THAT(AreEqual(24, ReadGlobalProbe(FirstObject.Get())));
        Second.Start(B.Request()); ASSERT_THAT(IsTrue(Second.IsReady(), *Second.GetDiagnostic()));
        UClass* SecondClass = Second.FindScriptClass(B.ClassName); ASSERT_THAT(IsNotNull(SecondClass));
        TStrongObjectPtr<UObject> SecondObject(NewObject<UObject>(GetTransientPackage(), SecondClass));
        ASSERT_THAT(AreEqual(23, ReadGlobalProbe(SecondObject.Get())));
        ASSERT_THAT(AreEqual(25, ReadGlobalProbe(FirstObject.Get())));
    }
    void ExceptionRejectsCandidateAndRetryStartsFresh()
    {
        FRuntimeGlobalInitializationFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "int Zero; int Good = 23; int Broken = 100 / Zero;\n"
            "class URuntimeGlobalInitialization { UFUNCTION() int Read() { return Good; } }\n"))));
        int32 ReadyNotifications = 0;
        FAngelscriptRuntime Runtime;
        Runtime.OnInitialGenerationReady().AddLambda([&]() { ++ReadyNotifications; });
        Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsFalse(Runtime.IsReady()));
        ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
        ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
        ASSERT_THAT(AreEqual(0, Runtime.GetPublishedModuleCount()));
        ASSERT_THAT(AreEqual(0, ReadyNotifications));
        ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
        ASSERT_THAT(IsNull(Runtime.FindScriptClass(Fixture.ClassName)));
        ASSERT_THAT(IsNull(FindObject<UPackage>(nullptr, *Fixture.Request().ScriptPackageName)));
        ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("Broken")), *Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")), *Runtime.GetDiagnostic()));
        Runtime.Stop();
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("int Seed = 31; class URuntimeGlobalInitialization { UFUNCTION() int Read() { return Seed; } }"))));
        Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        ASSERT_THAT(AreEqual(1, ReadyNotifications));
        ASSERT_THAT(AreEqual(uint32(2), Runtime.GetNativeEngineCreateCount()));
        UClass* Class = Runtime.FindScriptClass(Fixture.ClassName); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(AreEqual(31, ReadGlobalProbe(Object.Get())));
    }
    void NativeValuesInitializeBeforeClassDefaultsAndPersist()
    {
        FRuntimeGlobalInitializationFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "FString Label = \"startup\"; FVector Origin = FVector(4.0, 5.0, 6.0);\n"
            "class URuntimeGlobalInitialization {\n"
            " UPROPERTY() FString CapturedLabel = Label; UPROPERTY() FVector CapturedOrigin = Origin;\n"
            " UFUNCTION() int Read() { return Label.Len() * 100 + int(Origin.X); }\n"
            " UFUNCTION() void Advance() { Label = \"advanced\"; Origin = FVector(7.0, 8.0, 9.0); }\n}\n"))));
        FAngelscriptRuntime Runtime;
        Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(Fixture.ClassName); ASSERT_THAT(IsNotNull(Class));
        FStrProperty* Label = FindFProperty<FStrProperty>(Class, TEXT("CapturedLabel")); ASSERT_THAT(IsNotNull(Label));
        FStructProperty* Origin = FindFProperty<FStructProperty>(Class, TEXT("CapturedOrigin")); ASSERT_THAT(IsNotNull(Origin));
        UObject* Defaults = Class->GetDefaultObject();
        ASSERT_THAT(AreEqual(FString(TEXT("startup")), Label->GetPropertyValue_InContainer(Defaults)));
        ASSERT_THAT(IsTrue(*Origin->ContainerPtrToValuePtr<FVector>(Defaults) == FVector(4.0, 5.0, 6.0)));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(AreEqual(704, ReadGlobalProbe(Object.Get())));
        UFunction* Advance = Class->FindFunctionByName(TEXT("Advance")); ASSERT_THAT(IsNotNull(Advance));
        Object->ProcessEvent(Advance, nullptr);
        ASSERT_THAT(AreEqual(807, ReadGlobalProbe(Object.Get())));
        Runtime.Start(Fixture.Request());
        ASSERT_THAT(AreEqual(807, ReadGlobalProbe(Object.Get())));
        ASSERT_THAT(AreEqual(FString(TEXT("startup")), Label->GetPropertyValue_InContainer(Defaults), TEXT("The class default retains an independent native value copy")));
    }
    void NativeGlobalsWithoutInitializersRunDefaultConstructors()
    {
        FRuntimeGlobalInitializationFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "FString Label; FVector Origin; class URuntimeGlobalInitialization {\n"
            " UFUNCTION() int Read() { return Label.Len() + int(Origin.X + Origin.Y + Origin.Z); }\n"
            " UFUNCTION() void Advance() { Label = \"a\"; Origin = FVector(3.0, 4.0, 5.0); }\n}\n"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(Fixture.ClassName); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(AreEqual(0, ReadGlobalProbe(Object.Get())));
        UFunction* Advance = Class->FindFunctionByName(TEXT("Advance")); ASSERT_THAT(IsNotNull(Advance));
        Object->ProcessEvent(Advance, nullptr);
        ASSERT_THAT(AreEqual(13, ReadGlobalProbe(Object.Get())));
    }
    void NativeValuesBeforeAnInitializerExceptionReleaseAndRetry()
    {
        FRuntimeGlobalInitializationFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "FString Label = \"owned\"; FVector Origin = FVector(3.0, 4.0, 5.0); int Zero; int Broken = 100 / Zero;\n"
            "class URuntimeGlobalInitialization { UFUNCTION() int Read() { return Label.Len(); } }\n"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsFalse(Runtime.IsReady()));
        ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("Broken")), *Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")), *Runtime.GetDiagnostic()));
        ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
        ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
        Runtime.Stop();
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("FString Label = \"recovered\"; class URuntimeGlobalInitialization { UFUNCTION() int Read() { return Label.Len(); } }"))));
        Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(Fixture.ClassName); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        ASSERT_THAT(AreEqual(9, ReadGlobalProbe(Object.Get())));
    }
};

TEST_CASE("AngelscriptBind.Bindings.GlobalInitialization.ScalarInitializerRunsBeforeClassDefaultsAndPersists", "[Bindings][GlobalInitialization]")
{
	FBindFixture_RuntimeGlobalInitializationTests_GlobalInitialization_0 FixtureInstance;
	FixtureInstance.ScalarInitializerRunsBeforeClassDefaultsAndPersists();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalInitialization.FunctionInitializersRunOnceInDeclarationOrder", "[Bindings][GlobalInitialization]")
{
	FBindFixture_RuntimeGlobalInitializationTests_GlobalInitialization_0 FixtureInstance;
	FixtureInstance.FunctionInitializersRunOnceInDeclarationOrder();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalInitialization.NumericWidthsKeepTheirDeclaredStorage", "[Bindings][GlobalInitialization]")
{
	FBindFixture_RuntimeGlobalInitializationTests_GlobalInitialization_0 FixtureInstance;
	FixtureInstance.NumericWidthsKeepTheirDeclaredStorage();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalInitialization.RuntimeOwnersInitializeIndependentMutableStorage", "[Bindings][GlobalInitialization]")
{
	FBindFixture_RuntimeGlobalInitializationTests_GlobalInitialization_0 FixtureInstance;
	FixtureInstance.RuntimeOwnersInitializeIndependentMutableStorage();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalInitialization.ExceptionRejectsCandidateAndRetryStartsFresh", "[Bindings][GlobalInitialization]")
{
	FBindFixture_RuntimeGlobalInitializationTests_GlobalInitialization_0 FixtureInstance;
	FixtureInstance.ExceptionRejectsCandidateAndRetryStartsFresh();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalInitialization.NativeValuesInitializeBeforeClassDefaultsAndPersist", "[Bindings][GlobalInitialization]")
{
	FBindFixture_RuntimeGlobalInitializationTests_GlobalInitialization_0 FixtureInstance;
	FixtureInstance.NativeValuesInitializeBeforeClassDefaultsAndPersist();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalInitialization.NativeGlobalsWithoutInitializersRunDefaultConstructors", "[Bindings][GlobalInitialization]")
{
	FBindFixture_RuntimeGlobalInitializationTests_GlobalInitialization_0 FixtureInstance;
	FixtureInstance.NativeGlobalsWithoutInitializersRunDefaultConstructors();
}
TEST_CASE("AngelscriptBind.Bindings.GlobalInitialization.NativeValuesBeforeAnInitializerExceptionReleaseAndRetry", "[Bindings][GlobalInitialization]")
{
	FBindFixture_RuntimeGlobalInitializationTests_GlobalInitialization_0 FixtureInstance;
	FixtureInstance.NativeValuesBeforeAnInitializerExceptionReleaseAndRetry();
}

#endif
