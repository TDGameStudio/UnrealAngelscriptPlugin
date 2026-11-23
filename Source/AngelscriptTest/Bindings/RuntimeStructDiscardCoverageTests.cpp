#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASStruct.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace StructDiscardCoveragePrivate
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

    struct FCurrentStructDiscardRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        FString SourceFile;
        explicit FCurrentStructDiscardRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("StructDiscardSeed"),TEXT("StructDiscardSeed.as"),TEXT("int StructDiscardSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static bool CompileAnnotatedModuleFromMemory(FCurrentStructDiscardRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source)
    {
        FAutomationTestBase& Test=Fixture.Runtime.Test;
        Fixture.SourceFile=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/Filename;
        if(!Test.TestEqual(TEXT("Original struct module matches filename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
            ||!Test.TestTrue(TEXT("Original struct source stays in current Runtime scratch root"),FPaths::IsUnderDirectory(Fixture.SourceFile,Fixture.Runtime.Root))
            ||!Test.TestTrue(TEXT("Complete original struct source reaches disk"),FFileHelper::SaveStringToFile(Source,*Fixture.SourceFile)))return false;
        return Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
    }
    static bool DiscardOriginalModule(FCurrentStructDiscardRuntime& Fixture)
    {
        return Fixture.Runtime.Test.TestTrue(TEXT("Original struct module disk source is removed"),IFileManager::Get().Delete(*Fixture.SourceFile,false,true,true))
            &&Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
    }
TEST_CLASS_WITH_FLAGS(StructDiscardCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName ModuleName = FName(TEXT("ASStructDiscardModule"));
	inline static const FName StructName = FName(TEXT("DiscardableStruct"));
	inline static const FString ScriptFilename = FString(TEXT("ASStructDiscardModule.as"));

	static FString GetScriptAbsoluteFilename()
	{
		return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation"), ScriptFilename);
	}

	static UASStruct* FindStruct(FAngelscriptEngine& Engine)
	{
		return FindObject<UASStruct>(Engine.GetPackageInstance(), *StructName.ToString());
	}

public:
	TEST_METHOD(DiscardModuleClearsScriptTypeAndNativeOps)
	{
        FCurrentStructDiscardRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Struct discard fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			USTRUCT()
			struct FDiscardableStruct
			{
				UPROPERTY()
				int Value = 7;

				bool opEquals(const FDiscardableStruct& Other) const
				{
					return Value == Other.Value;
				}

				uint32 Hash() const
				{
					return uint32(Value + 11);
				}

				FString ToString() const
				{
					return "Discardable";
				}
			};
			)AS"));

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(Runtime, StructDiscardCoverage::ModuleName, StructDiscardCoverage::ScriptFilename, ScriptSource),
			TEXT("ASStruct discard test should compile the struct module")));

		UASStruct* Struct = StructDiscardCoverage::FindStruct(Engine);
		ASSERT_THAT(IsNotNull(Struct, TEXT("ASStruct discard test should register the generated struct in the Angelscript package")));

        TStrongObjectPtr<UASStruct> ObservationLease(Struct);
		Struct->PrepareCppStructOps();

		ASSERT_THAT(IsNotNull(Struct->ScriptType, TEXT("ASStruct discard test should publish a script type before discard")));
		ASSERT_THAT(IsNotNull(Struct->GetCppStructOps(), TEXT("ASStruct discard test should create cpp struct ops before discard")));
		ASSERT_THAT(IsNotNull(Struct->GetToStringFunction(), TEXT("ASStruct discard test should keep the script ToString binding before discard")));

		ASSERT_THAT(IsTrue(
			EnumHasAnyFlags(Struct->StructFlags, STRUCT_IdenticalNative),
			TEXT("ASStruct discard test should advertise identical-native support before discard")));

		const bool bDiscarded = DiscardOriginalModule(Runtime);
		ASSERT_THAT(IsTrue(bDiscarded, TEXT("ASStruct discard test should discard the owning module successfully")));
		ASSERT_THAT(IsFalse(
			Engine.GetModuleByModuleName(StructDiscardCoverage::ModuleName.ToString()).IsValid(),
			TEXT("ASStruct discard test should remove the module record after discard")));
		ASSERT_THAT(IsNull(Struct->ScriptType, TEXT("ASStruct discard test should clear the struct script type after discard")));
		ASSERT_THAT(IsNotNull(
			Struct->GetCppStructOps(),
			TEXT("ASStruct discard test should keep the cached cpp struct ops object alive after discard")));
		ASSERT_THAT(IsNull(
			Struct->GetToStringFunction(),
			TEXT("ASStruct discard test should clear the cached ToString function after discard")));
		ASSERT_THAT(IsFalse(
			EnumHasAnyFlags(Struct->StructFlags, STRUCT_IdenticalNative),
			TEXT("ASStruct discard test should clear STRUCT_IdenticalNative after discard")));
	}
};
}
#endif
