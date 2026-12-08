#include "RuntimePreprocessorTestUtils.h"
#include "frontend/Unreal/Helper_CommentFormat.h"
#include "UObject/UnrealType.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptMacroShapeFile
{
using namespace AngelscriptPreprocessorTestUtils;
using namespace PreprocessorTestHelpers;
using FAngelscriptCompileTraceSummary = FCompileObservation;

struct FMacroSession : FSession
{
};

FMacroSession RunPreprocessSession(FAngelscriptEngine& Engine, const FFixtureFile& File)
{
    FMacroSession Session;
    Engine.ResetDiagnostics();
    TArray<TPair<FString, FString>> FilePairs;
    FilePairs.Emplace(File.RelativePath, File.AbsolutePath);
    TArray<FAngelscriptEngine::FDiagnostic> LowerDiagnostics;
    Session.Result.bSuccess = PreprocessorTestHelpers::RunSinglePassOnFiles(
        &Engine,
        FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext(),
        FilePairs,
        Session.Result.Modules,
        &LowerDiagnostics,
        nullptr,
        &Session.Builders);
    for (const auto& Pair : Engine.Diagnostics) Session.Result.AllDiagnostics.Append(Pair.Value.Diagnostics);
    if (Session.Result.AllDiagnostics.IsEmpty()) Session.Result.AllDiagnostics.Append(LowerDiagnostics);
    for (const auto& Diagnostic : Session.Result.AllDiagnostics) if (Diagnostic.bIsError) ++Session.Result.ErrorCount;
    return Session;
}

FResult RunPreprocess(FAngelscriptEngine& Engine, const FFixtureFile& File)
{
    return RunPreprocessSession(Engine, File).Result;
}

TSharedPtr<FAngelscriptModuleDesc> PublishOriginal(FRuntimeLiteralFixture& Fixture, const FFixtureFile& File)
{
    FString Source;
    if (!Fixture.Test.TestTrue(TEXT("Original macro-shape source is readable"), FFileHelper::LoadFileToString(Source, *File.AbsolutePath))) return nullptr;
    FString Name = File.RelativePath;
    Name.RemoveFromEnd(TEXT(".as")); Name.ReplaceInline(TEXT("/"), TEXT("."));
    FCompileObservation Observation;
    if (!Fixture.Test.TestTrue(TEXT("Original macro-shape source reaches new Runtime Ready"), Fixture.Compile(FName(*Name), File.RelativePath, Source, Observation))) return nullptr;
    auto Module = Fixture.GetModule(Name);
    Fixture.Test.TestTrue(TEXT("Original macro-shape compiled module is published"), Module.IsValid());
    return Module;
}

void VerifyPreprocessEnumStage(FAutomationTestBase& Test, const FAngelscriptModuleDesc& Module)
{
    for (const auto& Enum : Module.Enums)
        Test.TestEqual(TEXT("Preprocessing leaves enum value names for compilation"), Enum->ValueNames.Num(), 0);
}

TSharedPtr<FAngelscriptEnumDesc> FindEnum(const FAngelscriptModuleDesc& Module, const FString& Name)
{
    for (const auto& Enum : Module.Enums) if (Enum->EnumName == Name) return Enum;
    return nullptr;
}

bool VerifyPublishedEnum(FAutomationTestBase& Test, const FAngelscriptModuleDesc& Module, const TCHAR* Name, const TArray<TPair<FString, int64>>& Expected)
{
    auto Desc = FindEnum(Module, Name);
    if (!Test.TestTrue(TEXT("Published enum descriptor exists"), Desc.IsValid())) return false;
    UEnum* Enum = Desc->Enum;
    if (!Test.TestNotNull(TEXT("Published enum owns real UE UEnum"), Enum)) return false;
    bool Good = Test.TestEqual(TEXT("Published enum has all original value names"), Desc->ValueNames.Num(), Expected.Num());
    Good &= Test.TestEqual(TEXT("Published enum has all original values"), Desc->EnumValues.Num(), Expected.Num());
    for (const auto& Pair : Expected)
    {
        const int32 Index = Enum->GetIndexByNameString(Pair.Key);
        if (Test.TestTrue(TEXT("Original enum value is published in UE"), Index != INDEX_NONE))
            Good &= Test.TestEqual(TEXT("Original UE enum numeric value matches"), Enum->GetValueByIndex(Index), Pair.Value);
        else Good = false;
    }
    if (Good) Test.AddInfo(FString::Printf(TEXT("MacroShapePublishedEnum Name=%s Values=%d"), Name, Expected.Num()));
    return Good;
}

void VerifyUmetaNames(FAutomationTestBase& Test, const FAngelscriptModuleDesc& Module)
{
    auto Desc = FindEnum(Module, TEXT("EWeaponType"));
    if (!Test.TestTrue(TEXT("UMETA enum descriptor is published"), Desc.IsValid()) || !Test.TestNotNull(TEXT("UMETA UEnum exists"), Desc->Enum)) return;
    const TArray<TPair<FString, FString>> DisplayNames = {{TEXT("Sword"), TEXT("Melee Sword")}, {TEXT("Bow"), TEXT("Ranged Bow")}, {TEXT("Staff"), TEXT("Magic Staff")}};
    bool Good = true;
    for (const auto& Pair : DisplayNames)
    {
        const int32 Index = Desc->Enum->GetIndexByNameString(Pair.Key);
        if (!Test.TestTrue(TEXT("UMETA target value exists"), Index != INDEX_NONE)) { Good = false; continue; }
        Good &= Test.TestEqual(TEXT("UMETA DisplayName reaches UE UEnum"), Desc->Enum->GetDisplayNameTextByIndex(Index).ToString(), Pair.Value);
        if (Pair.Key == TEXT("Staff")) Good &= Test.TestTrue(TEXT("UMETA Hidden reaches UE UEnum"), Desc->Enum->HasMetaData(TEXT("Hidden"), Index));
    }
    if (Good) Test.AddInfo(TEXT("MacroShapeUmeta DisplayNames=3 HiddenStaff=1"));
}

void VerifyBlueprintTypeMetadata(FAutomationTestBase& Test, const FAngelscriptModuleDesc& Module, bool Published)
{
    const TPair<FName, int32> Key(FName(TEXT("BlueprintType")), INDEX_NONE);
    auto BP = FindEnum(Module, TEXT("EBPEnum")); auto Plain = FindEnum(Module, TEXT("ENonBPEnum"));
    if (!Test.TestTrue(TEXT("Both original BlueprintType descriptors exist"), BP.IsValid() && Plain.IsValid())) return;
    bool Good = Test.TestTrue(TEXT("Original BlueprintType metadata exists before compilation"), BP->Meta.Contains(Key));
    Good &= Test.TestFalse(TEXT("Plain enum has no BlueprintType metadata"), Plain->Meta.Contains(Key));
    if (Published)
    {
        if (!Test.TestNotNull(TEXT("BlueprintType UEnum is published"), BP->Enum) || !Test.TestNotNull(TEXT("Plain UEnum is published"), Plain->Enum)) return;
        Good &= Test.TestTrue(TEXT("BlueprintType is transferred to UE UEnum"), BP->Enum->HasMetaData(TEXT("BlueprintType")));
        Good &= Test.TestTrue(TEXT("Current UE publication exposes plain script enum as BlueprintType"), Plain->Enum->HasMetaData(TEXT("BlueprintType")));
    }
    if (Good) Test.AddInfo(Published ? TEXT("MacroShapeBlueprintType Stage=Published DescriptorPositive=1 DescriptorNegative=1 NativeEnumsBlueprintType=2") : TEXT("MacroShapeBlueprintType Stage=Preprocessing Positive=1 Negative=1"));
}

TEST_CLASS_WITH_FLAGS(MacroShapes, "Angelscript.UnitTest.Runtime", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ClassEnumMetaShapes)
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		const FString ScriptSource = TEXT(R"(
UCLASS(Abstract, BlueprintType)
class UMacroCarrier : UObject
{
}

UENUM(BlueprintType)
enum class EMacroState : uint8
{
    // Alpha Friendly
    Alpha,
    Beta UMETA(DisplayName="Beta Friendly"),
};
)");

		FFixtureFile File(TEXT("Tests/Preprocessor/MacroShapes/ClassEnumMetaShapes.as"), ScriptSource);

		auto Session = RunPreprocessSession(Engine, File);

		AssertPreprocessSucceeded(*TestRunner, Session.Result);
		AssertNoDiagnostics(*TestRunner, Session.Result);
		AssertModuleCount(*TestRunner, Session.Result, 1);

		const FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner, Session.Result,
			TEXT("Tests.Preprocessor.MacroShapes.ClassEnumMetaShapes"));
		if (Module == nullptr)
		{
			return;
		}

		// Validate UCLASS descriptor projection
		const TSharedPtr<FAngelscriptClassDesc> ClassDesc = Module->GetClass(TEXT("UMacroCarrier"));
		ASSERT_THAT(IsTrue(ClassDesc.IsValid(), TEXT("Module should project UMacroCarrier class descriptor")));
		if (ClassDesc.IsValid())
		{
			ASSERT_THAT(IsTrue(ClassDesc->bAbstract, TEXT("UMacroCarrier should preserve Abstract specifier")));
			ASSERT_THAT(IsTrue(ClassDesc->Meta.Contains(TEXT("BlueprintType")), TEXT("UMacroCarrier should preserve BlueprintType specifier")));
		}

		// Validate UENUM + UMETA descriptor projection
		const TSharedPtr<FAngelscriptEnumDesc> EnumDesc = FindEnum(*Module, TEXT("EMacroState"));
		ASSERT_THAT(IsTrue(EnumDesc.IsValid(), TEXT("Module should project EMacroState enum descriptor")));
		if (EnumDesc.IsValid())
		{
			ASSERT_THAT(IsTrue(EnumDesc->Meta.Contains(TPair<FName, int32>(TEXT("BlueprintType"), INDEX_NONE)),
				TEXT("EMacroState should preserve BlueprintType metadata")));
			const FString* AlphaToolTip = EnumDesc->Meta.Find(TPair<FName, int32>(TEXT("ToolTip"), 0));
			ASSERT_THAT(IsTrue(AlphaToolTip && AlphaToolTip->Contains(TEXT("Alpha Friendly")),
				TEXT("Enum value 0 should preserve preceding comment as ToolTip")));
			const FString* BetaDisplay = EnumDesc->Meta.Find(TPair<FName, int32>(TEXT("DisplayName"), 1));
			ASSERT_THAT(IsTrue(BetaDisplay && *BetaDisplay == TEXT("Beta Friendly"),
				TEXT("Enum value 1 should preserve UMETA DisplayName")));
		}

		TestRunner->AddInfo(TEXT("MacroShapeRecords ClassEnumValueMeta=4 OriginalChecks=17"));
		}
	}

	TEST_METHOD(TooltipNormalization)
	{
		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		// IsAllSameChar / IsLineSeparator utilities
		ASSERT_THAT(IsTrue(
			IsAllSameChar(TEXT("----"), TEXT('-')),
			TEXT("IsAllSameChar should accept uniform dash separators")));
		ASSERT_THAT(IsFalse(
			IsAllSameChar(TEXT("--=-"), TEXT('-')),
			TEXT("IsAllSameChar should reject mixed separator characters")));
		ASSERT_THAT(IsTrue(
			IsLineSeparator(TEXT("====")),
			TEXT("IsLineSeparator should accept equals separators")));
		ASSERT_THAT(IsFalse(
			IsLineSeparator(TEXT("-- body --")),
			TEXT("IsLineSeparator should reject lines containing non-separator content")));

		// FormatCommentForToolTip transformations
		ASSERT_THAT(AreEqual(
			FString(TEXT("Summary line\nDetail line")),
			FormatCommentForToolTip(TEXT("/**\n * Summary line\n * Detail line\n */")),
			TEXT("JavaDoc comments should strip markers and leading stars")));

		ASSERT_THAT(AreEqual(
			FString(TEXT("Summary line\nFollowup line")),
			FormatCommentForToolTip(TEXT("// Summary line\n//~ Hidden line\n// Followup line")),
			TEXT("Cpp comments should drop //~ ignored lines before tooltip normalization")));

		ASSERT_THAT(AreEqual(
			FString(TEXT("Body text")),
			FormatCommentForToolTip(TEXT("/**\n * =====\n * Body text\n * =====\n */")),
			TEXT("Separator-only wrapper lines should be removed from tooltip output")));

		ASSERT_THAT(AreEqual(
			FString(TEXT("\u7eaf\u4e2d\u6587\u63d0\u793a")),
			FormatCommentForToolTip(TEXT("// \u7eaf\u4e2d\u6587\u63d0\u793a")),
			TEXT("Pure CJK tooltip comments should not be treated as empty")));

		ASSERT_THAT(AreEqual(
			FString(TEXT("Tabbed line\nSecond line")),
			FormatCommentForToolTip(TEXT("//\tTabbed line\r\n//\tSecond line")),
			TEXT("Tabs and carriage returns should normalize into stable plain-text indentation")));

		ASSERT_THAT(AreEqual(
			FString(TEXT("")),
			FormatCommentForToolTip(TEXT("/* ===== */")),
			TEXT("Comments without alnum or CJK content should normalize to empty text")));

		TestRunner->AddInfo(TEXT("MacroShapeTooltips OriginalChecks=10 CjkAndSeparators=1"));
		}
	}

	TEST_METHOD(EnumBasicCompileAndExecute)
	{
		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		static const FName ModuleName(TEXT("Tests.Preprocessor.MacroShapes.EnumBasicCompileAndExecute"));
		ON_SCOPE_EXIT { RuntimeOwner.DiscardModule(*ModuleName.ToString()); };

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/MacroShapes/EnumBasicCompileAndExecute.as");
		const FString ScriptSource = TEXT(
			"UENUM(BlueprintType)\n"
			"enum ETestDirection\n"
			"{\n"
			"    North,\n"
			"    East,\n"
			"    South,\n"
			"    West,\n"
			"};\n"
			"\n"
			"int DirectionToAngle(ETestDirection Dir)\n"
			"{\n"
			"    switch (Dir)\n"
			"    {\n"
			"        case ETestDirection::North: return 0;\n"
			"        case ETestDirection::East: return 90;\n"
			"        case ETestDirection::South: return 180;\n"
			"        case ETestDirection::West: return 270;\n"
			"    }\n"
			"    return -1;\n"
			"}\n"
			"\n"
			"int Entry()\n"
			"{\n"
			"    return DirectionToAngle(ETestDirection::South);\n"
			"}\n");

		FFixtureFile File(RelativeScriptPath, ScriptSource);

		// Verify preprocessing
		auto Result = RunPreprocess(Engine, File);
		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* PreprocessedModule = AssertModuleExists(
			*TestRunner, Result, ModuleName.ToString());
		if (!PreprocessedModule) return;
		VerifyPreprocessEnumStage(*TestRunner, *PreprocessedModule);
		// Compile and execute
		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&RuntimeOwner, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary);

		const auto PublishedModule = RuntimeOwner.GetModule(ModuleName.ToString());
		const FAngelscriptModuleDesc* Module = PublishedModule.Get();
		if (!TestRunner->TestNotNull(TEXT("Original enum module is published after compilation"), Module)) return;
		if (Module != nullptr)
		{
			// Verify enum descriptor is recorded
			ASSERT_THAT(IsTrue(Module->Enums.Num() >= 1, TEXT("Should have at least one enum descriptor")));

			if (Module->Enums.Num() > 0)
			{
				const FAngelscriptEnumDesc& EnumDesc = Module->Enums[0].Get();
				ASSERT_THAT(AreEqual(FString(TEXT("ETestDirection")), EnumDesc.EnumName, TEXT("Enum name should be ETestDirection")));
				ASSERT_THAT(AreEqual(4, EnumDesc.ValueNames.Num(), TEXT("Should have 4 enum value names")));
			}
		}

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Enum module should compile")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("No compile diagnostics")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&RuntimeOwner, RelativeScriptPath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Entry should execute")));
		if (bExecuted)
		{
			ASSERT_THAT(AreEqual(180, EntryResult, TEXT("South direction should return 180")));
		}

		VerifyPublishedEnum(*TestRunner, *Module, TEXT("ETestDirection"), {{TEXT("North"), 0}, {TEXT("East"), 1}, {TEXT("South"), 2}, {TEXT("West"), 3}});
		}
	}

	TEST_METHOD(EnumWithUmetaDisplayNames)
	{
		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		FFixtureFile File(TEXT("Tests/Preprocessor/MacroShapes/EnumWithUmetaDisplayNames.as"),
			TEXT("UENUM(BlueprintType)\n")
			TEXT("enum EWeaponType\n")
			TEXT("{\n")
			TEXT("    // A basic melee weapon\n")
			TEXT("    Sword UMETA(DisplayName=\"Melee Sword\"),\n")
			TEXT("    // A ranged weapon\n")
			TEXT("    Bow UMETA(DisplayName=\"Ranged Bow\"),\n")
			TEXT("    // An area-of-effect weapon\n")
			TEXT("    Staff UMETA(DisplayName=\"Magic Staff\", Hidden),\n")
			TEXT("};\n"));

		auto Session = RunPreprocessSession(Engine, File);

		AssertPreprocessSucceeded(*TestRunner, Session.Result);
		AssertNoDiagnostics(*TestRunner, Session.Result);
		AssertModuleCount(*TestRunner, Session.Result, 1);

		const FAngelscriptModuleDesc* PreprocessedModule = AssertModuleExists(
			*TestRunner, Session.Result,
			TEXT("Tests.Preprocessor.MacroShapes.EnumWithUmetaDisplayNames"));
		if (!PreprocessedModule) return;
		VerifyPreprocessEnumStage(*TestRunner, *PreprocessedModule);
		const auto PublishedModule = PublishOriginal(RuntimeOwner, File);
		const FAngelscriptModuleDesc* Module = PublishedModule.Get();
		if (Module == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(Module->Enums.Num() >= 1, TEXT("Should have at least one enum descriptor")));
		if (Module->Enums.Num() == 0)
		{
			return;
		}

		const FAngelscriptEnumDesc& EnumDesc = Module->Enums[0].Get();
		ASSERT_THAT(AreEqual(FString(TEXT("EWeaponType")), EnumDesc.EnumName, TEXT("Enum name should be EWeaponType")));
		ASSERT_THAT(AreEqual(3, EnumDesc.ValueNames.Num(), TEXT("Should have 3 enum value names")));

		// Verify projected UMETA metadata on the preprocessed enum descriptor
		if (PreprocessedModule->Enums.Num() >= 1)
		{
			const FAngelscriptEnumDesc& PreEnum = PreprocessedModule->Enums[0].Get();
			const FString* SwordToolTip = PreEnum.Meta.Find(TPair<FName, int32>(TEXT("ToolTip"), 0));
			ASSERT_THAT(IsTrue(SwordToolTip && SwordToolTip->Contains(TEXT("melee weapon")), TEXT("First enum value should preserve 'melee weapon' comment as ToolTip")));
			const FString* SwordName = PreEnum.Meta.Find(TPair<FName, int32>(TEXT("DisplayName"), 0));
			const FString* BowName = PreEnum.Meta.Find(TPair<FName, int32>(TEXT("DisplayName"), 1));
			const FString* StaffName = PreEnum.Meta.Find(TPair<FName, int32>(TEXT("DisplayName"), 2));
			ASSERT_THAT(IsTrue(SwordName && *SwordName == TEXT("Melee Sword"), TEXT("First UMETA should project 'Melee Sword'")));
			ASSERT_THAT(IsTrue(BowName && *BowName == TEXT("Ranged Bow"), TEXT("Second UMETA should project 'Ranged Bow'")));
			ASSERT_THAT(IsTrue(StaffName && *StaffName == TEXT("Magic Staff") && PreEnum.Meta.Contains(TPair<FName, int32>(TEXT("Hidden"), 2)),
				TEXT("Third UMETA should project 'Magic Staff' and Hidden")));
		}

		VerifyPublishedEnum(*TestRunner, *Module, TEXT("EWeaponType"), {{TEXT("Sword"), 0}, {TEXT("Bow"), 1}, {TEXT("Staff"), 2}});
		VerifyUmetaNames(*TestRunner, *Module);
		}
	}

	TEST_METHOD(EnumDescriptorRecordsBlueprintType)
	{
		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		FFixtureFile File(TEXT("Tests/Preprocessor/MacroShapes/EnumBlueprintType.as"),
			TEXT("UENUM(BlueprintType)\n")
			TEXT("enum EBPEnum\n")
			TEXT("{\n")
			TEXT("    ValueA,\n")
			TEXT("    ValueB,\n")
			TEXT("};\n")
			TEXT("\n")
			TEXT("UENUM()\n")
			TEXT("enum ENonBPEnum\n")
			TEXT("{\n")
			TEXT("    ValueX,\n")
			TEXT("    ValueY,\n")
			TEXT("};\n"));

		auto Session = RunPreprocessSession(Engine, File);

		AssertPreprocessSucceeded(*TestRunner, Session.Result);
		AssertNoDiagnostics(*TestRunner, Session.Result);
		AssertModuleCount(*TestRunner, Session.Result, 1);

		const FAngelscriptModuleDesc* PreprocessedModule = AssertModuleExists(
			*TestRunner, Session.Result,
			TEXT("Tests.Preprocessor.MacroShapes.EnumBlueprintType"));
		if (!PreprocessedModule) return;
		VerifyPreprocessEnumStage(*TestRunner, *PreprocessedModule);
		VerifyBlueprintTypeMetadata(*TestRunner, *PreprocessedModule, false);
		const auto PublishedModule = PublishOriginal(RuntimeOwner, File);
		const FAngelscriptModuleDesc* Module = PublishedModule.Get();
		if (Module == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(2, Module->Enums.Num(), TEXT("Should have exactly 2 enum descriptors")));

		if (Module->Enums.Num() >= 2)
		{
			// Find each enum by name
			const FAngelscriptEnumDesc* BPEnum = nullptr;
			const FAngelscriptEnumDesc* NonBPEnum = nullptr;
			for (const TSharedRef<FAngelscriptEnumDesc>& Enum : Module->Enums)
			{
				if (Enum->EnumName == TEXT("EBPEnum"))
				{
					BPEnum = &Enum.Get();
				}
				else if (Enum->EnumName == TEXT("ENonBPEnum"))
				{
					NonBPEnum = &Enum.Get();
				}
			}

			// FAngelscriptEnumDesc records UENUM specifiers in its Meta map keyed by
			// (specifier-name, INDEX_NONE) for enum-level metadata. UENUM(BlueprintType)
			// inserts the "BlueprintType" entry; plain UENUM() does not.
			const TPair<FName, int32> BlueprintTypeKey(FName(TEXT("BlueprintType")), INDEX_NONE);

			if (this->Assert.IsNotNull(BPEnum, TEXT("Should find EBPEnum")))
			{
				ASSERT_THAT(IsTrue(BPEnum->Meta.Contains(BlueprintTypeKey), TEXT("EBPEnum should record BlueprintType meta")));
				ASSERT_THAT(AreEqual(2, BPEnum->ValueNames.Num(), TEXT("EBPEnum should have 2 value names")));
			}

			if (this->Assert.IsNotNull(NonBPEnum, TEXT("Should find ENonBPEnum")))
			{
				ASSERT_THAT(IsFalse(NonBPEnum->Meta.Contains(BlueprintTypeKey), TEXT("ENonBPEnum should not record BlueprintType meta")));
				ASSERT_THAT(AreEqual(2, NonBPEnum->ValueNames.Num(), TEXT("ENonBPEnum should have 2 value names")));
			}
		}

		VerifyPublishedEnum(*TestRunner, *Module, TEXT("EBPEnum"), {{TEXT("ValueA"), 0}, {TEXT("ValueB"), 1}});
		VerifyPublishedEnum(*TestRunner, *Module, TEXT("ENonBPEnum"), {{TEXT("ValueX"), 0}, {TEXT("ValueY"), 1}});
		VerifyBlueprintTypeMetadata(*TestRunner, *Module, true);
		}
	}

	TEST_METHOD(EnumInsideClassScope)
	{
		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		static const FName ModuleName(TEXT("Tests.Preprocessor.MacroShapes.EnumInsideClassScope"));
		ON_SCOPE_EXIT { RuntimeOwner.DiscardModule(*ModuleName.ToString()); };

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/MacroShapes/EnumInsideClassScope.as");
		const FString ScriptSource = TEXT(
			"UCLASS()\n"
			"class UEnumOwner : UObject\n"
			"{\n"
			"    UPROPERTY()\n"
			"    EOwnerState CurrentState;\n"
			"\n"
			"    UFUNCTION()\n"
			"    int GetStateCode()\n"
			"    {\n"
			"        if (CurrentState == EOwnerState::Active)\n"
			"            return 1;\n"
			"        return 0;\n"
			"    }\n"
			"}\n"
			"\n"
			"UENUM()\n"
			"enum EOwnerState\n"
			"{\n"
			"    Idle,\n"
			"    Active,\n"
			"    Disabled,\n"
			"};\n"
			"\n"
			"int Entry()\n"
			"{\n"
			"    return int(EOwnerState::Active) * 10 + int(EOwnerState::Disabled);\n"
			"}\n");

		FFixtureFile File(RelativeScriptPath, ScriptSource);

		auto Result = RunPreprocess(Engine, File);
		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* PreprocessedModule = AssertModuleExists(
			*TestRunner, Result, ModuleName.ToString());
		if (!PreprocessedModule) return;
		VerifyPreprocessEnumStage(*TestRunner, *PreprocessedModule);
		// Compile and execute
		FAngelscriptCompileTraceSummary Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&RuntimeOwner, ECompileType::SoftReloadOnly, ModuleName,
			RelativeScriptPath, ScriptSource, true, Summary);

		const auto PublishedModule = RuntimeOwner.GetModule(ModuleName.ToString());
		const FAngelscriptModuleDesc* Module = PublishedModule.Get();
		if (!TestRunner->TestNotNull(TEXT("Original enum module is published after compilation"), Module)) return;
		if (Module != nullptr)
		{
			// Should have both class and enum descriptors
			ASSERT_THAT(IsTrue(Module->Classes.Num() >= 1, TEXT("Should have class descriptors")));
			ASSERT_THAT(IsTrue(Module->Enums.Num() >= 1, TEXT("Should have enum descriptors")));

			if (Module->Enums.Num() > 0)
			{
				ASSERT_THAT(AreEqual(FString(TEXT("EOwnerState")), Module->Enums[0]->EnumName, TEXT("Enum should be EOwnerState")));
				ASSERT_THAT(AreEqual(3, Module->Enums[0]->ValueNames.Num(), TEXT("EOwnerState should have 3 value names")));
			}
		}

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Should compile")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("No compile diagnostics")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&RuntimeOwner, RelativeScriptPath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Entry should execute")));
		if (bExecuted)
		{
			// Active=1, Disabled=2 → 1*10 + 2 = 12
			ASSERT_THAT(AreEqual(12, EntryResult, TEXT("Enum values: Active(1)*10 + Disabled(2) = 12")));
		}

		VerifyPublishedEnum(*TestRunner, *Module, TEXT("EOwnerState"), {{TEXT("Idle"), 0}, {TEXT("Active"), 1}, {TEXT("Disabled"), 2}});
		}
	}

	TEST_METHOD(RemovedDelegateAndEventKeywordsRemainRejected)
	{
        FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
        const FString Source = TEXT(R"(
event void FOnHealthChanged(float NewHealth);

delegate void FOnDamageReceived(float Amount, AActor Instigator);

int Entry()
{
    return 7;
}
)");
        FCompileObservation Observation;
        const FName ModuleName(TEXT("Tests.Preprocessor.MacroShapes.DelegateDeclaration"));
        const bool Ready = RuntimeOwner.Compile(ModuleName, TEXT("Tests/Preprocessor/MacroShapes/DelegateDeclaration.as"), Source, Observation);
        TestRunner->TestFalse(TEXT("Original removed keyword source cannot publish"), Ready);
        const FString Diagnostic = RuntimeOwner.CompiledOwner->GetDiagnostic();
        TestRunner->TestTrue(TEXT("Original event introducer retains its diagnostic location"), Diagnostic.Contains(TEXT("Tests.Preprocessor.MacroShapes.DelegateDeclaration:1:1: removed delegate or event keyword")));
        TestRunner->TestTrue(TEXT("Original delegate introducer retains its diagnostic location"), Diagnostic.Contains(TEXT("Tests.Preprocessor.MacroShapes.DelegateDeclaration:3:1: removed delegate or event keyword")));
        TestRunner->TestTrue(TEXT("Original keywords retain current diagnostic identity"), Diagnostic.Contains(TEXT("removed-delegate-event-keyword")));
        TestRunner->TestEqual(TEXT("Rejected original source publishes zero modules"), RuntimeOwner.CompiledOwner->GetPublishedModuleCount(), 0);
        TestRunner->TestNull(TEXT("Rejected original source releases SDK"), RuntimeOwner.CompiledOwner->GetScriptEngine());
        TestRunner->TestEqual(TEXT("Rejected original source balances SDK ownership"), RuntimeOwner.CompiledOwner->GetNativeEngineReleaseCount(), RuntimeOwner.CompiledOwner->GetNativeEngineCreateCount());
        TestRunner->AddInfo(TEXT("MacroShapeRemovedKeywords EventLine=1 DelegateLine=3 NoPublication=1 SdkReleased=1"));
	}

	TEST_METHOD(DeclareDelegateAndEventTypesPublishThroughRuntime)
	{
        FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
        FFixtureFile File(TEXT("Tests/Preprocessor/MacroShapes/DeclareDelegateAndEvent.as"), TEXT(R"AS(
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealthChanged, float, NewHealth);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FOnDamageReceived, float, Amount, AActor, Instigator);

UCLASS()
class UMacroShapeDelegateReceiver : UObject
{
    UPROPERTY() float Health = 0;
    UPROPERTY() float Damage = 0;
    UPROPERTY() bool NullInstigator = false;

    UFUNCTION() void OnHealth(float NewHealth) { Health = NewHealth; }
    UFUNCTION() void OnDamage(float Amount, AActor Instigator)
    {
        Damage = Amount;
        NullInstigator = Instigator == nullptr;
    }
    UFUNCTION() int Run()
    {
        FOnHealthChanged Event;
        FOnDamageReceived Callback;
        Event.AddDynamic(this, FName("OnHealth"));
        Callback.BindUFunction(this, FName("OnDamage"));
        Event.Broadcast(42.0);
        Callback.Execute(12.0, nullptr);
        return Health == 42.0 && Damage == 12.0 && NullInstigator ? 7 : -1;
    }
}

int Entry()
{
    return 7;
}
)AS"));
        const auto Module = PublishOriginal(RuntimeOwner, File);
        if (!Module.IsValid()) return;
        TestRunner->TestEqual(TEXT("Current DECLARE declarations publish both delegate descriptors"), Module->Delegates.Num(), 2);
        int32 Entry = 0;
        if (TestRunner->TestTrue(TEXT("Current DECLARE delegate program executes"), ExecuteIntFunction(&RuntimeOwner, File.RelativePath, FName(TEXT("Tests.Preprocessor.MacroShapes.DeclareDelegateAndEvent")), TEXT("int Entry()"), Entry)))
            TestRunner->TestEqual(TEXT("Multicast and singlecast execute actual callbacks"), Entry, 7);
        UClass* Class = RuntimeOwner.CompiledOwner->FindScriptClass(TEXT("UMacroShapeDelegateReceiver"));
        if (!TestRunner->TestNotNull(TEXT("Current DECLARE receiver class is published"), Class)) return;
        TStrongObjectPtr<UObject> Receiver(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Run = Class->FindFunctionByName(TEXT("Run"));
        if (!TestRunner->TestNotNull(TEXT("Current DECLARE receiver object exists"), Receiver.Get()) || !TestRunner->TestNotNull(TEXT("Current DECLARE Run is reflected"), Run)) return;
        struct FParameters { int32 ReturnValue = -1; } Parameters;
        Receiver->ProcessEvent(Run, &Parameters);
        if (TestRunner->TestEqual(TEXT("Native ProcessEvent executes multicast and singlecast callbacks"), Parameters.ReturnValue, 7))
            TestRunner->AddInfo(TEXT("MacroShapeDeclareDelegates MulticastHealth=42 SinglecastDamage=12 NullInstigator=1 Entry=7 NativeRun=7"));
	}

};
}
#endif
