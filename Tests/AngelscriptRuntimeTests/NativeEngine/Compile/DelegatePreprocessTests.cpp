#include "BindTestHarness.h"

#include "unreal/AngelscriptSource.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"

#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS

namespace DelegatePreprocessTestsPrivate
{
	struct FLoweredSingleModule
	{
		bool bSucceeded = false;
		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		TUniquePtr<asCBuilder> Builder;
		FString RawSource;
		FString SyntheticSource;
	};

	static FLoweredSingleModule LowerMemorySource(const TCHAR* VirtualPath, const TCHAR* Script)
	{
		FLoweredSingleModule Out;
		const FAngelscriptSource Source = FAngelscriptSource::FromMemorySource(VirtualPath, Script);
		const FAngelscriptRawModuleBuildInput Inputs[] = { {&Source, false} };
		FString Error;
		if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(Inputs, nullptr, Out.Modules, Error)
			|| Out.Modules.Num() != 1
			|| Out.Modules[0]->Code.IsEmpty()
			|| !Out.Modules[0]->Code[0].PrebuiltUtf8Source.IsValid())
		{
			return Out;
		}

		const FUtf8String& Utf8 = Out.Modules[0]->Code[0].PrebuiltUtf8Source->GetSourceText();
		if (!Utf8.IsEmpty())
		{
			FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Utf8.GetCharArray().GetData()), Utf8.Len());
			Out.RawSource.AppendChars(Converter.Get(), Converter.Length());
		}

		FAngelscriptPreprocessorContext Context;
		asSBuilderOptions Options;
		Options.PreprocessorFlags = FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(Context);
		Options.bTwoPhaseDeclarationFirst = false;
		Options.StableScope = FString::Printf(TEXT("delegate-preprocess-test:%s"), *Out.Modules[0]->ModuleName);

		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> BuilderSources;
		BuilderSources.Add(Out.Modules[0]->Code[0].PrebuiltUtf8Source.ToSharedRef());
		Out.Builder = MakeUnique<asCBuilder>(BuilderSources, Options);
		if (!Out.Builder->RunThrough(asEBuilderStage::SourceReady)
			|| !Out.Builder->RunThrough(asEBuilderStage::DeclarationsCollected))
		{
			return Out;
		}

		FAngelscriptSinglePassModuleUnit Unit;
		Unit.Module = &Out.Modules[0].Get();
		Unit.Builder = Out.Builder.Get();
		Unit.RelativeFilename = VirtualPath;
		Unit.AbsoluteFilename = VirtualPath;
		Out.bSucceeded = FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(
			Context, nullptr, MakeArrayView(&Unit, 1), Error);

		if (const asCSourceManager* SourceManager = Out.Builder->GetSourceManager())
		{
			for (asUINT FileIdx = 1; FileIdx < SourceManager->GetFileCount(); ++FileIdx)
			{
				TConstArrayView<uint8> Bytes;
				if (SourceManager->TryGetBytes(asCSourceFileID(FileIdx), Bytes) && !Bytes.IsEmpty())
				{
					FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
					Out.SyntheticSource.AppendChars(Converter.Get(), Converter.Length());
				}
			}
		}

		return Out;
	}
}

struct FBindFixture_DelegatePreprocessTests_DelegatePreprocess_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void NoPreprocessorWrapper()
	{
		const auto Result = DelegatePreprocessTestsPrivate::LowerMemorySource(
			TEXT("/Angelscript/Memory/DelegatePreprocess/Declare.as"),
			TEXT("DECLARE_DELEGATE_OneParam(FOnDone, int);\n"));
		ASSERT_THAT(IsTrue(Result.bSucceeded));
		ASSERT_THAT(AreEqual(1, Result.Modules.Num()));
		ASSERT_THAT(IsFalse(Result.RawSource.Contains(TEXT("struct FOnDone"))));
		ASSERT_THAT(IsFalse(Result.RawSource.Contains(TEXT("_FScriptDelegate _Inner"))));
		ASSERT_THAT(IsTrue(Result.RawSource.Contains(TEXT("DECLARE_DELEGATE_OneParam"))));
		ASSERT_THAT(AreEqual(0, Result.Modules[0]->Delegates.Num()));
		ASSERT_THAT(IsTrue(Result.SyntheticSource.IsEmpty()));
	}

	void KeywordNotWrapped()
	{
		const auto Result = DelegatePreprocessTestsPrivate::LowerMemorySource(
			TEXT("/Angelscript/Memory/DelegatePreprocess/Keyword.as"),
			TEXT("delegate int FOnDone();\n"));
		// Legacy `delegate` keyword is retired and rejected with RemovedDelegateEventKeyword,
		// without being wrapped by any preprocessor struct/helper.
		ASSERT_THAT(IsFalse(Result.bSucceeded));
		ASSERT_THAT(IsFalse(Result.RawSource.Contains(TEXT("_Inner"))));
		ASSERT_THAT(IsFalse(Result.RawSource.Contains(TEXT("struct FOnDone"))));
		ASSERT_THAT(IsFalse(Result.SyntheticSource.Contains(TEXT("DelegateHelper"))));
	}

	void MultiLineDeclareOneChunk()
	{
		const auto Result = DelegatePreprocessTestsPrivate::LowerMemorySource(
			TEXT("/Angelscript/Memory/DelegatePreprocess/Multiline.as"),
			TEXT("DECLARE_DYNAMIC_DELEGATE_TwoParams(\n")
			TEXT("    FDynTwo,\n")
			TEXT("    int, First,\n")
			TEXT("    int, Second);\n"));
		ASSERT_THAT(IsTrue(Result.bSucceeded));
		ASSERT_THAT(AreEqual(1, Result.Modules.Num()));
		ASSERT_THAT(IsTrue(Result.RawSource.Contains(TEXT("DECLARE_DYNAMIC_DELEGATE_TwoParams"))));
		ASSERT_THAT(IsTrue(Result.RawSource.Contains(TEXT("FDynTwo"))));
		ASSERT_THAT(IsTrue(Result.RawSource.Contains(TEXT("Second"))));
	}
};

TEST_CASE("AngelscriptBind.NativeEngine.DelegatePreprocess.NoPreprocessorWrapper", "[NativeEngine][DelegatePreprocess]")
{
	FBindFixture_DelegatePreprocessTests_DelegatePreprocess_0 FixtureInstance;
	FixtureInstance.NoPreprocessorWrapper();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegatePreprocess.KeywordNotWrapped", "[NativeEngine][DelegatePreprocess]")
{
	FBindFixture_DelegatePreprocessTests_DelegatePreprocess_0 FixtureInstance;
	FixtureInstance.KeywordNotWrapped();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegatePreprocess.MultiLineDeclareOneChunk", "[NativeEngine][DelegatePreprocess]")
{
	FBindFixture_DelegatePreprocessTests_DelegatePreprocess_0 FixtureInstance;
	FixtureInstance.MultiLineDeclareOneChunk();
}


#endif
