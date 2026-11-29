#include "BindTestHarness.h"
#include "Framework/RuntimeCompilationTestOwner.h"
#include "Dump/AngelscriptStateDump.h"
#include "Dump/AngelscriptStateSnapshot.h"
#include "Core/AngelscriptEngine.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_definitions.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
namespace SnapshotLiveTypeControlsPrivate
{
static int32 ReadCount(FAngelscriptEngine& Owner)
{
    const auto Snapshot=FAngelscriptStateDump::CaptureSnapshot(Owner);
    for(const auto& Row:Snapshot.Rows)if(Row.Category==TEXT("AsEngineInternal")&&Row.Identity==TEXT("ScriptEngine")&&Row.Field==TEXT("AllScriptDeclaredTypeCount"))return FCString::Atoi(*Row.Value);
    return INDEX_NONE;
}
static TSharedRef<FAngelscriptModuleDesc> MakeModule(const TCHAR* Name,const TCHAR* Code)
{
    auto Module=MakeShared<FAngelscriptModuleDesc>();Module->ModuleName=Name;auto& Section=Module->Code.AddDefaulted_GetRef();
    Section.RelativeFilename=Module->ModuleName+TEXT(".as");Section.AbsoluteFilename=FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/snapshot-type-control")/Section.RelativeFilename;
    Section.Code=Code;Section.CodeHash=int64(FCrc::StrCrc32(Code));Module->CodeHash=Section.CodeHash;return Module;
}
struct FBindFixture_RuntimeSnapshotLiveTypeControls_SnapshotLiveTypeControls_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void CountsPublishedScriptTypesWithoutHostOrWithdrawnDuplicates()
    {
        FString Diagnostic;auto Owner=FAngelscriptRuntimeTestOwner::Create(Diagnostic);ASSERT_THAT(IsTrue(bool(Owner),*Diagnostic));if(!Owner)return;
        FAngelscriptEngineScope Scope(*Owner);auto* SDK=static_cast<asCScriptEngine*>(Owner->GetScriptEngine());
        const int32 Before=ReadCount(*Owner);ASSERT_THAT(IsTrue(Before>=0));
        const auto Alpha=MakeModule(TEXT("SnapshotLiveAlpha"),TEXT("class FSnapshotLiveAlpha{int Value;}"));
        TArray<TSharedRef<FAngelscriptModuleDesc>> Out;ASSERT_THAT(AreEqual(ECompileResult::FullyHandled,Owner->CompileModules(ECompileType::FullReload,{Alpha},Out)));
        ASSERT_THAT(AreEqual(Before+1,ReadCount(*Owner)));
        auto KeepOld=Alpha->RuntimeDefinitions;ASSERT_THAT(IsTrue(KeepOld.IsValid()));
        const auto Beta=MakeModule(TEXT("SnapshotLiveBeta"),TEXT("enum ESnapshotLiveBeta{One,Two}"));
        ASSERT_THAT(AreEqual(ECompileResult::FullyHandled,Owner->CompileModules(ECompileType::FullReload,{Beta},Out)));
        ASSERT_THAT(AreEqual(Before+2,ReadCount(*Owner)));
        TArray<asCDefinitions*> Withdraw={KeepOld->Get()};SDK->UnpublishDefinitionSets(Withdraw);
        Owner->DiscardModule(TEXT("SnapshotLiveAlpha"));ASSERT_THAT(AreEqual(Before+1,ReadCount(*Owner)));
        ASSERT_THAT(IsNull(SDK->FindType("","FSnapshotLiveAlpha")));
        ASSERT_THAT(IsTrue(KeepOld.IsValid()));Withdraw={Beta->RuntimeDefinitions->Get()};SDK->UnpublishDefinitionSets(Withdraw);Owner->DiscardModule(TEXT("SnapshotLiveBeta"));
        ASSERT_THAT(AreEqual(Before,ReadCount(*Owner)));
    }
};

TEST_CASE("AngelscriptBind.Bindings.SnapshotLiveTypeControls.CountsPublishedScriptTypesWithoutHostOrWithdrawnDuplicates", "[Bindings][SnapshotLiveTypeControls]")
{
	FBindFixture_RuntimeSnapshotLiveTypeControls_SnapshotLiveTypeControls_0 FixtureInstance;
	FixtureInstance.CountsPublishedScriptTypesWithoutHostOrWithdrawnDuplicates();
}

}
#endif
