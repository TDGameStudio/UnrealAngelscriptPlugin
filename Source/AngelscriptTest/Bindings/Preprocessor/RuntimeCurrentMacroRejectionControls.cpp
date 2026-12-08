#include "CQTest.h"
#include "RuntimeCompilerStringMetadataUtils.h"
#include "StartAngelscriptHeaders.h"
#include "as_objecttype.h"
#include "EndAngelscriptHeaders.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace CurrentMacroRejectionControlsPrivate
{
using namespace CompilerStringMetadataUtils;
static bool CheckRejected(FAutomationTestBase& Test,const FString& Source,const TCHAR* Expected,int32 Row,int32 Column)
{
    FCurrentCompilerStringRuntime Fixture(Test);auto* Engine=Fixture.Start();
    if(!Test.TestNotNull(TEXT("Current rejection owns a live Runtime"),Engine))return false;
    FAngelscriptEngineScope Scope(*Engine);
    const int32 Before=Fixture.Runtime.CompiledOwner->GetPublishedModuleCount();
    FAngelscriptCompileTraceSummary Summary;
    const FName ModuleName(TEXT("CurrentMacroRejected"));
    const bool Compiled=CompileModuleWithSummary(&Fixture,ECompileType::FullReload,ModuleName,TEXT("CurrentMacroRejected.as"),Source,true,Summary,true);
    bool Passed=Test.TestFalse(TEXT("Current contract rejects complete original source"),Compiled);
    Passed&=Test.TestEqual(TEXT("Current rejected source has Error result"),Summary.CompileResult,ECompileResult::Error);
    Passed&=Test.TestTrue(TEXT("Current rejection actually preprocesses authored file"),Summary.bUsedPreprocessor);
    Passed&=Test.TestTrue(TEXT("Find exact primary diagnostic,row,column and source"),Summary.Diagnostics.ContainsByPredicate([&](const FAngelscriptCompileTraceDiagnosticSummary& D)
    {
        TArray<FString> Lines;D.Message.ParseIntoArrayLines(Lines);
        return D.bIsError&&D.Row==Row&&D.Column==Column&&FPaths::GetCleanFilename(D.Section)==TEXT("CurrentMacroRejected.as")
            &&Lines.Num()>0&&Lines[0]==Expected;
    }));
    if(!Passed)for(const auto& D:Summary.Diagnostics)Test.AddInfo(FString::Printf(TEXT("CurrentMacroDiagnostic %s:%d:%d %s"),*D.Section,D.Row,D.Column,*D.Message));
    Passed&=Test.TestTrue(TEXT("Rejected candidate preserves existing Runtime readiness"),Fixture.Runtime.CompiledOwner->IsReady());
    Passed&=Test.TestEqual(TEXT("Rejected candidate publishes no new modules"),Fixture.Runtime.CompiledOwner->GetPublishedModuleCount(),Before);
    const auto Rejected=Engine->GetModuleByModuleName(ModuleName.ToString());
    Passed&=Test.TestTrue(TEXT("Rejected module has no active executable"),!Rejected.IsValid()||!Rejected->ScriptModule);
    return Passed;
}
TEST_CLASS_WITH_FLAGS(CurrentMacroRejectionControls,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(UInterfaceMacroUsesCurrentLocatedDiagnostic)
    {
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UINTERFACE()
			interface ICoverageMacrosUnsupportedUInterface
			{
				void Execute();
			}
			)AS"));
        ASSERT_THAT(IsTrue(CheckRejected(*TestRunner,Source,TEXT("malformed declaration"),1,1)));
    }
    TEST_METHOD(GeneratedBodyUsesCurrentLocatedDiagnostic)
    {
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			interface ICoverageMacrosUnsupportedGeneratedBodyInterface
			{
				GENERATED_BODY()
			}
			)AS"));
        ASSERT_THAT(IsTrue(CheckRejected(*TestRunner,Source,TEXT("malformed declaration"),3,2)));
    }
    TEST_METHOD(UDelegateMacroUsesCurrentLocatedDiagnostic)
    {
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UDELEGATE()
			delegate void FCoverageUnsupportedUDelegate(int Value);
			)AS"));
        ASSERT_THAT(IsTrue(CheckRejected(*TestRunner,Source,TEXT("malformed declaration"),1,1)));
    }
    TEST_METHOD(UParamMacroUsesCurrentLocatedDiagnostic)
    {
        // Plan 4 aligns UPARAM(ref) with UE C++ UHT inside UFUNCTION parameter lists.
        FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;FAngelscriptEngineScope Scope(*Engine);
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageMacrosUParamActor : AActor
			{
				UFUNCTION(BlueprintCallable, Category="Testing")
				void ProcessValue(
					UPARAM(DisplayName="Input Number") int InValue,
					UPARAM(DisplayName="Result", ref) int& OutResult)
				{
				}
			}
			)AS"));
        FAngelscriptCompileTraceSummary Summary;
        ASSERT_THAT(IsTrue(CompileModuleWithSummary(&Fixture,ECompileType::FullReload,FName(TEXT("CurrentMacroUParam")),TEXT("CurrentMacroUParam.as"),Source,true,Summary,true)));
        ASSERT_THAT(IsTrue(Summary.bCompileSucceeded));
    }
    TEST_METHOD(OriginalPlainScriptInterfacePublishesActualInterfaceMetadata)
    {
        FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;FAngelscriptEngineScope Scope(*Engine);
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			interface ICoverageMacrosScriptInterface
			{
				void Execute();
			}
			)AS"));
        FAngelscriptCompileTraceSummary Summary;
        const FName ModuleName(TEXT("CurrentMacroInterface"));
        ASSERT_THAT(IsTrue(CompileModuleWithSummary(&Fixture,ECompileType::FullReload,ModuleName,TEXT("CurrentMacroInterface.as"),Source,true,Summary,true)));
        ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor));ASSERT_THAT(IsTrue(Summary.bCompileSucceeded));
        ASSERT_THAT(AreEqual(1,Summary.CompiledModuleCount));
        const auto Module=Engine->GetModuleByModuleName(ModuleName.ToString());
        ASSERT_THAT(IsTrue(Module.IsValid()&&Module->ScriptModule));if(!Module.IsValid()||!Module->ScriptModule)return;
        auto* Type=Module->ScriptModule->GetTypeInfoByName("ICoverageMacrosScriptInterface");
        ASSERT_THAT(IsNotNull(Type));if(!Type)return;
        ASSERT_THAT(IsTrue((Type->GetFlags()&asOBJ_SCRIPT_OBJECT)!=0));
        ASSERT_THAT(IsTrue(static_cast<asCObjectType*>(Type)->IsInterface()));
        ASSERT_THAT(AreEqual(asUINT(1),Type->GetMethodCount()));
        auto* Method=Type->GetMethodByIndex(0);ASSERT_THAT(IsNotNull(Method));if(!Method)return;
        ASSERT_THAT(AreEqual(FString(TEXT("Execute")),FString(UTF8_TO_TCHAR(Method->GetName()))));
        ASSERT_THAT(AreEqual(asTYPEID_VOID,Method->GetReturnTypeId()));
        ASSERT_THAT(AreEqual(asUINT(0),Method->GetParamCount()));
    }
    TEST_METHOD(SameNamedInterfacesKeepModuleAndRuntimeOwnershipAfterPeerStops)
    {
        FCurrentCompilerStringRuntime First(*TestRunner),Second(*TestRunner);
        auto* FirstEngine=First.Start();auto* SecondEngine=Second.Start();
        ASSERT_THAT(IsNotNull(FirstEngine));ASSERT_THAT(IsNotNull(SecondEngine));
        if(!FirstEngine||!SecondEngine)return;
        const FString Source=TEXT("interface IOwnedMacroInterface { void Execute(); }");
        const FName ModuleName(TEXT("OwnedMacroInterface"));
        FAngelscriptCompileTraceSummary A,B;
        ASSERT_THAT(IsTrue(CompileModuleWithSummary(&First,ECompileType::FullReload,ModuleName,TEXT("OwnedMacroInterface.as"),Source,true,A,true)));
        ASSERT_THAT(IsTrue(CompileModuleWithSummary(&Second,ECompileType::FullReload,ModuleName,TEXT("OwnedMacroInterface.as"),Source,true,B,true)));
        auto* FirstModule=FirstEngine->GetScriptEngine()->GetModule("OwnedMacroInterface");
        auto* SecondModule=SecondEngine->GetScriptEngine()->GetModule("OwnedMacroInterface");
        ASSERT_THAT(IsNotNull(FirstModule));ASSERT_THAT(IsNotNull(SecondModule));
        if(!FirstModule||!SecondModule)return;
        auto* FirstType=FirstModule->GetTypeInfoByName("IOwnedMacroInterface");
        auto* SecondType=SecondModule->GetTypeInfoByName("IOwnedMacroInterface");
        ASSERT_THAT(IsNotNull(FirstType));ASSERT_THAT(IsNotNull(SecondType));
        if(!FirstType||!SecondType)return;
        ASSERT_THAT(IsTrue(FirstType!=SecondType));
        ASSERT_THAT(IsTrue(static_cast<asCTypeInfo*>(FirstType)->module==FirstModule));
        ASSERT_THAT(IsTrue(static_cast<asCTypeInfo*>(SecondType)->module==SecondModule));
        First.Runtime.StopCompiled();
        ASSERT_THAT(IsTrue(Second.Runtime.CompiledOwner->IsReady()));
        ASSERT_THAT(IsTrue(SecondModule->GetTypeInfoByName("IOwnedMacroInterface")==SecondType));
        ASSERT_THAT(IsTrue(static_cast<asCObjectType*>(SecondType)->IsInterface()));
        ASSERT_THAT(AreEqual(asUINT(1),SecondType->GetMethodCount()));
        auto* Method=SecondType->GetMethodByIndex(0);ASSERT_THAT(IsNotNull(Method));if(!Method)return;
        ASSERT_THAT(AreEqual(FString(TEXT("Execute")),FString(UTF8_TO_TCHAR(Method->GetName()))));
    }
};
}
#endif
