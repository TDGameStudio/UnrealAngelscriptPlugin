#include "RuntimePreprocessorTestUtils.h"
#include "AngelscriptSettings.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptPreprocessorStructFile
{
using namespace AngelscriptPreprocessorTestUtils;

struct FVerifySettingsRestored
{
    FAutomationTestBase& Test;
    UAngelscriptSettings& Settings;
    EAngelscriptPropertyEditSpecifier ClassSpec, StructSpec;
    ~FVerifySettingsRestored()
    {
        bool Good = Test.TestEqual(TEXT("Class default edit setting restored"), Settings.DefaultPropertyEditSpecifier, ClassSpec);
        Good &= Test.TestEqual(TEXT("Struct default edit setting restored"), Settings.DefaultPropertyEditSpecifierForStructs, StructSpec);
        if (Good) Test.AddInfo(TEXT("PreprocessorStructSettings ClassSettingRestored=1 StructSettingRestored=1"));
    }
};

bool VerifyRuntimePropertyFlags(FRuntimeLiteralFixture& Fixture, const PreprocessorTestHelpers::FFixtureFile& File)
{
    FAutomationTestBase& Test = Fixture.Test;
    FString Source;
    if (!Test.TestTrue(TEXT("Original struct/default source can be read"), FFileHelper::LoadFileToString(Source, *File.AbsolutePath))) return false;
    FCompileObservation Observation;
    if (!Test.TestTrue(TEXT("Original struct/class source reaches Runtime Ready"), Fixture.Compile(FName(TEXT("Tests.Preprocessor.Structs.DefaultPropertySpecifierUsesStructSettings")), File.RelativePath, Source, Observation))) return false;
    auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
    if (!Test.TestNotNull(TEXT("Published defaults have an owning Runtime context"), Owner)) return false;
    const auto StructDesc = Owner->GetClass(TEXT("FStructDefaultSpecifierCarrier"));
    if (!Test.TestTrue(TEXT("Original struct is published as a script struct"), StructDesc.IsValid() && StructDesc->bIsStruct && StructDesc->Struct)) return false;
    UScriptStruct* Struct = Cast<UScriptStruct>(StructDesc->Struct);
    if (!Test.TestNotNull(TEXT("Published UE script struct exists"), Struct)) return false;
    UClass* Class = Fixture.CompiledOwner->FindScriptClass(TEXT("UClassDefaultSpecifierCarrier"));
    if (!Test.TestNotNull(TEXT("Published UE class exists"), Class)) return false;
    FIntProperty* StructProp = FindFProperty<FIntProperty>(Struct, TEXT("StructValue"));
    FIntProperty* ClassProp = FindFProperty<FIntProperty>(Class, TEXT("ClassValue"));
    if (!Test.TestNotNull(TEXT("Published struct property exists"), StructProp)
        || !Test.TestNotNull(TEXT("Published class property exists"), ClassProp)) return false;
    bool Good = Test.TestTrue(TEXT("Struct UE property is editable"), StructProp->HasAnyPropertyFlags(CPF_Edit));
    Good &= Test.TestTrue(TEXT("Struct UE property disables instance editing"), StructProp->HasAnyPropertyFlags(CPF_DisableEditOnInstance));
    Good &= Test.TestFalse(TEXT("Struct UE property allows template/default editing"), StructProp->HasAnyPropertyFlags(CPF_DisableEditOnTemplate));
    Good &= Test.TestFalse(TEXT("Class UE property is not editable"), ClassProp->HasAnyPropertyFlags(CPF_Edit));
    if (Good) Test.AddInfo(TEXT("PreprocessorStructRuntime StructEdit=1 StructInstanceEdit=0 StructDefaultEdit=1 ClassEdit=0"));
    return Good;
}

struct FBindFixture_RuntimePreprocessorStructTests_PreprocessorStructs_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void InheritanceRejected()
	{
		using namespace PreprocessorTestHelpers;

		static const FString ExpectedMessage =
			TEXT("Error parsing script struct FDerivedStruct. Structs may not inherit from anything.");


		FRuntimeLiteralFixture Engine(*TestRunner);
        if (!Engine.EnsurePreprocessOwner()) return;
		{

		FFixtureFile File(TEXT("Tests/Preprocessor/Structs/InvalidInheritance.as"), TEXT(R"(
USTRUCT() struct FDerivedStruct : FBaseStruct
{
    UPROPERTY() int Value;
}
)"));

		auto Result = RunPreprocess(Engine, File);

		AssertPreprocessFailed(*TestRunner, Result);
		AssertErrorCount(*TestRunner, Result, 1);
		AssertDiagnosticContains(*TestRunner, Result, ExpectedMessage);
		AssertDiagnosticAt(*TestRunner, Result, ExpectedMessage, 1, 11);
		AssertModuleCount(*TestRunner, Result, 1);

        TestRunner->AddInfo(TEXT("PreprocessorStructInheritance Rejected=1 ErrorCount=1 Diagnostic=1:11"));
		}
	}

	void DefaultPropertySpecifierUsesStructSettings()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
        if (!Engine.EnsurePreprocessOwner()) return;
		{

		UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
		ASSERT_THAT(IsNotNull(Settings, TEXT("Should access mutable settings")));
        if (!Settings) return;

		const EAngelscriptPropertyEditSpecifier PrevClassSpec = Settings->DefaultPropertyEditSpecifier;
		const EAngelscriptPropertyEditSpecifier PrevStructSpec = Settings->DefaultPropertyEditSpecifierForStructs;
        FVerifySettingsRestored VerifySettings{*TestRunner, *Settings, PrevClassSpec, PrevStructSpec};
		ON_SCOPE_EXIT
		{
			Settings->DefaultPropertyEditSpecifier = PrevClassSpec;
			Settings->DefaultPropertyEditSpecifierForStructs = PrevStructSpec;
		};

		Settings->DefaultPropertyEditSpecifier = EAngelscriptPropertyEditSpecifier::NotEditable;
		Settings->DefaultPropertyEditSpecifierForStructs = EAngelscriptPropertyEditSpecifier::EditDefaultsOnly;

		FFixtureFile File(TEXT("Tests/Preprocessor/Structs/DefaultPropertySpecifierUsesStructSettings.as"), TEXT(R"(
USTRUCT()
struct FStructDefaultSpecifierCarrier
{
    UPROPERTY() int StructValue;
}

UCLASS()
class UClassDefaultSpecifierCarrier : UObject
{
    UPROPERTY() int ClassValue;
}
)"));

		auto Session = RunPreprocessSession(Engine, File);

		AssertPreprocessSucceeded(*TestRunner, Session.Result);
		AssertErrorCount(*TestRunner, Session.Result, 0);
		AssertNoDiagnostics(*TestRunner, Session.Result);
		AssertModuleCount(*TestRunner, Session.Result, 1);

		FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Session.Result,
			TEXT("Tests.Preprocessor.Structs.DefaultPropertySpecifierUsesStructSettings"));
		if (Module == nullptr)
		{
			return;
		}

		// Check struct property
		const TSharedPtr<FAngelscriptClassDesc> StructDesc = Module->GetClass(TEXT("FStructDefaultSpecifierCarrier"));
		ASSERT_THAT(IsTrue(StructDesc.IsValid(), TEXT("Should find struct descriptor")));
        if (!StructDesc.IsValid()) return;
		ASSERT_THAT(IsTrue(StructDesc->bIsStruct, TEXT("Should be marked as struct")));
		const TSharedPtr<FAngelscriptPropertyDesc> StructProp = StructDesc->GetProperty(TEXT("StructValue"));
		ASSERT_THAT(IsTrue(StructProp.IsValid(), TEXT("Should find StructValue property")));
        if (!StructProp.IsValid()) return;
		ASSERT_THAT(IsTrue(StructProp->bEditableOnDefaults, TEXT("Struct prop: editable on defaults (EditDefaultsOnly)")));
		ASSERT_THAT(IsFalse(StructProp->bEditableOnInstance, TEXT("Struct prop: not editable on instances")));

		// Check class property
		const TSharedPtr<FAngelscriptClassDesc> ClassDesc = Module->GetClass(TEXT("UClassDefaultSpecifierCarrier"));
		ASSERT_THAT(IsTrue(ClassDesc.IsValid(), TEXT("Should find class descriptor")));
        if (!ClassDesc.IsValid()) return;
		ASSERT_THAT(IsFalse(ClassDesc->bIsStruct, TEXT("Should not be marked as struct")));
		const TSharedPtr<FAngelscriptPropertyDesc> ClassProp = ClassDesc->GetProperty(TEXT("ClassValue"));
		ASSERT_THAT(IsTrue(ClassProp.IsValid(), TEXT("Should find ClassValue property")));
        if (!ClassProp.IsValid()) return;
		ASSERT_THAT(IsFalse(ClassProp->bEditableOnDefaults, TEXT("Class prop: not editable on defaults (NotEditable)")));
		ASSERT_THAT(IsFalse(ClassProp->bEditableOnInstance, TEXT("Class prop: not editable on instances")));

        VerifyRuntimePropertyFlags(Engine, File);
		}
	}

};

TEST_CASE("AngelscriptBind.Bindings.PreprocessorStructs.InheritanceRejected", "[Bindings][PreprocessorStructs]")
{
	FBindFixture_RuntimePreprocessorStructTests_PreprocessorStructs_0 FixtureInstance;
	FixtureInstance.InheritanceRejected();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorStructs.DefaultPropertySpecifierUsesStructSettings", "[Bindings][PreprocessorStructs]")
{
	FBindFixture_RuntimePreprocessorStructTests_PreprocessorStructs_0 FixtureInstance;
	FixtureInstance.DefaultPropertySpecifierUsesStructSettings();
}

}
#endif
