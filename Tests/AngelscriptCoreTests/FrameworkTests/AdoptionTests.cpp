#include "TestHarness.h"
#include "Framework/Catalog/AngelscriptTestCode.h"

#if WITH_ANGELSCRIPT_TESTS

namespace
{
bool AdoptionBytesEqual(TConstArrayView<uint8> Actual, const ANSICHAR* Expected)
{
	const int32 ExpectedLength = FCStringAnsi::Strlen(Expected);
	return Actual.Num() == ExpectedLength
		&& (Actual.IsEmpty()
			|| FMemory::Memcmp(Actual.GetData(), Expected, ExpectedLength) == 0);
}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Adoption.TwoModulesOneCenter", "[FrameworkTests][Adoption]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.IsActivated()));
		CHECK((Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("fields-two")).IsSuccess()));
		CHECK((Code.Get(TEXT("Generated/CacheV2InvalidationMatrix/SemanticDiffReuse"), TEXT("base")).IsSuccess()));
		CHECK(!(Code.Get(TEXT("Language/Counter"), TEXT("root")).IsSuccess()));
		CHECK((static_cast<const void*>(&AngelscriptTest::FAngelscriptTestCode::GetInstance())) == (static_cast<const void*>(&Code)));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.Adoption.VersionReads", "[FrameworkTests][Adoption]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		auto AddField = Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("add-field"));
		auto FieldsTwo = Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("fields-two"));
		CHECK((AddField.IsSuccess()));
		CHECK((FieldsTwo.IsSuccess()));
		if (AddField.IsSuccess() && FieldsTwo.IsSuccess())
		{
			const auto AddFieldSource = AddField.GetCase()->GetSource();
			const auto FieldsTwoSource = FieldsTwo.GetCase()->GetSource();
			CHECK((AdoptionBytesEqual(
				FieldsTwoSource.GetBytes(),
				"struct FStructFields\n{\n\tint X = 0;\n\tfloat Y = 0.0f;\n}\n")));
			CHECK((AdoptionBytesEqual(
				AddFieldSource.GetBytes(),
				"struct FStructFields\n{\n\tint X = 0;\n\tfloat Y = 0.0f;\n\tint Z = 1;\n}\n")));
			CHECK((AddField.GetCase()->GetVersionMeta().Parent.GetValue()) == (FString(TEXT("fields-two"))));
		}

		auto SemanticReuse = Code.Get(TEXT("Generated/CacheV2InvalidationMatrix/SemanticDiffReuse"), TEXT("v1-comment-hit"));
		CHECK((SemanticReuse.IsSuccess()));
		if (SemanticReuse.IsSuccess())
		{
			CHECK((SemanticReuse.GetCase()->GetVersionMeta().Parent.GetValue()) == (FString(TEXT("base"))));
		}
		CHECK(!(Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("root")).IsSuccess()));
		CHECK(!(Code.Get(TEXT("Language/Counter"), TEXT("root")).IsSuccess()));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.Adoption.AdoptionFieldsTwo", "[FrameworkTests][Adoption]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("fields-two")).IsSuccess()));
		CHECK(!(Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("root")).IsSuccess()));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.Adoption.ReplacementOnly", "[FrameworkTests][Adoption]")
	{
		CHECK((WITH_ANGELSCRIPT_TESTS != 0));
		CHECK(!(WITH_ANGELSCRIPT_UNITTESTS != 0));
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.IsActivated()));
		CHECK((Code.GetRegistrationErrors().Num()) == (0));
		CHECK((Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("fields-two")).IsSuccess()));
		CHECK((Code.Get(TEXT("Generated/CacheV2InvalidationMatrix/SemanticDiffReuse"), TEXT("v1-comment-hit")).IsSuccess()));
		CHECK(!(Code.Get(TEXT("Language/Counter"), TEXT("root")).IsSuccess()));
	}


#endif // WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
