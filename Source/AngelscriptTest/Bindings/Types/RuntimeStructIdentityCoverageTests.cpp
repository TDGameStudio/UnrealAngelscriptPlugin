#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASStruct.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace StructIdentityCoveragePrivate
{
	inline bool IsInlineASWhitespace(const TCHAR Character)
	{
		return Character == TEXT(' ') || Character == TEXT('\t') || Character == TEXT('\r');
	}

	inline bool IsInlineASWhitespaceOnlyLine(const FString& Line)
	{
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				return false;
			}
		}

		return true;
	}

	inline int32 CountInlineASIndent(const FString& Line)
	{
		int32 Count = 0;
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				break;
			}

			++Count;
		}

		return Count;
	}

	inline FString NormalizeInlineASSource(const TCHAR* Source)
	{
		if (Source == nullptr)
		{
			return FString();
		}

		FString Text(Source);
		Text.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		Text.ReplaceInline(TEXT("\r"), TEXT("\n"));

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines[0]))
		{
			Lines.RemoveAt(0, 1, EAllowShrinking::No);
		}
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines.Last()))
		{
			Lines.Pop(EAllowShrinking::No);
		}

		int32 CommonIndent = MAX_int32;
		for (const FString& Line : Lines)
		{
			if (!IsInlineASWhitespaceOnlyLine(Line))
			{
				CommonIndent = FMath::Min(CommonIndent, CountInlineASIndent(Line));
			}
		}
		if (CommonIndent == MAX_int32)
		{
			CommonIndent = 0;
		}

		FString Result;
		for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			FString Line = Lines[LineIndex];
			if (!IsInlineASWhitespaceOnlyLine(Line) && CommonIndent > 0)
			{
				Line.RightChopInline(CommonIndent, EAllowShrinking::No);
			}

			if (LineIndex > 0)
			{
				Result += TEXT("\n");
			}
			Result += Line;
		}

		return Result;
	}

    struct FCurrentStructIdentityRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentStructIdentityRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("StructIdentitySeed"),TEXT("StructIdentitySeed.as"),TEXT("int StructIdentitySeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
        bool Publish(FName ModuleName,const FString& Filename,const FString& Source)
        {
            auto& Test=Runtime.Test;const FString Path=Runtime.Root/FString::Printf(TEXT("Compile-%d"),Runtime.CompileIndex)/Filename;
            if(!Test.TestEqual(TEXT("Original struct identity module matches filename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
                ||!Test.TestTrue(TEXT("Original struct identity source stays in Runtime scratch root"),FPaths::IsUnderDirectory(Path,Runtime.Root))
                ||!Test.TestTrue(TEXT("Complete original struct identity source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return false;
            const bool Applied=Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
            if(!Applied)Test.AddInfo(Runtime.CompiledOwner->GetDiagnostic());return Applied;
        }
    };
    static bool CompileAnnotatedModuleFromMemory(FCurrentStructIdentityRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source){return Fixture.Publish(ModuleName,Filename,Source);}
    static bool CompileModuleWithResult(FCurrentStructIdentityRuntime* Fixture,ECompileType Type,FName ModuleName,const FString& Filename,const FString& Source,ECompileResult& Result)
    {
        Result=ECompileResult::Error;if(!Fixture||Type!=ECompileType::FullReload)return false;
        const bool Applied=Fixture->Publish(ModuleName,Filename,Source);if(Applied)Result=ECompileResult::FullyHandled;return Applied;
    }
TEST_CLASS_WITH_FLAGS(StructIdentityCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName StructModuleName = FName(TEXT("ASGeneratedStructIdentity"));
	inline static const FName StructName = FName(TEXT("StructIdentityTarget"));
	inline static const FString StructScriptFilename = FString(TEXT("ASGeneratedStructIdentity.as"));

	static FString GetScriptAbsoluteFilename()
	{
		return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation"), StructScriptFilename);
	}

	static UScriptStruct* FindStructObjectByName(FAngelscriptEngine& Engine, const FName InStructName)
	{
		return FindObject<UScriptStruct>(Engine.GetPackageInstance(), *InStructName.ToString());
	}

	static UASStruct* FindCurrentStruct(FAngelscriptEngine& Engine)
	{
		return Cast<UASStruct>(FindStructObjectByName(Engine, StructName));
	}

	static bool VerifyHandledReloadResult(FAutomationTestBase& Test, const TCHAR* Context, const ECompileResult ReloadResult)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(
			ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled,
			Context);
	}

	static bool VerifyLiveStructIdentity(
		FAutomationTestBase& Test,
		UASStruct* Struct,
		const TCHAR* StageLabel)
	{
		const FString StructMessage = FString::Printf(TEXT("%s should publish a generated UASStruct"), StageLabel);
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(Struct, *StructMessage))
		{
			return false;
		}

		const bool bIsScriptStructMatches = LocalAssert.IsTrue(
			Struct->bIsScriptStruct,
			*FString::Printf(TEXT("%s should mark the struct as script-generated"), StageLabel));
		const bool bScriptTypeMatches = LocalAssert.IsNotNull(
			Struct->ScriptType,
			*FString::Printf(TEXT("%s should publish a live script type pointer"), StageLabel));
		const bool bNewestVersionMatches = LocalAssert.AreEqual(
			static_cast<UScriptStruct*>(Struct),
			Struct->GetNewestVersion(),
			*FString::Printf(TEXT("%s should resolve GetNewestVersion to itself while canonical"), StageLabel));
		return bIsScriptStructMatches && bScriptTypeMatches && bNewestVersionMatches;
	}

	static bool VerifyReplacedStructIdentity(
		FAutomationTestBase& Test,
		UASStruct* Struct,
		UASStruct* ExpectedNewestVersion,
		const TCHAR* StageLabel)
	{
		const FString StructMessage = FString::Printf(TEXT("%s should keep the replaced struct alive for version-chain lookups"), StageLabel);
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(Struct, *StructMessage))
		{
			return false;
		}

		const bool bIsScriptStructMatches = LocalAssert.IsTrue(
			Struct->bIsScriptStruct,
			*FString::Printf(TEXT("%s should keep the replaced struct tagged as a script struct"), StageLabel));
		const bool bNewestVersionMatches = LocalAssert.AreEqual(
			static_cast<UScriptStruct*>(ExpectedNewestVersion),
			Struct->GetNewestVersion(),
			*FString::Printf(TEXT("%s should point GetNewestVersion at the replacement struct"), StageLabel));
		const bool bDirectVersionLinkMatches = LocalAssert.AreEqual(
			ExpectedNewestVersion,
			Struct->NewerVersion,
			*FString::Printf(TEXT("%s should wire NewerVersion directly to the replacement struct"), StageLabel));
		const bool bClearedScriptTypeMatches = LocalAssert.IsNull(
			Struct->ScriptType,
			*FString::Printf(TEXT("%s should clear the stale script type pointer after full reload"), StageLabel));
		return bIsScriptStructMatches
			&& bNewestVersionMatches
			&& bDirectVersionLinkMatches
			&& bClearedScriptTypeMatches;
	}
public:
	TEST_METHOD(ScriptIdentityFieldsTrackFullReloadLifecycle)
	{
        FCurrentStructIdentityRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Struct identity fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		const FString ScriptV1 = NormalizeInlineASSource(TEXT(R"AS(
			USTRUCT()
			struct FStructIdentityTarget
			{
				UPROPERTY()
				int Value = 1;
			};
			)AS"));

		const FString ScriptV2 = NormalizeInlineASSource(TEXT(R"AS(
			USTRUCT()
			struct FStructIdentityTarget
			{
				UPROPERTY()
				int Value = 1;

				UPROPERTY()
				int AddedValue = 2;
			};
			)AS"));

		if (!this->Assert.IsTrue(
				CompileAnnotatedModuleFromMemory(Runtime, StructIdentityCoverage::StructModuleName, StructIdentityCoverage::StructScriptFilename, ScriptV1),
				TEXT("Struct identity baseline compile should succeed")))
		{
			return;
		}

		UASStruct* StructV1 = StructIdentityCoverage::FindCurrentStruct(Engine);
		if (!StructIdentityCoverage::VerifyLiveStructIdentity(*TestRunner, StructV1, TEXT("Struct identity baseline")))
		{
			return;
		}

		ASSERT_THAT(IsNull(
			StructV1->NewerVersion,
			TEXT("Struct identity baseline should not publish a newer version link before reload")));
		ASSERT_THAT(IsNull(
			StructV1->FindPropertyByName(TEXT("AddedValue")),
			TEXT("Struct identity baseline should not expose the structural-change property before reload")));

        TStrongObjectPtr<UASStruct> ReplacedStructObservationLease(StructV1);
		ECompileResult ReloadResult = ECompileResult::Error;
		if (!this->Assert.IsTrue(
				CompileModuleWithResult(
					&Runtime,
					ECompileType::FullReload,
					StructIdentityCoverage::StructModuleName,
					StructIdentityCoverage::StructScriptFilename,
					ScriptV2,
					ReloadResult),
				TEXT("Struct identity full reload should compile successfully")))
		{
			return;
		}

		if (!StructIdentityCoverage::VerifyHandledReloadResult(
				*TestRunner,
				TEXT("Struct identity full reload should be handled by the full reload pipeline"),
				ReloadResult))
		{
			return;
		}

		UASStruct* StructV2 = StructIdentityCoverage::FindCurrentStruct(Engine);
		if (!StructIdentityCoverage::VerifyLiveStructIdentity(*TestRunner, StructV2, TEXT("Struct identity replacement")))
		{
			return;
		}

		ASSERT_THAT(AreNotEqual(
			static_cast<UScriptStruct*>(StructV1),
			static_cast<UScriptStruct*>(StructV2),
			TEXT("Struct identity full reload should replace the canonical struct object")));
		ASSERT_THAT(IsNotNull(
			StructV2->FindPropertyByName(TEXT("AddedValue")),
			TEXT("Struct identity replacement should expose the newly added reflected property")));
		ASSERT_THAT(IsNull(
			StructV2->NewerVersion,
			TEXT("Struct identity replacement should become the leaf of the version chain")));
		ASSERT_THAT(IsNull(
			StructV1->FindPropertyByName(TEXT("AddedValue")),
			TEXT("Struct identity replaced struct should keep its original reflected layout")));
		StructIdentityCoverage::VerifyReplacedStructIdentity(
			*TestRunner,
			StructV1,
			StructV2,
			TEXT("Struct identity replaced struct"));
	}
};
}
#endif
