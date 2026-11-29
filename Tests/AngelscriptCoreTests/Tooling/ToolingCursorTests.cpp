#include "TestHarness.h"

#include "NativeToolingTestSupport.h"
#include "frontend/AST/as_ast_cast.h"

namespace
{
bool StripMarker(const FString& Marked, FString& OutSource, asUINT& OutOffset)
{
	const int32 Index = Marked.Find(TEXT("|"));
	if (Index == INDEX_NONE)
	{
		return false;
	}
	OutSource = Marked.Left(Index) + Marked.Mid(Index + 1);
	OutOffset = static_cast<asUINT>(Index);
	return true;
}
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCursor.CursorPreservesScopeWithoutSourceEdit", "[Tooling][ToolingCursor]")
{
	FString Source;
	asUINT Offset = 0;
	REQUIRE(StripMarker(
		TEXT("void F(){ int Outer=1; { int Inner=2; | } }"),
		Source,
		Offset));
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Scope.as"), Source}});
	AS_NAMESPACE_QUALIFIER asCToolingSession Session(Inputs);
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Formal = Session.Analyze({});
	CHECK(static_cast<int32>(Formal.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	REQUIRE(Formal.Result.IsValid());
	const FString BeforeDiagnostics = Formal.Result->GetSession()->SerializeStableDiagnostics();
	const FString BeforeBodies = Formal.Result->GetSession()->SerializeStableBodyProjection();
	const AS_NAMESPACE_QUALIFIER asCFunctionDecl* Function =
		AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(
			Formal.Result->GetSession()->Lookup(TEXT("F"))[0]);
	REQUIRE(Function != nullptr);
	const AS_NAMESPACE_QUALIFIER asCCompoundStmt* Body =
		AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Function->GetBody());
	REQUIRE(Body != nullptr);
	const int32 BeforeStatements = Body->GetStatements().Num();

	AS_NAMESPACE_QUALIFIER asSQueryPosition Position;
	Position.LogicalSourceKey = TEXT("Scope.as");
	Position.ByteOffset = Offset;
	const AS_NAMESPACE_QUALIFIER asSCursorContext Cursor = Session.PrepareCursor(Position, {});
	CHECK(static_cast<int32>(Cursor.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	CHECK(Cursor.IsNameVisible(TEXT("Inner")));
	CHECK(Cursor.IsNameVisible(TEXT("Outer")));
	CHECK(Formal.Result->GetSession()->SerializeStableDiagnostics() == BeforeDiagnostics);
	CHECK(Formal.Result->GetSession()->SerializeStableBodyProjection() == BeforeBodies);
	CHECK(Formal.Result->GetSession()->Lookup(TEXT("F"))[0] == Function);
	CHECK(AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Function->GetBody())
		->GetStatements().Num() == BeforeStatements);
	CHECK(FString(Formal.Result->GetInputs().Sources[0]->GetSourceText()) == Source);
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCursor.BarrierBeforeIncompleteBody", "[Tooling][ToolingCursor]")
{
	FString UseSource;
	asUINT Offset = 0;
	REQUIRE(StripMarker(
		TEXT("void F(){ Item obj; obj.| }"),
		UseSource,
		Offset));
	const FString TypeSource = TEXT("class Item { int Value; }");
	auto RunOrder = [&](const TArray<TPair<FString, FString>>& Files)
	{
		TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
			AngelscriptNativeToolingTest::MakeInputs(Files);
		AS_NAMESPACE_QUALIFIER asCToolingSession Session(Inputs);
		const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Formal = Session.Analyze({});
		REQUIRE(Formal.Result.IsValid());
		const FString BeforeDiagnostics = Formal.Result->GetSession()->SerializeStableDiagnostics();
		AS_NAMESPACE_QUALIFIER asSQueryPosition Position;
		Position.LogicalSourceKey = TEXT("A.as");
		Position.ByteOffset = Offset;
		const AS_NAMESPACE_QUALIFIER asSCursorContext Cursor = Session.PrepareCursor(Position, {});
		CHECK(static_cast<int32>(Cursor.Status)
			== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
		CHECK(Cursor.ReceiverTypeName == TEXT("Item"));
		CHECK(Formal.Result->GetSession()->SerializeStableDiagnostics() == BeforeDiagnostics);
	};
	RunOrder({{TEXT("A.as"), UseSource}, {TEXT("B.as"), TypeSource}});
	RunOrder({{TEXT("B.as"), TypeSource}, {TEXT("A.as"), UseSource}});

	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
		AngelscriptNativeToolingTest::MakeInputs(
			{{TEXT("A.as"), UseSource}, {TEXT("B.as"), TypeSource}});
	AS_NAMESPACE_QUALIFIER asCToolingSession Session(Inputs);
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Formal = Session.Analyze({});
	bool bCancelled = true;
	AS_NAMESPACE_QUALIFIER asSCancellationToken Token;
	Token.Cancelled = &bCancelled;
	AS_NAMESPACE_QUALIFIER asSQueryPosition Position;
	Position.LogicalSourceKey = TEXT("A.as");
	Position.ByteOffset = Offset;
	const AS_NAMESPACE_QUALIFIER asSCursorContext Cancelled = Session.PrepareCursor(Position, Token);
	CHECK(static_cast<int32>(Cancelled.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Cancelled));
	CHECK_FALSE(Cancelled.IsNameVisible(TEXT("obj")));
	CHECK(Cancelled.ReceiverTypeName.IsEmpty());
	REQUIRE(Formal.Result.IsValid());
	CHECK(Formal.Result->GetSession()->Lookup(TEXT("F")).Num() == 1);
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCursor.ExitedScopesAndNearestShadow", "[Tooling][ToolingCursor]")
{
	FString Source;
	asUINT Offset = 0;
	REQUIRE(StripMarker(
		TEXT("void F(int Param){ int Outer=1; { int Expired=2; } | for(int Loop=0; Loop<1; ++Loop){} { int Sibling=3; } int Later=4; }"),
		Source,
		Offset));
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Scope.as"), Source}});
	AS_NAMESPACE_QUALIFIER asCToolingSession Session(Inputs);
	AS_NAMESPACE_QUALIFIER asSQueryPosition Position;
	Position.LogicalSourceKey = TEXT("Scope.as");
	Position.ByteOffset = Offset;
	const AS_NAMESPACE_QUALIFIER asSCursorContext Cursor = Session.PrepareCursor(Position, {});
	CHECK(static_cast<int32>(Cursor.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	CHECK(Cursor.IsNameVisible(TEXT("Param")));
	CHECK(Cursor.IsNameVisible(TEXT("Outer")));
	CHECK_FALSE(Cursor.IsNameVisible(TEXT("Expired")));
	CHECK_FALSE(Cursor.IsNameVisible(TEXT("Loop")));
	CHECK_FALSE(Cursor.IsNameVisible(TEXT("Sibling")));
	CHECK_FALSE(Cursor.IsNameVisible(TEXT("Later")));

	FString ShadowSource;
	asUINT ShadowOffset = 0;
	REQUIRE(StripMarker(
		TEXT("void F(){ int Value=1; { int Value=2; | } }"),
		ShadowSource,
		ShadowOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession ShadowSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Shadow.as"), ShadowSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition ShadowPos;
	ShadowPos.LogicalSourceKey = TEXT("Shadow.as");
	ShadowPos.ByteOffset = ShadowOffset;
	const AS_NAMESPACE_QUALIFIER asSCursorContext Shadow = ShadowSession.PrepareCursor(ShadowPos, {});
	int32 ValueCount = 0;
	for (const FString& Name : Shadow.VisibleNames)
	{
		if (Name == TEXT("Value"))
		{
			++ValueCount;
		}
	}
	CHECK(ValueCount == 1);
	CHECK(Shadow.IsNameVisible(TEXT("Value")));
}
