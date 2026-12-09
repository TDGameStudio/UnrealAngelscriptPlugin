#include "RuntimePreprocessorTestUtils.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptPreprocessorClassFile
{
using namespace AngelscriptPreprocessorTestUtils;

struct FRuntimeClassFixture
{
    FRuntimeLiteralFixture Engine;
    explicit FRuntimeClassFixture(FAutomationTestBase& Test) : Engine(Test) {}
    bool IsValid() { return Engine.EnsurePreprocessOwner(); }
    FRuntimeLiteralFixture& GetEngine() { return Engine; }
};

UClass* FindGeneratedClass(FRuntimeLiteralFixture* Fixture, const TCHAR* Name)
{ return Fixture && Fixture->CompiledOwner ? Fixture->CompiledOwner->FindScriptClass(Name) : nullptr; }

bool InvokeSeed(FAutomationTestBase& Test, FRuntimeLiteralFixture& Fixture, UObject* Object)
{
    if (!Test.TestNotNull(TEXT("Seed object exists"), Object)) return false;
    UFunction* Function = Object->GetClass()->FindFunctionByName(TEXT("GetSeedValue"));
    if (!Test.TestNotNull(TEXT("Published seed keeps its original function"), Function)) return false;
    FAngelscriptEngineScope Scope(*Fixture.PreprocessContext());
    struct FParameters { int32 ReturnValue = 0; } Parameters;
    Object->ProcessEvent(Function, &Parameters);
    return Test.TestEqual(TEXT("Published seed function still returns one"), Parameters.ReturnValue, 1);
}

struct FBindFixture_RuntimePreprocessorClassTests_PreprocessorClasses_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void UnknownSuperTypeReportsDiagnostic()
	{
		using namespace PreprocessorTestHelpers;


		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		Engine.ResetDiagnostics();
		Engine.ClearEmittedDiagnostics();

		FFixtureFile File(TEXT("Tests/Preprocessor/Classes/UnknownSuperType.as"), TEXT(R"(
UCLASS()
class UUnknownSuperCarrier : UMissingBaseType
{
}
)"));

		auto Result = RunPreprocess(Engine, File);

		AssertPreprocessFailed(*TestRunner, Result);
		AssertErrorCount(*TestRunner, Result, 1);
		AssertDiagnosticContains(*TestRunner, Result,
			TEXT("Class UUnknownSuperCarrier has an unknown super type UMissingBaseType."));
		AssertDiagnosticAt(*TestRunner, Result,
			TEXT("unknown super type"), 2, 1);

		const FAngelscriptModuleDesc* Module = Result.FindModule(
			TEXT("Tests.Preprocessor.Classes.UnknownSuperType"));
		ASSERT_THAT(IsNotNull(Module, TEXT("Module should exist for inspection")));
        if (!Module) return;
		ASSERT_THAT(AreEqual(1, Module->Code.Num(), TEXT("Single-pass AST lowering retains raw source section while failing compilation")));
		ASSERT_THAT(AreEqual(0, Module->Classes.Num(), TEXT("Should have no class descriptors")));

        TestRunner->AddInfo(TEXT("PreprocessorUnknownSuper Diagnostic=2:1 Errors=1 RawCode=1 Classes=0"));
		}
	}

		void DuplicateClassNameAcrossHotReloadBatchReportsConflict()
	{
		using namespace PreprocessorTestHelpers;

		// This test requires an isolated engine to seed a module first
		FRuntimeClassFixture Fixture(*TestRunner);
		ASSERT_THAT(IsTrue(Fixture.IsValid(), TEXT("Should acquire isolated engine")));

		FRuntimeLiteralFixture& Engine = Fixture.GetEngine();

		// Seed first module
		Engine.ResetDiagnostics();
		FCompileObservation SeedSummary;
		const bool bSeedCompiled = CompileModuleWithSummary(
			&Engine, ECompileType::FullReload,
			FName(TEXT("Tests.Preprocessor.First")),
			TEXT("Tests/Preprocessor/First.as"),
			TEXT(R"(
UCLASS()
class UDuplicateCarrier : UObject
{
    UFUNCTION()
    int GetSeedValue()
    {
        return 1;
    }
}
)"),
			true, SeedSummary);

		ASSERT_THAT(IsTrue(bSeedCompiled, TEXT("Seed should compile")));
		ASSERT_THAT(IsNotNull(
			FindGeneratedClass(&Engine, TEXT("UDuplicateCarrier")),
			TEXT("Seeded class should be published")));

        if (!bSeedCompiled) return;
        UClass* SeedClass = FindGeneratedClass(&Engine, TEXT("UDuplicateCarrier"));
        if (!TestRunner->TestNotNull(TEXT("Real seed class exists before conflict"), SeedClass)) return;
        Engine.bUseCompiledOwnerForPreprocess = true;
        auto* SeedContext = Engine.PreprocessContext();
        if (!TestRunner->TestNotNull(TEXT("Conflict preprocessing uses compiled seed context"), SeedContext)) return;
        TStrongObjectPtr<UObject> SeedObject(NewObject<UObject>(GetTransientPackage(), SeedClass));
        if (!InvokeSeed(*TestRunner, Engine, SeedObject.Get())) return;
        TestRunner->AddInfo(TEXT("PreprocessorClassSeed Published=1 GetSeedValue=1 WarmContext=1"));

		// Now preprocess a batch where both files declare UDuplicateCarrier
		Engine.ResetDiagnostics();
		Engine.ClearEmittedDiagnostics();


		FFixtureFile FirstFile(TEXT("Tests/Preprocessor/First.as"), TEXT(R"(
UCLASS()
class UDuplicateCarrier : UObject
{
    UFUNCTION()
    int GetHotReloadValue()
    {
        return 2;
    }
}
)"));

		FFixtureFile SecondFile(TEXT("Tests/Preprocessor/Second.as"), TEXT(R"(
UCLASS()
class UDuplicateCarrier : UObject
{
}
)"));

		TArray<FFixtureFile> Files;
		Files.Emplace(MoveTemp(FirstFile));
		Files.Emplace(MoveTemp(SecondFile));

		auto Result = RunPreprocess(Engine, Files);

		AssertPreprocessFailed(*TestRunner, Result);
		ASSERT_THAT(AreEqual(2, Result.Modules.Num(), TEXT("Should keep both module descriptors")));
		AssertDiagnosticContains(*TestRunner, Result,
			TEXT("Cannot declare class UDuplicateCarrier in module Tests.Preprocessor.Second"));
		AssertDiagnosticAt(*TestRunner, Result,
			TEXT("Cannot declare class UDuplicateCarrier"), 2, 1);

		// Second module should not have the duplicate class
		FAngelscriptModuleDesc* SecondModule = Result.FindModule(TEXT("Tests.Preprocessor.Second"));
		if (SecondModule != nullptr)
		{
			ASSERT_THAT(IsFalse(
				SecondModule->GetClass(TEXT("UDuplicateCarrier")).IsValid(),
				TEXT("Second module should not have duplicate class")));
		}

        bool Stable = TestRunner->TestTrue(TEXT("Rejected batch keeps seed Runtime Ready"), Engine.CompiledOwner->IsReady());
        Stable &= TestRunner->TestEqual(TEXT("Rejected batch keeps the exact seed class"), FindGeneratedClass(&Engine, TEXT("UDuplicateCarrier")), SeedClass);
        Stable &= TestRunner->TestEqual(TEXT("Rejected batch keeps the exact borrowed seed context"), Engine.PreprocessContext(), SeedContext);
        Stable &= TestRunner->TestNull(TEXT("Rejected preprocessor candidate never publishes new function"), SeedClass->FindFunctionByName(TEXT("GetHotReloadValue")));
        Stable &= InvokeSeed(*TestRunner, Engine, SeedObject.Get());
        if (Stable) TestRunner->AddInfo(TEXT("PreprocessorClassConflict Diagnostic=2:1 Modules=2 DuplicateInSecond=0 SeedClassStable=1 GetSeedValue=1"));
	}

};

TEST_CASE("AngelscriptBind.Bindings.PreprocessorClasses.UnknownSuperTypeReportsDiagnostic", "[Bindings][PreprocessorClasses]")
{
	FBindFixture_RuntimePreprocessorClassTests_PreprocessorClasses_0 FixtureInstance;
	FixtureInstance.UnknownSuperTypeReportsDiagnostic();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorClasses.DuplicateClassNameAcrossHotReloadBatchReportsConflict", "[Bindings][PreprocessorClasses]")
{
	FBindFixture_RuntimePreprocessorClassTests_PreprocessorClasses_0 FixtureInstance;
	FixtureInstance.DuplicateClassNameAcrossHotReloadBatchReportsConflict();
}

}
#endif
