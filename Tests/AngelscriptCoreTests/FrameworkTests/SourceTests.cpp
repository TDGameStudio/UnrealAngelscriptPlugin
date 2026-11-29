#include "TestHarness.h"

#include "Framework/Source/AngelscriptTestSource.h"

namespace
{
bool BytesEqual(TConstArrayView<uint8> Actual, TConstArrayView<uint8> Expected)
{
	return Actual.Num() == Expected.Num()
		&& (Actual.IsEmpty() || FMemory::Memcmp(Actual.GetData(), Expected.GetData(), Actual.Num()) == 0);
}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Source.ExactBytesOutliveInput", "[FrameworkTests][Source]")
{
	TArray<uint8> Temporary = {0x61, 0x00, 0xff};
	AngelscriptTest::FAngelscriptTestSource Source =
		AngelscriptTest::FAngelscriptTestSource::FromBytes(Temporary);
	Temporary.Reset();

	const uint8 Expected[] = {0x61, 0x00, 0xff};
	CHECK(BytesEqual(Source.GetBytes(), MakeArrayView(Expected)));
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(0) == 0);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(3) == 3);

	const auto ExactLiteral = AS_TEST_SOURCE_EXACT("\n x\n");
	const ANSICHAR ExpectedLiteral[] = "\n x\n";
	CHECK(BytesEqual(
		ExactLiteral.GetBytes(),
		MakeArrayView(
			reinterpret_cast<const uint8*>(ExpectedLiteral),
			static_cast<int32>(sizeof(ExpectedLiteral) - 1))));
	CHECK(ExactLiteral.GetOriginMap().MapToOriginalByteOffset(0) == 0);
	CHECK(ExactLiteral.GetOriginMap().MapToOriginalByteOffset(4) == 4);
}

TEST_CASE("AngelscriptCore.FrameworkTests.Source.EnvelopeAndIndent", "[FrameworkTests][Source]")
{
	const int32 ExpectedHostLine = __builtin_LINE() + 1;
	const auto Source = AS_TEST_SOURCE("\n    alpha\n\n    beta\n");
	const ANSICHAR Expected[] = "alpha\n\nbeta";

	CHECK(BytesEqual(
		Source.GetBytes(),
		MakeArrayView(reinterpret_cast<const uint8*>(Expected), static_cast<int32>(sizeof(Expected) - 1))));
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(0) == 5);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(5) == 10);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(6) == 11);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(7) == 16);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(11) == 20);
	CHECK_FALSE(Source.GetOriginMap().GetHostFile().IsEmpty());
	CHECK(Source.GetOriginMap().GetHostLine() == ExpectedHostLine);
}

TEST_CASE("AngelscriptCore.FrameworkTests.Source.NoImplicitRegistration", "[FrameworkTests][Source]")
{
	const auto Source = AS_TEST_SOURCE("\n");

	CHECK(Source.GetBytes().Num() == 0);
	CHECK(Source.GetAnnotations().Num() == 0);
	CHECK_FALSE(Source.GetOriginMap().GetHostFile().IsEmpty());
	CHECK(Source.GetOriginMap().GetHostLine() > 0);
}

TEST_CASE("AngelscriptCore.FrameworkTests.Source.MixedIndentUsesExactCommonPrefix", "[FrameworkTests][Source]")
{
	const auto Source = AS_TEST_SOURCE("\n \tfirst\n \tsecond\n \t\tthird\n");
	const ANSICHAR Expected[] = "first\nsecond\n\tthird";

	CHECK(BytesEqual(
		Source.GetBytes(),
		MakeArrayView(reinterpret_cast<const uint8*>(Expected), static_cast<int32>(sizeof(Expected) - 1))));
}
