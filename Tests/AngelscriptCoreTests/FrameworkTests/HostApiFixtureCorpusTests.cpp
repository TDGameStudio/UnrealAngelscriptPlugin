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
			bHasFMath = bHasFMath || File.Tag == TEXT("Unreal/FMath");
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

		const auto AddAndOrder = Code.Get(TEXT("Containers/TArray/AddAndOrder"), TEXT("AddAndOrder"));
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

		const auto AddAndOrderFString = Code.Get(
			TEXT("Containers/TArray/AddAndOrderFString"),
			TEXT("AddAndOrderFString"));
		CHECK((AddAndOrderFString.IsSuccess()));
		if (AddAndOrderFString.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = AddAndOrderFString.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TArray<FString>")));
			CHECK((ContainsAscii(Bytes, ".Add(")));
		}

		const auto FillByAdd = Code.Get(TEXT("Containers/TArray/FillByAdd"), TEXT("FillByAdd"));
		CHECK((FillByAdd.IsSuccess()));
		if (FillByAdd.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = FillByAdd.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TArray<int32>&out")));
		}

		const auto AddAndOrder = Code.Get(TEXT("Containers/TArray/AddAndOrder"), TEXT("AddAndOrder"));
		CHECK((AddAndOrder.IsSuccess()));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.HostApiFixtureCorpus.CorpusHasTMapTSetOptionalTypeAndDirection", "[FrameworkTests][HostApiFixtureCorpus]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.IsActivated()));
		CHECK((Code.GetRegistrationErrors().Num()) == (0));

		const auto AddPairFString = Code.Get(
			TEXT("Containers/TMap/AddPairInsertsKeyValueFString"),
			TEXT("AddPairInsertsKeyValueFString"));
		CHECK((AddPairFString.IsSuccess()));
		if (AddPairFString.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = AddPairFString.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TMap<FString, int>")));
			CHECK((ContainsAscii(Bytes, ".Add(")));
		}

		const auto FillByAddPair = Code.Get(
			TEXT("Containers/TMap/FillByAddPairInsertsKeyValue"),
			TEXT("FillByAddPairInsertsKeyValue"));
		CHECK((FillByAddPair.IsSuccess()));
		if (FillByAddPair.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = FillByAddPair.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TMap<int, int>&out")));
		}

		const auto AddElementFString = Code.Get(
			TEXT("Containers/TSet/AddElementIsContainedFString"),
			TEXT("AddElementIsContainedFString"));
		CHECK((AddElementFString.IsSuccess()));
		if (AddElementFString.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = AddElementFString.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TSet<FString>")));
			CHECK((ContainsAscii(Bytes, ".Add(")));
		}

		const auto FillByAddElement = Code.Get(
			TEXT("Containers/TSet/FillByAddElementIsContained"),
			TEXT("FillByAddElementIsContained"));
		CHECK((FillByAddElement.IsSuccess()));
		if (FillByAddElement.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = FillByAddElement.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TSet<int32>&out")));
		}

		const auto SetValueFString = Code.Get(
			TEXT("Containers/TOptional/SetValueFString"),
			TEXT("SetValueFString"));
		CHECK((SetValueFString.IsSuccess()));
		if (SetValueFString.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = SetValueFString.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TOptional<FString>")));
			CHECK((ContainsAscii(Bytes, ".Set(")));
		}

		const auto FillBySetValue = Code.Get(
			TEXT("Containers/TOptional/FillBySetValue"),
			TEXT("FillBySetValue"));
		CHECK((FillBySetValue.IsSuccess()));
		if (FillBySetValue.IsSuccess())
		{
			const AngelscriptTest::FAngelscriptTestSource Source = FillBySetValue.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			CHECK((ContainsAscii(Bytes, "TOptional<int32>&out")));
		}

		CHECK((Code.Get(TEXT("Containers/TMap/AddPairInsertsKeyValue"), TEXT("AddPairInsertsKeyValue")).IsSuccess()));
		CHECK((Code.Get(TEXT("Containers/TSet/AddElementIsContained"), TEXT("AddElementIsContained")).IsSuccess()));
		CHECK((Code.Get(TEXT("Containers/TOptional/SetValue"), TEXT("SetValue")).IsSuccess()));
		CHECK((Code.Get(TEXT("Containers/TMap/ContainsKeyIn"), TEXT("ContainsKeyIn")).IsSuccess()));
		CHECK((Code.Get(TEXT("Containers/TArray/AddAndOrderFString"), TEXT("AddAndOrderFString")).IsSuccess()));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.HostApiFixtureCorpus.CorpusHasPendingMathFunctionIn", "[FrameworkTests][HostApiFixtureCorpus]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.IsActivated()));
		CHECK((Code.GetRegistrationErrors().Num()) == (0));

		const auto FunctionIn = Code.Get(TEXT("Unreal/FVector"), TEXT("function-parameters-in"));
		CHECK((FunctionIn.IsSuccess()));
		CHECK(!(Code.Get(TEXT("Unreal/FVector"), TEXT("root")).IsSuccess()));
		if (!FunctionIn.IsSuccess())
		{
			return;
		}

		const AngelscriptTest::FAngelscriptTestSource Source = FunctionIn.GetCase()->GetSource();
		const TConstArrayView<uint8> Bytes = Source.GetBytes();
		bool bHasInRef = false;
		for (int32 Index = 0; Index + 2 < Bytes.Num(); ++Index)
		{
			if (Bytes[Index] == static_cast<uint8>('&')
				&& Bytes[Index + 1] == static_cast<uint8>('i')
				&& Bytes[Index + 2] == static_cast<uint8>('n'))
			{
				bHasInRef = true;
				break;
			}
		}
		CHECK((bHasInRef));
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
			CHECK(!(File.Tag == TEXT("Unreal/FMath")));
		}
	}


#endif
