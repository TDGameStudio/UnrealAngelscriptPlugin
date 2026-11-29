#include "TestHarness.h"

#include "unreal/AngelscriptSource.h"

#include "Containers/Utf8String.h"
#include "Templates/SharedPointer.h"

#include <type_traits>

namespace
{
FUtf8String MakeUtf8(const ANSICHAR* Bytes)
{
	return FUtf8String(reinterpret_cast<const UTF8CHAR*>(Bytes));
}

bool Utf8Equals(const FUtf8String& Text, const ANSICHAR* Expected)
{
	const int32 ExpectedLen = FCStringAnsi::Strlen(Expected);
	return Text.Len() == ExpectedLen
		&& FMemory::Memcmp(*Text, Expected, ExpectedLen) == 0;
}
}

TEST_CASE("AngelscriptCore.Basic.SourceInput.MoveRetainsBodyAddress", "[Basic][SourceInput]")
{
	FUtf8String Body = MakeUtf8("class Unit {}");
	const UTF8CHAR* const Allocated = *Body;
	const int32 ByteCount = Body.Len();

	FAngelscriptSource Source(FString(TEXT("memory/Unit.as")), MoveTemp(Body));

	CHECK(*Source.GetSourceText() == Allocated);
	CHECK(Source.GetSourceText().Len() == ByteCount);
	CHECK(FString(Source.GetPath()) == FString(TEXT("memory/Unit.as")));
	CHECK(Source.bHasSourceText);
}

TEST_CASE("AngelscriptCore.Basic.SourceInput.PreparationRetainsHostFields", "[Basic][SourceInput]")
{
	FAngelscriptSource Unprepared;
	CHECK_FALSE(Unprepared.bHasSourceText);

	FAngelscriptSource Source = FAngelscriptSource::FromGameFile(
		TEXT("Unit.as"),
		TEXT("C:/Scripts/Unit.as"));
	FUtf8String Body = MakeUtf8("class Unit {}");
	const UTF8CHAR* const Allocated = *Body;
	Source.SourceText = MoveTemp(Body);
	Source.bHasSourceText = true;

	CHECK(Source.AbsoluteFilename == FString(TEXT("C:/Scripts/Unit.as")));
	CHECK(Source.RelativeFilename == FString(TEXT("Unit.as")));
	CHECK(Source.ModuleName == FString(TEXT("Unit")));
	CHECK(Source.SourceKind == EAngelscriptSourceKind::Game);
	CHECK(Source.VirtualPath.IsValid());
	CHECK(*Source.GetSourceText() == Allocated);
	CHECK(Source.bHasSourceText);
}

TEST_CASE("AngelscriptCore.Basic.SourceInput.SourceCannotCopy", "[Basic][SourceInput]")
{
	CHECK_FALSE(std::is_copy_constructible_v<FAngelscriptSource>);
	CHECK_FALSE(std::is_copy_assignable_v<FAngelscriptSource>);
	CHECK(std::is_move_constructible_v<FAngelscriptSource>);
	CHECK(std::is_same_v<decltype(FAngelscriptSource()), FAngelscriptSource>);
}

TEST_CASE("AngelscriptCore.Basic.SourceInput.GenericPathDoesNotRequireMount", "[Basic][SourceInput]")
{
	FAngelscriptSource Exact(FString(TEXT("A.as")), MakeUtf8(""));
	FAngelscriptSource CaseFold(FString(TEXT("a.as")), MakeUtf8(""));
	FAngelscriptSource Relative(FString(TEXT("scratch/../A.as")), MakeUtf8(""));

	CHECK(FString(Exact.GetPath()) == FString(TEXT("A.as")));
	CHECK(FString(CaseFold.GetPath()) == FString(TEXT("a.as")));
	CHECK(FString(Relative.GetPath()) == FString(TEXT("scratch/../A.as")));
	CHECK(Exact.bHasSourceText);
	CHECK(CaseFold.bHasSourceText);
	CHECK(Relative.bHasSourceText);
}

TEST_CASE("AngelscriptCore.Basic.SourceInput.PreparedEmptyBody", "[Basic][SourceInput]")
{
	FUtf8String Empty;
	FAngelscriptSource Source(FString(TEXT("Empty.as")), MoveTemp(Empty));

	CHECK(Source.bHasSourceText);
	CHECK(Source.GetSourceText().Len() == 0);
	CHECK(FString(Source.GetPath()) == FString(TEXT("Empty.as")));
}

TEST_CASE("AngelscriptCore.Basic.SourceInput.IndependentPublishedVersions", "[Basic][SourceInput]")
{
	TSharedPtr<FAngelscriptSource, ESPMode::ThreadSafe> OldPrep =
		MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(
			FString(TEXT("A.as")),
			MakeUtf8("class Old {}"));
	TSharedPtr<FAngelscriptSource, ESPMode::ThreadSafe> NewPrep =
		MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(
			FString(TEXT("A.as")),
			MakeUtf8("class New {}"));

	const TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe> OldPublished =
		OldPrep.ToSharedRef();
	const TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe> NewPublished =
		NewPrep.ToSharedRef();
	OldPrep.Reset();
	NewPrep.Reset();

	CHECK(FString(OldPublished->GetPath()) == FString(TEXT("A.as")));
	CHECK(FString(NewPublished->GetPath()) == FString(TEXT("A.as")));
	CHECK(Utf8Equals(OldPublished->GetSourceText(), "class Old {}"));
	CHECK(Utf8Equals(NewPublished->GetSourceText(), "class New {}"));
}
