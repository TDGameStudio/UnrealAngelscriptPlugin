#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "frontend/Basic/as_source_position_codec.h"

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsPosition.UnicodeAndCRLF", "[Diagnostics][DiagnosticsPosition]")
{
	const uint8 Bytes[] = {
		0x41,
		0xE4, 0xB8, 0xAD,
		0xF0, 0x9F, 0x98, 0x80,
		0x0D, 0x0A,
		0x5A};
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		AngelscriptNativeEngineTest::MakeSourceManagerFromBytes(
			TEXT("A.as"),
			MakeArrayView(Bytes),
			&FileID);
	const AS_NAMESPACE_QUALIFIER asCSourcePositionCodec Codec(Manager);

	auto ExpectUtf16 = [&](asUINT ByteOffset, int32 ExpectedLine, int32 ExpectedColumn)
	{
		int32 Line = 77;
		int32 Column = 88;
		CHECK(Codec.ByteToPosition(
			Manager.MakeLocation(FileID, ByteOffset),
			true,
			Line,
			Column));
		CHECK((Line) == (ExpectedLine));
		CHECK((Column) == (ExpectedColumn));

		AS_NAMESPACE_QUALIFIER asCSourceLocation Out;
		Out.ByteOffset = 123;
		CHECK(Codec.PositionToByte(FileID, ExpectedLine, ExpectedColumn, true, Out));
		CHECK((Out.ByteOffset) == (ByteOffset));
		CHECK((Out.SnapshotID) == (Manager.GetSnapshotID()));
		CHECK(Out.FileID == FileID);
	};

	ExpectUtf16(8, 0, 4);
	ExpectUtf16(10, 1, 0);
	ExpectUtf16(11, 1, 1);

	int32 Line = 77;
	int32 Column = 88;
	CHECK_FALSE(Codec.ByteToPosition(Manager.MakeLocation(FileID, 9), true, Line, Column));
	CHECK((Line) == (77));
	CHECK((Column) == (88));
	CHECK_FALSE(Codec.ByteToPosition(Manager.MakeLocation(FileID, 2), true, Line, Column));
	CHECK((Line) == (77));
	CHECK((Column) == (88));

	AS_NAMESPACE_QUALIFIER asCSourceLocation Rejected;
	Rejected.ByteOffset = 123;
	Rejected.SnapshotID = 7;
	CHECK_FALSE(Codec.PositionToByte(FileID, 0, 3, true, Rejected));
	CHECK((Rejected.ByteOffset) == (123u));
	CHECK((Rejected.SnapshotID) == (uint64(7)));
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsPosition.MalformedNativeSource", "[Diagnostics][DiagnosticsPosition]")
{
	const uint8 Bytes[] = {0xC0, 0xAF};
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		AngelscriptNativeEngineTest::MakeSourceManagerFromBytes(
			TEXT("Bad.as"),
			MakeArrayView(Bytes),
			&FileID);
	TConstArrayView<uint8> Native;
	CHECK(Manager.TryGetBytes(FileID, Native));
	REQUIRE((Native.Num()) == (2));
	CHECK((Native[0]) == (static_cast<uint8>(0xC0)));
	CHECK((Native[1]) == (static_cast<uint8>(0xAF)));

	const AS_NAMESPACE_QUALIFIER asCSourcePositionCodec Codec(Manager);
	for (asUINT Offset = 0; Offset <= 2; ++Offset)
	{
		int32 Line = 11;
		int32 Column = 22;
		CHECK_FALSE(Codec.ByteToPosition(
			Manager.MakeLocation(FileID, Offset),
			true,
			Line,
			Column));
		CHECK((Line) == (11));
		CHECK((Column) == (22));
		CHECK_FALSE(Codec.ByteToPosition(
			Manager.MakeLocation(FileID, Offset),
			false,
			Line,
			Column));
		CHECK((Line) == (11));
		CHECK((Column) == (22));
	}

	AS_NAMESPACE_QUALIFIER asCSourceLocation Out;
	Out.ByteOffset = 55;
	CHECK_FALSE(Codec.PositionToByte(FileID, 0, 0, true, Out));
	CHECK((Out.ByteOffset) == (55u));
	CHECK_FALSE(Codec.PositionToByte(FileID, 0, 0, false, Out));
	CHECK((Out.ByteOffset) == (55u));
}
