#include "TestHarness.h"
#include "Framework/Catalog/AngelscriptTestCode.h"

#if WITH_ANGELSCRIPT_TESTS

TEST_CASE("AngelscriptCore.FrameworkTests.UnrealFixtureCorpus.CorpusHasCastingAndWorldActor", "[FrameworkTests][UnrealFixtureCorpus]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
		const TArray<FString> UnrealTopic = {FString(TEXT("Unreal"))};
		const auto FileStatus = Code.FindFiles(UnrealTopic, Files);
		CHECK((FileStatus.IsSuccess()));
		if (!FileStatus.IsSuccess())
		{
			return;
		}

		const bool bHasCasting = Files.ContainsByPredicate(
			[](const AngelscriptTest::FAngelscriptTestFileMeta& File)
			{
				return File.Tag == TEXT("Unreal/CoreUObject/Casting");
			});
		const bool bHasWorldActor = Files.ContainsByPredicate(
			[](const AngelscriptTest::FAngelscriptTestFileMeta& File)
			{
				return File.Tag == TEXT("Unreal/World/Actor");
			});
		const bool bHasLanguageCast = Files.ContainsByPredicate(
			[](const AngelscriptTest::FAngelscriptTestFileMeta& File)
			{
				return File.Tag == TEXT("Language/Casting/ClassHandleCast");
			});
		CHECK((bHasCasting));
		CHECK((bHasWorldActor));
		CHECK(!(bHasLanguageCast));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.UnrealFixtureCorpus.LanguageTopicOmitsUnreal", "[FrameworkTests][UnrealFixtureCorpus]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
		const TArray<FString> LanguageTopic = {FString(TEXT("Language"))};
		const auto FileStatus = Code.FindFiles(LanguageTopic, Files);
		CHECK((FileStatus.IsSuccess()));
		if (!FileStatus.IsSuccess())
		{
			return;
		}

		const bool bHasUnrealTag = Files.ContainsByPredicate(
			[](const AngelscriptTest::FAngelscriptTestFileMeta& File)
			{
				return File.Tag.StartsWith(TEXT("Unreal/"));
			});
		CHECK(!(bHasUnrealTag));
	}


#endif // WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
