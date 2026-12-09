#include "TestHarness.h"
#include "Framework/Catalog/AngelscriptTestCode.h"

#if WITH_ANGELSCRIPT_TESTS

static bool ContainsAscii(const TConstArrayView<uint8> Bytes, const char* Needle)
{
	const int32 NeedleLen = FCStringAnsi::Strlen(Needle);
	if (NeedleLen <= 0 || Bytes.Num() < NeedleLen)
	{
		return false;
	}
	for (int32 Index = 0; Index + NeedleLen <= Bytes.Num(); ++Index)
	{
		bool bMatch = true;
		for (int32 NeedleIndex = 0; NeedleIndex < NeedleLen; ++NeedleIndex)
		{
			if (Bytes[Index + NeedleIndex] != static_cast<uint8>(Needle[NeedleIndex]))
			{
				bMatch = false;
				break;
			}
		}
		if (bMatch)
		{
			return true;
		}
	}
	return false;
}

TEST_CASE("AngelscriptCore.FrameworkTests.HostApiFixtureCorpus.CorpusHasTArrayPrefix", "[FrameworkTests][HostApiFixtureCorpus]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.IsActivated()));
		CHECK((Code.GetRegistrationErrors().Num()) == (0));

		TArray<AngelscriptTest::FAngelscriptTestFileMeta> ContainerFiles;
		const TArray<FString> ContainersTopic = {FString(TEXT("Containers"))};
		const auto ContainerStatus = Code.FindFiles(ContainersTopic, ContainerFiles);
		CHECK((ContainerStatus.IsSuccess()));

		TArray<AngelscriptTest::FAngelscriptTestFileMeta> UnrealFiles;
		const TArray<FString> UnrealTopic = {FString(TEXT("Unreal"))};
		const auto UnrealStatus = Code.FindFiles(UnrealTopic, UnrealFiles);
		CHECK((UnrealStatus.IsSuccess()));

		bool bHasTArrayPrefix = false;
		bool bHasFlatTArray = false;
		for (const AngelscriptTest::FAngelscriptTestFileMeta& File : ContainerFiles)
		{
			bHasTArrayPrefix = bHasTArrayPrefix || File.Tag.StartsWith(TEXT("Containers/TArray/"));
			bHasFlatTArray = bHasFlatTArray || File.Tag == TEXT("Containers/TArray");
		}
		bool bHasFMath = false;
		for (const AngelscriptTest::FAngelscriptTestFileMeta& File : UnrealFiles)
		{
			bHasFMath = bHasFMath || File.Tag == TEXT("Unreal/Core/FMath");
		}
		CHECK((bHasTArrayPrefix));
		CHECK(!(bHasFlatTArray));
		CHECK((bHasFMath));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.HostApiFixtureCorpus.CorpusHasTArrayAddAndOrder", "[FrameworkTests][HostApiFixtureCorpus]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.IsActivated()));
		CHECK((Code.GetRegistrationErrors().Num()) == (0));

		const auto AddAndOrder = Code.Get(TEXT("Containers/TArray/Add"), TEXT("AddAndOrder"));
		CHECK((AddAndOrder.IsSuccess()));
		CHECK(!(Code.Get(TEXT("Containers/TArray"), TEXT("AddAndOrder")).IsSuccess()));

		const auto IndexOutOfBounds = Code.Get(
			TEXT("Containers/TArray/RuntimeFail/IndexOutOfBounds"),
			TEXT("IndexOutOfBounds"));
		CHECK((IndexOutOfBounds.IsSuccess()));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.HostApiFixtureCorpus.CorpusHasTArrayTypeAndDirection", "[FrameworkTests][HostApiFixtureCorpus]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.IsActivated()));
		CHECK((Code.GetRegistrationErrors().Num()) == (0));

		const auto AddAndOrder = Code.Get(
			TEXT("Containers/TArray/Add"),
			TEXT("AddAndOrder"));
		CHECK((AddAndOrder.IsSuccess()));
		if (AddAndOrder.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = AddAndOrder.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TArray<FString>")));
			CHECK((ContainsAscii(Bytes, ".Add(")));
			CHECK((ContainsAscii(Bytes, "TArray<int32>&")));
		}
	}

TEST_CASE("AngelscriptCore.FrameworkTests.HostApiFixtureCorpus.CorpusHasTMapTSetOptionalTypeAndDirection", "[FrameworkTests][HostApiFixtureCorpus]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.IsActivated()));
		CHECK((Code.GetRegistrationErrors().Num()) == (0));

		const auto AddPairFString = Code.Get(
			TEXT("Containers/TMap/Add"),
			TEXT("AddPairInsertsKeyValue"));
		CHECK((AddPairFString.IsSuccess()));
		if (AddPairFString.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = AddPairFString.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TMap<FString, int>")));
			CHECK((ContainsAscii(Bytes, ".Add(")));
			CHECK((ContainsAscii(Bytes, "TMap<int, int>&")));
		}

		const auto AddElementFString = Code.Get(
			TEXT("Containers/TSet/Add"),
			TEXT("AddElementIsContained"));
		CHECK((AddElementFString.IsSuccess()));
		if (AddElementFString.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = AddElementFString.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TSet<FString>")));
			CHECK((ContainsAscii(Bytes, ".Add(")));
			CHECK((ContainsAscii(Bytes, "TSet<int32>&")));
		}

		const auto SetValueFString = Code.Get(
			TEXT("Containers/TOptional/SetAndReset"),
			TEXT("SetValue"));
		CHECK((SetValueFString.IsSuccess()));
		if (SetValueFString.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = SetValueFString.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TOptional<FString>")));
			CHECK((ContainsAscii(Bytes, ".Set(")));
			CHECK((ContainsAscii(Bytes, "TOptional<int32>&")));
		}

		CHECK((Code.Get(TEXT("Containers/TMap/FindAndContains"), TEXT("ContainsKey")).IsSuccess()));
		CHECK((Code.Get(TEXT("Containers/TArray/Add"), TEXT("AddAndOrder")).IsSuccess()));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.HostApiFixtureCorpus.CorpusHasPendingMathFunctionIn", "[FrameworkTests][HostApiFixtureCorpus]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.IsActivated()));
		CHECK((Code.GetRegistrationErrors().Num()) == (0));

		const auto FunctionIn = Code.Get(TEXT("Unreal/Core/FVector"), TEXT("function-parameters-in"));
		CHECK((FunctionIn.IsSuccess()));
		CHECK(!(Code.Get(TEXT("Unreal/Core/FVector"), TEXT("root")).IsSuccess()));
		if (!FunctionIn.IsSuccess())
		{
			return;
		}

		const AngelscriptTest::FAngelscriptTestSource Source = FunctionIn.GetCase()->GetSource();
		const TConstArrayView<uint8> Bytes = Source.GetBytes();
		const bool bHasConstRef = ContainsAscii(Bytes, "const FVector&") || ContainsAscii(Bytes, "&in");
		CHECK((bHasConstRef));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.HostApiFixtureCorpus.LanguageTopicOmitsHostApi", "[FrameworkTests][HostApiFixtureCorpus]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.IsActivated()));

		TArray<AngelscriptTest::FAngelscriptTestFileMeta> LanguageFiles;
		const TArray<FString> LanguageTopic = {FString(TEXT("Language"))};
		const auto Status = Code.FindFiles(LanguageTopic, LanguageFiles);
		CHECK((Status.IsSuccess()));

		for (const AngelscriptTest::FAngelscriptTestFileMeta& File : LanguageFiles)
		{
			CHECK(!(File.Tag.StartsWith(TEXT("Containers/"))));
			CHECK(!(File.Tag == TEXT("Unreal/Core/FMath")));
		}
	}


#endif
