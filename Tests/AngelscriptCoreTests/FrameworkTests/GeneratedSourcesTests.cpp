#include "TestHarness.h"
#include "Framework/Catalog/AngelscriptTestCode.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_ANGELSCRIPT_TESTS

namespace
{
bool GeneratedBytesEqual(TConstArrayView<uint8> Actual, const ANSICHAR* Expected)
{
	const int32 ExpectedLength = FCStringAnsi::Strlen(Expected);
	return Actual.Num() == ExpectedLength
		&& (Actual.IsEmpty()
			|| FMemory::Memcmp(Actual.GetData(), Expected, ExpectedLength) == 0);
}

// Independently authored clean literals for Language/Syntax/StructFields.
constexpr ANSICHAR GeneratedStructFieldsRoot[] =
	"struct FStructFields\n"
	"{\n"
	"\tint X = 0;\n"
	"\tfloat Y = 0.0f;\n"
	"}\n";

constexpr ANSICHAR GeneratedStructFieldsAddField[] =
	"struct FStructFields\n"
	"{\n"
	"\tint X = 0;\n"
	"\tfloat Y = 0.0f;\n"
	"\tint Z = 1;\n"
	"}\n";
}

TEST_CASE("AngelscriptCore.FrameworkTests.GeneratedSources.GeneratedFixture", "[FrameworkTests][GeneratedSources]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.IsActivated()));
		CHECK((Code.GetRegistrationErrors().Num()) == (0));

		auto FieldsTwo = Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("fields-two"));
		auto AddField = Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("add-field"));
		CHECK((FieldsTwo.IsSuccess()));
		CHECK((AddField.IsSuccess()));
		if (!FieldsTwo.IsSuccess() || !AddField.IsSuccess())
		{
			return;
		}

		CHECK((FieldsTwo.GetCase()->GetFileMeta().Version) == (FString(TEXT("v1"))));
		CHECK((FieldsTwo.GetCase()->GetFileMeta().Tag) == (FString(TEXT("Language/Syntax/StructFields"))));
		const auto FieldsTwoSource = FieldsTwo.GetCase()->GetSource();
		const auto AddFieldSource = AddField.GetCase()->GetSource();
		CHECK((GeneratedBytesEqual(
			FieldsTwoSource.GetBytes(), GeneratedStructFieldsRoot)));
		CHECK((GeneratedBytesEqual(
			AddFieldSource.GetBytes(), GeneratedStructFieldsAddField)));
		CHECK((FString(FieldsTwoSource.GetOriginMap().GetHostFile())) == (FString(TEXT("Authored/Language/Syntax/StructFields.as"))));
		CHECK((FieldsTwo.GetCase()->GetFileMeta().Summary) == (FString(TEXT("Struct field declaration, in-class initializers, and annotated insertion points."))));
		CHECK((FieldsTwo.GetCase()->GetFileMeta().Topics.Num()) == (2));
		CHECK((FieldsTwo.GetCase()->GetFileMeta().Topics[0]) == (FString(TEXT("Language"))));
		CHECK((FieldsTwo.GetCase()->GetFileMeta().Topics[1]) == (FString(TEXT("Syntax"))));
		CHECK((FieldsTwo.GetCase()->GetVersionMeta().Summary) == (FString(TEXT("Two-field struct with integer and float in-class initializers."))));
		CHECK((FieldsTwo.GetCase()->GetVersionMeta().Topics.Num()) == (1));
		CHECK((FieldsTwo.GetCase()->GetVersionMeta().Topics[0]) == (FString(TEXT("Syntax"))));
		const int32* InitialValue = FieldsTwoSource.GetAnnotations().GetPoint(TEXT("initial-value"));
		CHECK((InitialValue) != nullptr);
		CHECK((InitialValue != nullptr ? *InitialValue : INDEX_NONE) == (32));
		CHECK((FieldsTwoSource.GetOriginMap().MapToOriginalByteOffset(32)) == (951));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.GeneratedSources.GeneratedChildRemainsDirectlyAddressable", "[FrameworkTests][GeneratedSources]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		auto AddFieldFirst = Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("add-field"));
		auto FieldsTwo = Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("fields-two"));
		auto AddFieldAgain = Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("add-field"));
		CHECK((AddFieldFirst.IsSuccess()));
		CHECK((FieldsTwo.IsSuccess()));
		CHECK((AddFieldAgain.IsSuccess()));
		if (!AddFieldFirst.IsSuccess() || !AddFieldAgain.IsSuccess())
		{
			return;
		}

		const auto FirstSource = AddFieldFirst.GetCase()->GetSource();
		const auto AgainSource = AddFieldAgain.GetCase()->GetSource();
		CHECK((GeneratedBytesEqual(FirstSource.GetBytes(), GeneratedStructFieldsAddField)));
		CHECK((GeneratedBytesEqual(AgainSource.GetBytes(), GeneratedStructFieldsAddField)));
		CHECK((AddFieldFirst.GetCase()->GetVersionMeta().Parent.GetValue()) == (FString(TEXT("fields-two"))));
		CHECK((AddFieldFirst.GetCase()->GetVersionMeta().Summary) == (FString(TEXT("Insert a third annotated integer field after the first two members."))));
		CHECK((AddFieldFirst.GetCase()->GetVersionMeta().Topics.Num()) == (1));
		CHECK((AddFieldFirst.GetCase()->GetVersionMeta().Topics[0]) == (FString(TEXT("Syntax"))));
		const int32* BeforeAdd = FirstSource.GetAnnotations().GetBreakpoint(TEXT("before-add"));
		const auto* Delta = FirstSource.GetAnnotations().GetRange(TEXT("delta"));
		CHECK((BeforeAdd) != nullptr);
		CHECK((Delta) != nullptr);
		CHECK((BeforeAdd != nullptr ? *BeforeAdd : INDEX_NONE) == (53));
		CHECK((Delta != nullptr ? Delta->Begin : INDEX_NONE) == (61));
		CHECK((Delta != nullptr ? Delta->End : INDEX_NONE) == (62));
		CHECK((FirstSource.GetOriginMap().MapToOriginalByteOffset(53)) == (1214));
		CHECK((FirstSource.GetOriginMap().MapToOriginalByteOffset(61)) == (1247));
		for (int32 Offset = 0; Offset <= FirstSource.GetBytes().Num(); ++Offset)
		{
			CHECK((AgainSource.GetOriginMap().MapToOriginalByteOffset(Offset)) == (FirstSource.GetOriginMap().MapToOriginalByteOffset(Offset)));
		}
	}

TEST_CASE("AngelscriptCore.FrameworkTests.GeneratedSources.RegistrationAndCaseMetadataHaveOneTruth", "[FrameworkTests][GeneratedSources]")
	{
		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		auto FieldsTwo = Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("fields-two"));
		auto AddField = Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("add-field"));
		CHECK((FieldsTwo.IsSuccess()));
		CHECK((AddField.IsSuccess()));
		if (!FieldsTwo.IsSuccess() || !AddField.IsSuccess())
		{
			return;
		}

		const auto& FieldsTwoMeta = FieldsTwo.GetCase()->GetFileMeta();
		const auto& ChildMeta = AddField.GetCase()->GetFileMeta();
		CHECK((ChildMeta.Version) == (FieldsTwoMeta.Version));
		CHECK((ChildMeta.Tag) == (FieldsTwoMeta.Tag));
		CHECK((ChildMeta.Summary) == (FieldsTwoMeta.Summary));
		CHECK((ChildMeta.Topics.Num()) == (FieldsTwoMeta.Topics.Num()));
		CHECK((FieldsTwoMeta.Version) == (FString(TEXT("v1"))));
		CHECK((FieldsTwoMeta.Tag) == (FString(TEXT("Language/Syntax/StructFields"))));
		CHECK((FieldsTwoMeta.Summary) == (FString(TEXT("Struct field declaration, in-class initializers, and annotated insertion points."))));
		CHECK(!(FieldsTwoMeta.Summary.Contains(TEXT("Generated from"))));
		CHECK((&FieldsTwoMeta == &ChildMeta));
	}

TEST_CASE("AngelscriptCore.FrameworkTests.GeneratedSources.GeneratedActivationHasNoParserDependency", "[FrameworkTests][GeneratedSources]")
	{
		FString GeneratedPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(
			FPaths::GetPath(FString(ANSI_TO_TCHAR(__FILE__))),
			TEXT("../../../Source/AngelscriptTestCode/TestCode/Generated/Language/Syntax/StructFields.generated.cpp")));
		FString Text;
		CHECK((FFileHelper::LoadFileToString(Text, *GeneratedPath)));
		CHECK((Text.Contains(TEXT("format=v2"))));
		CHECK((Text.Contains(TEXT("GRegistration_Language_Syntax_StructFields"))));
		CHECK(!(Text.Contains(TEXT("AngelscriptTestSourceParser.h"))));
		CHECK(!(Text.Contains(TEXT("FAngelscriptTestSourceParser::Parse"))));
		CHECK(!(Text.Contains(TEXT("constexpr uint8 GSource"))));

		auto& Code = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Code.IsActivated()) { Code.ActivateRegistrations(); }
		CHECK((Code.Get(TEXT("Language/Syntax/StructFields"), TEXT("fields-two")).IsSuccess()));
		CHECK(!(Code.Get(TEXT("Language/Counter"), TEXT("root")).IsSuccess()));
	}


#endif // WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
