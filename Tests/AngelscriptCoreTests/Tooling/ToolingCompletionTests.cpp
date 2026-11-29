#include "TestHarness.h"

#include "NativeToolingTestSupport.h"
#include "as_builder.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_type_context.h"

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

bool HasItem(
	const AS_NAMESPACE_QUALIFIER asSCompletionResult& Result,
	const FString& Name)
{
	for (const AS_NAMESPACE_QUALIFIER asSCompletionItem& Item : Result.Items)
	{
		if (Item.Name == Name)
		{
			return true;
		}
	}
	return false;
}

const AS_NAMESPACE_QUALIFIER asSSignatureCandidate* FindSignature(
	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult& Result,
	int32 ParameterCount)
{
	for (const AS_NAMESPACE_QUALIFIER asSSignatureCandidate& Signature : Result.Signatures)
	{
		if (Signature.Parameters.Num() == ParameterCount)
		{
			return &Signature;
		}
	}
	return nullptr;
}
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCompletion.ScopeAndMemberCompletion", "[Tooling][ToolingCompletion]")
{
	FString MemberSource;
	asUINT MemberOffset = 0;
	REQUIRE(StripMarker(
		TEXT("class Item { int Value; private int Hidden; } void F(){ Item obj; obj.| }"),
		MemberSource,
		MemberOffset));
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> MemberInputs =
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Member.as"), MemberSource}});
	AS_NAMESPACE_QUALIFIER asCToolingSession MemberSession(MemberInputs);
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Formal = MemberSession.Analyze({});
	REQUIRE(Formal.Result.IsValid());
	const FString Before = Formal.Result->GetSession()->SerializeStableDiagnostics();
	AS_NAMESPACE_QUALIFIER asSQueryPosition MemberPos;
	MemberPos.LogicalSourceKey = TEXT("Member.as");
	MemberPos.ByteOffset = MemberOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Members = MemberSession.Complete(MemberPos, {});
	CHECK(static_cast<int32>(Members.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	CHECK(HasItem(Members, TEXT("Value")));
	CHECK_FALSE(HasItem(Members, TEXT("Hidden")));

	FString ScopeSource;
	asUINT ScopeOffset = 0;
	REQUIRE(StripMarker(
		TEXT("void F(){ int Outer=1; { int Inner=2; | int Later=3; } }"),
		ScopeSource,
		ScopeOffset));
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> ScopeInputs =
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Scope.as"), ScopeSource}});
	AS_NAMESPACE_QUALIFIER asCToolingSession ScopeSession(ScopeInputs);
	AS_NAMESPACE_QUALIFIER asSQueryPosition ScopePos;
	ScopePos.LogicalSourceKey = TEXT("Scope.as");
	ScopePos.ByteOffset = ScopeOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Scope = ScopeSession.Complete(ScopePos, {});
	CHECK(HasItem(Scope, TEXT("Inner")));
	CHECK(HasItem(Scope, TEXT("Outer")));
	CHECK_FALSE(HasItem(Scope, TEXT("Later")));

	FString PartialSource;
	asUINT PartialOffset = 0;
	REQUIRE(StripMarker(
		TEXT("class Item { int Value; } void F(){ Item obj; obj.Va| }"),
		PartialSource,
		PartialOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession PartialSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Partial.as"), PartialSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition PartialPos;
	PartialPos.LogicalSourceKey = TEXT("Partial.as");
	PartialPos.ByteOffset = PartialOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Partial = PartialSession.Complete(PartialPos, {});
	CHECK(HasItem(Partial, TEXT("Value")));
	bool bFoundReplacement = false;
	for (const AS_NAMESPACE_QUALIFIER asSCompletionItem& Item : Partial.Items)
	{
		if (Item.Name == TEXT("Value") && Item.Replacement.IsOrdered())
		{
			bFoundReplacement = Item.Replacement.End.ByteOffset > Item.Replacement.Begin.ByteOffset;
		}
	}
	CHECK(bFoundReplacement);
	CHECK(Formal.Result->GetSession()->SerializeStableDiagnostics() == Before);
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCompletion.RealSignatureContext", "[Tooling][ToolingCompletion]")
{
	auto HelpAt = [](const FString& Marked)
	{
		FString Source;
		asUINT Offset = 0;
		StripMarker(Marked, Source, Offset);
		const FString Header = TEXT("int Pick(int First, int Second=2);\nint Outer(int A, int B);\nint Inner(int X, int Y);\n");
		TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
			AngelscriptNativeToolingTest::MakeInputs({{TEXT("Pick.as"), Header + Source}});
		AS_NAMESPACE_QUALIFIER asCToolingSession Session(Inputs);
		AS_NAMESPACE_QUALIFIER asSQueryPosition Position;
		Position.LogicalSourceKey = TEXT("Pick.as");
		Position.ByteOffset = Offset + static_cast<asUINT>(Header.Len());
		return Session.GetSignatureHelp(Position, {});
	};

	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Open = HelpAt(TEXT("int F(){ Pick(| }"));
	CHECK(static_cast<int32>(Open.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	CHECK(Open.CallName == TEXT("Pick"));
	CHECK(Open.ActiveParameter == 0);

	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Second = HelpAt(TEXT("int F(){ Pick(1, | }"));
	CHECK(Second.CallName == TEXT("Pick"));
	CHECK(Second.ActiveParameter == 1);

	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Named = HelpAt(TEXT("int F(){ Pick(Second: | }"));
	CHECK(Named.CallName == TEXT("Pick"));
	CHECK(Named.ActiveParameter == 1);

	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Nested = HelpAt(TEXT("int F(){ Outer(Inner(1, | }"));
	CHECK(Nested.CallName == TEXT("Inner"));
	CHECK(Nested.ActiveParameter == 1);

	FString StringSource;
	asUINT StringOffset = 0;
	REQUIRE(StripMarker(
		TEXT("int F(){ /* | */ return 1; }"),
		StringSource,
		StringOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession CommentSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Comment.as"), StringSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition CommentPos;
	CommentPos.LogicalSourceKey = TEXT("Comment.as");
	CommentPos.ByteOffset = StringOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Comment = CommentSession.Complete(CommentPos, {});
	CHECK(static_cast<int32>(Comment.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	CHECK(Comment.Items.Num() == 0);
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCompletion.ExitedScopesAndNearestShadow", "[Tooling][ToolingCompletion]")
{
	FString Source;
	asUINT Offset = 0;
	REQUIRE(StripMarker(
		TEXT("void F(int Param){ int Outer=1; { int Expired=2; } | }"),
		Source,
		Offset));
	AS_NAMESPACE_QUALIFIER asCToolingSession Session(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Scope.as"), Source}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition Position;
	Position.LogicalSourceKey = TEXT("Scope.as");
	Position.ByteOffset = Offset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Result = Session.Complete(Position, {});
	CHECK(HasItem(Result, TEXT("Param")));
	CHECK(HasItem(Result, TEXT("Outer")));
	CHECK_FALSE(HasItem(Result, TEXT("Expired")));
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCompletion.GrammarExpectedTypeAndSourceOwnership", "[Tooling][ToolingCompletion]")
{
	const FString Header = TEXT("namespace N { class Item {} }\n");
	FString FileSource;
	asUINT FileOffset = 0;
	REQUIRE(StripMarker(Header + TEXT("|"), FileSource, FileOffset));
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> FileInputs =
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("File.as"), FileSource}});
	AS_NAMESPACE_QUALIFIER asCToolingSession FileSession(FileInputs);
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Formal = FileSession.Analyze({});
	REQUIRE(Formal.Result.IsValid());
	const FString BeforeDiag = Formal.Result->GetSession()->SerializeStableDiagnostics();
	const FString BeforeBody = Formal.Result->GetSession()->SerializeStableBodyProjection();
	AS_NAMESPACE_QUALIFIER asSQueryPosition FilePos;
	FilePos.LogicalSourceKey = TEXT("File.as");
	FilePos.ByteOffset = FileOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult FileComplete = FileSession.Complete(FilePos, {});
	CHECK(static_cast<int32>(FileComplete.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	CHECK(HasItem(FileComplete, TEXT("N")));
	CHECK(HasItem(FileComplete, TEXT("Item")));
	CHECK(HasItem(FileComplete, TEXT("class")));
	CHECK(HasItem(FileComplete, TEXT("namespace")));
	CHECK(HasItem(FileComplete, TEXT("int")));
	CHECK_FALSE(HasItem(FileComplete, TEXT("function")));
	CHECK_FALSE(HasItem(FileComplete, TEXT("lambda")));
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Repeat = FileSession.Complete(FilePos, {});
	CHECK(Repeat.Items.Num() == FileComplete.Items.Num());
	CHECK(Formal.Result->GetSession()->SerializeStableDiagnostics() == BeforeDiag);
	CHECK(Formal.Result->GetSession()->SerializeStableBodyProjection() == BeforeBody);
	CHECK(FString(Formal.Result->GetInputs().Sources[0]->GetSourceText()) == FileSource);

	FString RankSource;
	asUINT RankOffset = 0;
	REQUIRE(StripMarker(
		TEXT("int F(){ float Wrong=1; int Ready=2; return | }"),
		RankSource,
		RankOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession RankSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Rank.as"), RankSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition RankPos;
	RankPos.LogicalSourceKey = TEXT("Rank.as");
	RankPos.ByteOffset = RankOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Ranked = RankSession.Complete(RankPos, {});
	int32 ReadyRank = MAX_int32;
	int32 WrongRank = MAX_int32;
	for (const AS_NAMESPACE_QUALIFIER asSCompletionItem& Item : Ranked.Items)
	{
		if (Item.Name == TEXT("Ready"))
		{
			ReadyRank = Item.Rank;
		}
		if (Item.Name == TEXT("Wrong"))
		{
			WrongRank = Item.Rank;
		}
	}
	CHECK(HasItem(Ranked, TEXT("Ready")));
	CHECK(HasItem(Ranked, TEXT("Wrong")));
	CHECK(ReadyRank < WrongRank);

	FString PartialSource;
	asUINT PartialOffset = 0;
	REQUIRE(StripMarker(
		TEXT("class Item { int Value; } void F(){ Item obj; obj.Va| }"),
		PartialSource,
		PartialOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession PartialSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Partial.as"), PartialSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition PartialPos;
	PartialPos.LogicalSourceKey = TEXT("Partial.as");
	PartialPos.ByteOffset = PartialOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Partial = PartialSession.Complete(PartialPos, {});
	bool bVaOnly = false;
	for (const AS_NAMESPACE_QUALIFIER asSCompletionItem& Item : Partial.Items)
	{
		if (Item.Name == TEXT("Value") && Item.Replacement.IsOrdered())
		{
			bVaOnly = Item.Replacement.End.ByteOffset - Item.Replacement.Begin.ByteOffset == 2;
		}
	}
	CHECK(bVaOnly);
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCompletion.ProtectedMemberFromFreeFunction", "[Tooling][ToolingCompletion]")
{
	FString Source;
	asUINT Offset = 0;
	REQUIRE(StripMarker(
		TEXT("class Item { protected int Hidden; int Value; } void F(){ Item obj; obj.| }"),
		Source,
		Offset));
	AS_NAMESPACE_QUALIFIER asCToolingSession Session(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Protected.as"), Source}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition Position;
	Position.LogicalSourceKey = TEXT("Protected.as");
	Position.ByteOffset = Offset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Result = Session.Complete(Position, {});
	CHECK(HasItem(Result, TEXT("Value")));
	CHECK_FALSE(HasItem(Result, TEXT("Hidden")));

	const FString Denied =
		TEXT("class Item { protected int Hidden; int Value; } void F(){ Item obj; obj.Hidden; }");
	AS_NAMESPACE_QUALIFIER asCToolingSession DeniedSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Denied.as"), Denied}}));
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse DeniedAnalysis = DeniedSession.Analyze({});
	REQUIRE(DeniedAnalysis.Result.IsValid());
	CHECK(DeniedAnalysis.Result->GetSession()->SerializeStableBodyDiagnostics().Contains(
		TEXT("inaccessible-member")));

	const FString Allowed =
		TEXT("class Item { protected int Hidden; int Value; } void F(){ Item obj; obj.Value; }");
	AS_NAMESPACE_QUALIFIER asCToolingSession AllowedSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Allowed.as"), Allowed}}));
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse AllowedAnalysis = AllowedSession.Analyze({});
	REQUIRE(AllowedAnalysis.Result.IsValid());
	CHECK_FALSE(AllowedAnalysis.Result->GetSession()->SerializeStableBodyDiagnostics().Contains(
		TEXT("inaccessible-member")));
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCompletion.LegalClassAccessAndCompatibleReceiver", "[Tooling][ToolingCompletion]")
{
	FString InsideSource;
	asUINT InsideOffset = 0;
	REQUIRE(StripMarker(
		TEXT("class Item { private int Secret; protected int Family; int Value; void Mutate(); void Peek() const; void Inside(){ this.| } }"),
		InsideSource,
		InsideOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession InsideSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Inside.as"), InsideSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition InsidePos;
	InsidePos.LogicalSourceKey = TEXT("Inside.as");
	InsidePos.ByteOffset = InsideOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Inside = InsideSession.Complete(InsidePos, {});
	CHECK(HasItem(Inside, TEXT("Secret")));
	CHECK(HasItem(Inside, TEXT("Family")));
	CHECK(HasItem(Inside, TEXT("Value")));
	CHECK(HasItem(Inside, TEXT("Mutate")));
	CHECK(HasItem(Inside, TEXT("Peek")));

	FString DerivedSource;
	asUINT DerivedOffset = 0;
	REQUIRE(StripMarker(
		TEXT("class Item { private int Secret; protected int Family; int Value; } class Child : Item { void Derived(){ this.| } }"),
		DerivedSource,
		DerivedOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession DerivedSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Derived.as"), DerivedSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition DerivedPos;
	DerivedPos.LogicalSourceKey = TEXT("Derived.as");
	DerivedPos.ByteOffset = DerivedOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Derived = DerivedSession.Complete(DerivedPos, {});
	CHECK(HasItem(Derived, TEXT("Family")));
	CHECK(HasItem(Derived, TEXT("Value")));
	CHECK_FALSE(HasItem(Derived, TEXT("Secret")));

	FString ConstSource;
	asUINT ConstOffset = 0;
	REQUIRE(StripMarker(
		TEXT("class Item { void Mutate(); void Peek() const; } void F(){ const Item obj; obj.| }"),
		ConstSource,
		ConstOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession ConstSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Const.as"), ConstSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition ConstPos;
	ConstPos.LogicalSourceKey = TEXT("Const.as");
	ConstPos.ByteOffset = ConstOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult ConstReceiver = ConstSession.Complete(ConstPos, {});
	CHECK(HasItem(ConstReceiver, TEXT("Peek")));
	CHECK_FALSE(HasItem(ConstReceiver, TEXT("Mutate")));

	FString MutableSource;
	asUINT MutableOffset = 0;
	REQUIRE(StripMarker(
		TEXT("class Item { void Mutate(); void Peek() const; } void F(){ Item obj; obj.| }"),
		MutableSource,
		MutableOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession MutableSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Mutable.as"), MutableSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition MutablePos;
	MutablePos.LogicalSourceKey = TEXT("Mutable.as");
	MutablePos.ByteOffset = MutableOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult MutableReceiver = MutableSession.Complete(MutablePos, {});
	CHECK(HasItem(MutableReceiver, TEXT("Peek")));
	CHECK(HasItem(MutableReceiver, TEXT("Mutate")));

	FString UnrelatedSource;
	asUINT UnrelatedOffset = 0;
	REQUIRE(StripMarker(
		TEXT("class Other { int OtherValue; } class Item { int Value; } void F(){ Item obj; obj.| }"),
		UnrelatedSource,
		UnrelatedOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession UnrelatedSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Unrelated.as"), UnrelatedSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition UnrelatedPos;
	UnrelatedPos.LogicalSourceKey = TEXT("Unrelated.as");
	UnrelatedPos.ByteOffset = UnrelatedOffset;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Unrelated = UnrelatedSession.Complete(UnrelatedPos, {});
	CHECK(HasItem(Unrelated, TEXT("Value")));
	CHECK_FALSE(HasItem(Unrelated, TEXT("OtherValue")));
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCompletion.ObservableOverloadAndNamedArgumentPayload", "[Tooling][ToolingCompletion]")
{
	const FString Header = TEXT("int Pick(int First, int Second=2);\nfloat Pick(float First);\n");
	auto HelpAt = [&Header](const FString& Marked)
	{
		FString Source;
		asUINT Offset = 0;
		StripMarker(Marked, Source, Offset);
		TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
			AngelscriptNativeToolingTest::MakeInputs({{TEXT("Pick.as"), Header + Source}});
		AS_NAMESPACE_QUALIFIER asCToolingSession Session(Inputs);
		AS_NAMESPACE_QUALIFIER asSQueryPosition Position;
		Position.LogicalSourceKey = TEXT("Pick.as");
		Position.ByteOffset = Offset + static_cast<asUINT>(Header.Len());
		return Session.GetSignatureHelp(Position, {});
	};

	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Open = HelpAt(TEXT("int F(){ Pick(| }"));
	CHECK(Open.CallName == TEXT("Pick"));
	CHECK(Open.Signatures.Num() == 2);
	const AS_NAMESPACE_QUALIFIER asSSignatureCandidate* Wide = FindSignature(Open, 2);
	const AS_NAMESPACE_QUALIFIER asSSignatureCandidate* Narrow = FindSignature(Open, 1);
	REQUIRE(Wide != nullptr);
	REQUIRE(Narrow != nullptr);
	CHECK(Wide->Parameters[0].Name == TEXT("First"));
	CHECK(Wide->Parameters[1].Name == TEXT("Second"));
	CHECK(Wide->Parameters[1].bHasDefault);
	CHECK(Narrow->Parameters[0].Name == TEXT("First"));
	CHECK(Wide->bViable);
	CHECK(Narrow->bViable);
	bool bSawUnknownFuture = false;
	for (const AS_NAMESPACE_QUALIFIER asEArgumentSlotKind Slot : Wide->FormalSlots)
	{
		bSawUnknownFuture |= Slot == AS_NAMESPACE_QUALIFIER asEArgumentSlotKind::UnknownFuture;
	}
	CHECK(bSawUnknownFuture);

	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Named = HelpAt(TEXT("int F(){ Pick(Second: 4, First: 3| }"));
	const AS_NAMESPACE_QUALIFIER asSSignatureCandidate* NamedWide = FindSignature(Named, 2);
	REQUIRE(NamedWide != nullptr);
	CHECK(NamedWide->bViable);
	REQUIRE(NamedWide->AuthoredToFormal.Num() == 2);
	CHECK(NamedWide->AuthoredToFormal[0] == 1);
	CHECK(NamedWide->AuthoredToFormal[1] == 0);

	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Duplicate = HelpAt(TEXT("int F(){ Pick(First: 1, First: | }"));
	const AS_NAMESPACE_QUALIFIER asSSignatureCandidate* DuplicateWide = FindSignature(Duplicate, 2);
	REQUIRE(DuplicateWide != nullptr);
	CHECK_FALSE(DuplicateWide->bViable);
	CHECK(static_cast<int32>(DuplicateWide->Rejection)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asECandidateRejection::DuplicateNamedArgument));

	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Incompatible = HelpAt(TEXT("int F(){ Pick(true, | }"));
	bool bSawIncompatible = false;
	for (const AS_NAMESPACE_QUALIFIER asSSignatureCandidate& Signature : Incompatible.Signatures)
	{
		bSawIncompatible |= Signature.Rejection == AS_NAMESPACE_QUALIFIER asECandidateRejection::IncompatibleArgument;
	}
	CHECK(bSawIncompatible);
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCompletion.NestedHostAndNonmutationBoundaries", "[Tooling][ToolingCompletion]")
{
	FString InnerSource;
	asUINT InnerOffset = 0;
	REQUIRE(StripMarker(
		TEXT("int Outer(int A, int B);\nint Inner(int X, int Y);\nint F(){ Outer(Inner(1, | }"),
		InnerSource,
		InnerOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession InnerSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Nested.as"), InnerSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition InnerPos;
	InnerPos.LogicalSourceKey = TEXT("Nested.as");
	InnerPos.ByteOffset = InnerOffset;
	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Inner = InnerSession.GetSignatureHelp(InnerPos, {});
	CHECK(Inner.CallName == TEXT("Inner"));
	CHECK(Inner.ActiveParameter == 1);

	FString OuterSource;
	asUINT OuterOffset = 0;
	REQUIRE(StripMarker(
		TEXT("int Outer(int A, int B);\nint Inner(int X, int Y);\nint F(){ Outer(Inner(1), | }"),
		OuterSource,
		OuterOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession OuterSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Nested.as"), OuterSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition OuterPos;
	OuterPos.LogicalSourceKey = TEXT("Nested.as");
	OuterPos.ByteOffset = OuterOffset;
	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Outer = OuterSession.GetSignatureHelp(OuterPos, {});
	CHECK(Outer.CallName == TEXT("Outer"));
	CHECK(Outer.ActiveParameter == 1);

	FString ListSource;
	asUINT ListOffset = 0;
	REQUIRE(StripMarker(
		TEXT("int Outer(int A, int B);\nint F(){ Outer({1, 2, |}) }"),
		ListSource,
		ListOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession ListSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("List.as"), ListSource}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition ListPos;
	ListPos.LogicalSourceKey = TEXT("List.as");
	ListPos.ByteOffset = ListOffset;
	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult List = ListSession.GetSignatureHelp(ListPos, {});
	CHECK(List.CallName == TEXT("Outer"));
	CHECK(List.ActiveParameter == 0);

	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> TypeContext =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TUniquePtr<asCDefinitions> Set = MakeUnique<asCDefinitions>();
	REQUIRE(Set->SetIdentityContext(TypeContext) == asEDefinitionResult::Succeeded);
	AS_NAMESPACE_QUALIFIER asSStableKey IntType;
	REQUIRE(
		TypeContext->InternPrimitiveTypeUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, IntType)
		== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	asSFunctionIdentityDescriptor WideIdentity;
	WideIdentity.StableScope = TEXT("tooling-host");
	WideIdentity.NamespacePath = {TEXT("Host")};
	WideIdentity.Name = TEXT("Pick");
	WideIdentity.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global;
	WideIdentity.ReturnType = IntType;
	WideIdentity.Parameters.Add({IntType});
	WideIdentity.Parameters.Add({IntType});
	AS_NAMESPACE_QUALIFIER asSStableKey WideKey;
	asCScriptFunction* Wide = nullptr;
	asSDefinitionParameter First;
	First.Name = "First";
	First.Type = Set->Primitive(ttInt);
	asSDefinitionParameter Second;
	Second.Name = "Second";
	Second.Type = Set->Primitive(ttInt);
	Second.DefaultArgument = "2";
	REQUIRE(
		TypeContext->GetIdentityRegistry().InternFunction(WideIdentity, WideKey)
		== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	REQUIRE(Set->CreateFunction(WideKey, "Pick", "Host", asFUNC_SCRIPT, Wide) == asEDefinitionResult::Succeeded);
	REQUIRE(Set->DefineFunction(*Wide, Set->Primitive(ttInt), {First, Second}) == asEDefinitionResult::Succeeded);
	REQUIRE(
		Set->SetFunctionDeclarationFacts(*Wide, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global)
		== asEDefinitionResult::Succeeded);
	asSFunctionIdentityDescriptor NarrowIdentity = WideIdentity;
	NarrowIdentity.Parameters.Reset();
	NarrowIdentity.Parameters.Add({IntType});
	AS_NAMESPACE_QUALIFIER asSStableKey NarrowKey;
	asCScriptFunction* Narrow = nullptr;
	asSDefinitionParameter Value;
	Value.Name = "Value";
	Value.Type = Set->Primitive(ttInt);
	REQUIRE(
		TypeContext->GetIdentityRegistry().InternFunction(NarrowIdentity, NarrowKey)
		== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	REQUIRE(Set->CreateFunction(NarrowKey, "Pick", "Host", asFUNC_SCRIPT, Narrow) == asEDefinitionResult::Succeeded);
	REQUIRE(Set->DefineFunction(*Narrow, Set->Primitive(ttInt), {Value}) == asEDefinitionResult::Succeeded);
	REQUIRE(
		Set->SetFunctionDeclarationFacts(*Narrow, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global)
		== asEDefinitionResult::Succeeded);
	REQUIRE(Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	REQUIRE(Set->Freeze() == asEDefinitionResult::Succeeded);
	REQUIRE(Set->ValidateFrozenDefinitions());
	TSharedPtr<asCDefinitions, ESPMode::ThreadSafe> Host(Set.Release());
	FString HostSource;
	asUINT HostOffset = 0;
	REQUIRE(StripMarker(TEXT("int F(){ Host::Pick(| }"), HostSource, HostOffset));
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> HostInputs =
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Host.as"), HostSource}}, TypeContext, Host);
	AS_NAMESPACE_QUALIFIER asCToolingSession HostSession(HostInputs);
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Formal = HostSession.Analyze({});
	REQUIRE(Formal.Result.IsValid());
	const FString BeforeDiag = Formal.Result->GetSession()->SerializeStableDiagnostics();
	const FString BeforeBody = Formal.Result->GetSession()->SerializeStableBodyProjection();
	const int32 BeforeNodes = Formal.Result->GetASTContext()->GetNodeCount();
	AS_NAMESPACE_QUALIFIER asSQueryPosition HostPos;
	HostPos.LogicalSourceKey = TEXT("Host.as");
	HostPos.ByteOffset = HostOffset;
	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult FirstHelp = HostSession.GetSignatureHelp(HostPos, {});
	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult RepeatHelp = HostSession.GetSignatureHelp(HostPos, {});
	int32 Unsupported = 0;
	int32 Viable = 0;
	for (const AS_NAMESPACE_QUALIFIER asSSignatureCandidate& Signature : FirstHelp.Signatures)
	{
		if (Signature.Rejection == AS_NAMESPACE_QUALIFIER asECandidateRejection::UnsupportedDefault)
		{
			++Unsupported;
			CHECK_FALSE(Signature.bViable);
		}
		if (Signature.bViable)
		{
			++Viable;
		}
	}
	CHECK(Unsupported == 1);
	CHECK(Viable == 1);
	CHECK(RepeatHelp.Signatures.Num() == FirstHelp.Signatures.Num());
	CHECK(Formal.Result->GetSession()->SerializeStableDiagnostics() == BeforeDiag);
	CHECK(Formal.Result->GetSession()->SerializeStableBodyProjection() == BeforeBody);
	CHECK(Formal.Result->GetASTContext()->GetNodeCount() == BeforeNodes);

	AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Retained = FirstHelp;
	{
		AS_NAMESPACE_QUALIFIER asCToolingSession Dropped(HostInputs);
		Retained = Dropped.GetSignatureHelp(HostPos, {});
	}
	CHECK(Retained.Signatures.Num() == FirstHelp.Signatures.Num());
	CHECK(Retained.CallName == FirstHelp.CallName);
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCompletion.InvalidUnavailableAndEmptyAreDistinct", "[Tooling][ToolingCompletion]")
{
	const FString ValidText = TEXT("void F(){}");
	AS_NAMESPACE_QUALIFIER asCToolingSession Session(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Valid.as"), ValidText}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition Missing;
	Missing.LogicalSourceKey = TEXT("Missing.as");
	Missing.ByteOffset = 0;
	CHECK(static_cast<int32>(Session.Complete(Missing, {}).Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::InvalidPosition));
	CHECK(static_cast<int32>(Session.GetSignatureHelp(Missing, {}).Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::InvalidPosition));

	AS_NAMESPACE_QUALIFIER asSQueryPosition PastEnd;
	PastEnd.LogicalSourceKey = TEXT("Valid.as");
	PastEnd.ByteOffset = static_cast<asUINT>(ValidText.Len()) + 1;
	CHECK(static_cast<int32>(Session.Complete(PastEnd, {}).Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::InvalidPosition));

	AS_NAMESPACE_QUALIFIER asSQueryPosition EmptyKey;
	EmptyKey.ByteOffset = 0;
	CHECK(static_cast<int32>(Session.Complete(EmptyKey, {}).Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::InvalidInput));

	AS_NAMESPACE_QUALIFIER asCToolingSession UtfSession(
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Utf.as"), TEXT("π")}}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition MidCodepoint;
	MidCodepoint.LogicalSourceKey = TEXT("Utf.as");
	MidCodepoint.ByteOffset = 1;
	CHECK(static_cast<int32>(UtfSession.Complete(MidCodepoint, {}).Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::InvalidPosition));

	AS_NAMESPACE_QUALIFIER asSQueryPosition FileEnd;
	FileEnd.LogicalSourceKey = TEXT("Valid.as");
	FileEnd.ByteOffset = static_cast<asUINT>(ValidText.Len());
	CHECK(static_cast<int32>(Session.Complete(FileEnd, {}).Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));

	Session.DebugFailNextDeclarationStage();
	AS_NAMESPACE_QUALIFIER asSQueryPosition Inside;
	Inside.LogicalSourceKey = TEXT("Valid.as");
	Inside.ByteOffset = 0;
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Unavailable = Session.Complete(Inside, {});
	CHECK(static_cast<int32>(Unavailable.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::AnalysisUnavailable));
	CHECK(Unavailable.Items.Num() == 0);
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCompletion.CancellationAfterWorkStarts", "[Tooling][ToolingCompletion]")
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Work.as"), TEXT("void F(){ int Ready=1; | }")}});
	FString Source;
	asUINT Offset = 0;
	REQUIRE(StripMarker(TEXT("void F(){ int Ready=1; | }"), Source, Offset));
	Inputs = AngelscriptNativeToolingTest::MakeInputs({{TEXT("Work.as"), Source}});
	AS_NAMESPACE_QUALIFIER asCToolingSession Session(Inputs);
	bool bCancelled = false;
	AS_NAMESPACE_QUALIFIER asSCancellationToken Token;
	Token.Cancelled = &bCancelled;
	AS_NAMESPACE_QUALIFIER asSQueryPosition Position;
	Position.LogicalSourceKey = TEXT("Work.as");
	Position.ByteOffset = Offset;
	Session.DebugCancelAt(
		AS_NAMESPACE_QUALIFIER asCToolingSession::asEToolingCancelCheckpoint::AfterDeclarations,
		&bCancelled);
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Cancelled = Session.Complete(Position, Token);
	CHECK(static_cast<int32>(Cancelled.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Cancelled));
	CHECK(Cancelled.Items.Num() == 0);

	bCancelled = false;
	Session.DebugCancelAt(
		AS_NAMESPACE_QUALIFIER asCToolingSession::asEToolingCancelCheckpoint::DuringCursorParse,
		&bCancelled);
	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult CancelledHelp = Session.GetSignatureHelp(Position, Token);
	CHECK(static_cast<int32>(CancelledHelp.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Cancelled));
	CHECK(CancelledHelp.Signatures.Num() == 0);

	const AS_NAMESPACE_QUALIFIER asSCompletionResult Recovered = Session.Complete(Position, {});
	CHECK(static_cast<int32>(Recovered.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	CHECK(HasItem(Recovered, TEXT("Ready")));
}

TEST_CASE("AngelscriptCore.Tooling.ToolingCompletion.OneActualDeclarationPreparation", "[Tooling][ToolingCompletion]")
{
	FString CompleteSource;
	asUINT CompleteOffset = 0;
	REQUIRE(StripMarker(
		TEXT("void F(){ int Ready=1; | }"),
		CompleteSource,
		CompleteOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession CompleteSession(
		AngelscriptNativeToolingTest::MakeInputs({
			{TEXT("A.as"), CompleteSource},
			{TEXT("B.as"), TEXT("void G(){ int Other=2; }")},
		}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition CompletePos;
	CompletePos.LogicalSourceKey = TEXT("A.as");
	CompletePos.ByteOffset = CompleteOffset;
	AS_NAMESPACE_QUALIFIER asCBuilder::DebugResetDeclarationsResolvedEntries();
	const AS_NAMESPACE_QUALIFIER asSCompletionResult Completed = CompleteSession.Complete(CompletePos, {});
	CHECK(static_cast<int32>(Completed.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	CHECK(HasItem(Completed, TEXT("Ready")));
	CHECK(AS_NAMESPACE_QUALIFIER asCBuilder::DebugGetDeclarationsResolvedEntries() == 1);

	AS_NAMESPACE_QUALIFIER asCBuilder::DebugResetDeclarationsResolvedEntries();
	CHECK(static_cast<int32>(CompleteSession.Complete(CompletePos, {}).Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	CHECK(AS_NAMESPACE_QUALIFIER asCBuilder::DebugGetDeclarationsResolvedEntries() == 1);

	FString HelpSource;
	asUINT HelpOffset = 0;
	REQUIRE(StripMarker(
		TEXT("void Pick(int A); void F(){ Pick(|); }"),
		HelpSource,
		HelpOffset));
	AS_NAMESPACE_QUALIFIER asCToolingSession HelpSession(
		AngelscriptNativeToolingTest::MakeInputs({
			{TEXT("A.as"), HelpSource},
			{TEXT("B.as"), TEXT("void G(){}")},
		}));
	AS_NAMESPACE_QUALIFIER asSQueryPosition HelpPos;
	HelpPos.LogicalSourceKey = TEXT("A.as");
	HelpPos.ByteOffset = HelpOffset;
	AS_NAMESPACE_QUALIFIER asCBuilder::DebugResetDeclarationsResolvedEntries();
	const AS_NAMESPACE_QUALIFIER asSSignatureHelpResult Help = HelpSession.GetSignatureHelp(HelpPos, {});
	CHECK(static_cast<int32>(Help.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	CHECK(Help.CallName == TEXT("Pick"));
	CHECK(AS_NAMESPACE_QUALIFIER asCBuilder::DebugGetDeclarationsResolvedEntries() == 1);

	AS_NAMESPACE_QUALIFIER asCBuilder::DebugResetDeclarationsResolvedEntries();
	const AS_NAMESPACE_QUALIFIER asSCursorContext Cursor = CompleteSession.PrepareCursor(CompletePos, {});
	CHECK(static_cast<int32>(Cursor.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	CHECK(AS_NAMESPACE_QUALIFIER asCBuilder::DebugGetDeclarationsResolvedEntries() == 1);
}
