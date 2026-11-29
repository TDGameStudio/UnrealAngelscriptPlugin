#include "TestHarness.h"

#include "NativeToolingTestSupport.h"

#include "as_builder.h"
#include "as_objecttype.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_ast_context.h"
#include "frontend/AST/as_decl.h"
#include "frontend/AST/as_expr.h"

TEST_CASE("AngelscriptCore.Tooling.ToolingAnalysis.RetainedOwnershipClosure", "[Tooling][ToolingAnalysis]")
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Types =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TSharedPtr<asCDefinitions, ESPMode::ThreadSafe> Host =
		AngelscriptNativeToolingTest::MakeHostType(Types, TEXT("HostValue"));
	REQUIRE(Host.IsValid());
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
		AngelscriptNativeToolingTest::MakeInputs(
			{{TEXT("Use.as"), TEXT("int Use(HostValue@ Value){ return 1; }")}},
			Types,
			Host);
	Host.Reset();
	AS_NAMESPACE_QUALIFIER asCToolingSession Session(Inputs);
	Inputs = MakeShared<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe>();
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Response = Session.Analyze({});
	CHECK(static_cast<int32>(Response.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	REQUIRE(Response.Result.IsValid());
	REQUIRE(Response.Result->GetSession() != nullptr);
	CHECK(Response.Result->GetSession()->Lookup(TEXT("Use")).Num() == 1);
	REQUIRE(Response.Result->GetInputs().OwnedDefinitions.Num() == 1);
	CHECK(Response.Result->GetInputs().OwnedDefinitions[0]->IsFrozen());
}

TEST_CASE("AngelscriptCore.Tooling.ToolingAnalysis.PartialReadFreeze", "[Tooling][ToolingAnalysis]")
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
		AngelscriptNativeToolingTest::MakeInputs(
			{{TEXT("Partial.as"), TEXT("int F(){ return Missing; } int G(){ return 2; }")}});
	AS_NAMESPACE_QUALIFIER asCToolingSession Session(Inputs);
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Response = Session.Analyze({});
	CHECK(static_cast<int32>(Response.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Partial));
	REQUIRE(Response.Result.IsValid());
	const AS_NAMESPACE_QUALIFIER asCCompilationSession* Compilation = Response.Result->GetSession();
	REQUIRE(Compilation != nullptr);
	REQUIRE(Compilation->Lookup(TEXT("G")).Num() == 1);
	auto* Function = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(
		Compilation->Lookup(TEXT("G"))[0]);
	REQUIRE(Function != nullptr);
	CHECK(Function->GetBody() != nullptr);
	AS_NAMESPACE_QUALIFIER asCASTContext* Context = Response.Result->GetASTContext();
	REQUIRE(Context != nullptr);
	CHECK(Context->IsFrozenForTooling());
	CHECK_FALSE(Context->IsSealed());
	AS_NAMESPACE_QUALIFIER asCSourceRange Range = Function->GetSourceRange();
	CHECK(Context->Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(int64(1), Range) == nullptr);
	CHECK_FALSE(const_cast<AS_NAMESPACE_QUALIFIER asCCompilationSession*>(Compilation)->VerifyAST());
}

TEST_CASE("AngelscriptCore.Tooling.ToolingAnalysis.IdentityAndCancellation", "[Tooling][ToolingAnalysis]")
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Types =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TSharedPtr<asCDefinitions, ESPMode::ThreadSafe> Host =
		AngelscriptNativeToolingTest::MakeHostType(Types, TEXT("HostValue"));
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Hosted =
		AngelscriptNativeToolingTest::MakeInputs(
			{{TEXT("Same.as"), TEXT("int F(){ return 1; }")}},
			Types,
			Host);
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Bare =
		AngelscriptNativeToolingTest::MakeInputs(
			{{TEXT("Same.as"), TEXT("int F(){ return 1; }")}});
	AS_NAMESPACE_QUALIFIER asCToolingSession HostedSession(Hosted);
	AS_NAMESPACE_QUALIFIER asCToolingSession BareSession(Bare);
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse HostedResponse = HostedSession.Analyze({});
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse BareResponse = BareSession.Analyze({});
	REQUIRE(HostedResponse.Result.IsValid());
	REQUIRE(BareResponse.Result.IsValid());
	auto* Function = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(
		HostedResponse.Result->GetSession()->Lookup(TEXT("F"))[0]);
	const AS_NAMESPACE_QUALIFIER asSAnalysisEntityHandle Handle = HostedResponse.Result->MakeHandle(Function);
	CHECK(Handle.IsValid());
	CHECK(HostedResponse.Result->OwnsHandle(Handle));
	CHECK_FALSE(BareResponse.Result->OwnsHandle(Handle));
	CHECK(BareResponse.Result->ResolveHandle(Handle) == nullptr);

	bool bCancelled = true;
	AS_NAMESPACE_QUALIFIER asSCancellationToken Token;
	Token.Cancelled = &bCancelled;
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Cancelled = HostedSession.Analyze(Token);
	CHECK(static_cast<int32>(Cancelled.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Cancelled));
	CHECK_FALSE(Cancelled.Result.IsValid());

	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Raw =
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Raw.as"), TEXT("int F(){ return 1; }")}});
	Raw->Options.Dependencies.Add(Host.Get());
	AS_NAMESPACE_QUALIFIER asCToolingSession Rejected(Raw);
	CHECK(static_cast<int32>(Rejected.Analyze({}).Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::InvalidInput));
}

TEST_CASE("AngelscriptCore.Tooling.ToolingAnalysis.ForeignRangeOrReadableEdge", "[Tooling][ToolingAnalysis]")
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Inputs =
		AngelscriptNativeToolingTest::MakeInputs({{TEXT("Safe.as"), TEXT("int F(){ return 1; }")}});
	AS_NAMESPACE_QUALIFIER asCToolingSession Session(Inputs);
	Session.DebugPlantForeignRangeOnNextAnalyze();
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Unsafe = Session.Analyze({});
	CHECK(static_cast<int32>(Unsafe.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::AnalysisUnavailable));
	CHECK_FALSE(Unsafe.Result.IsValid());

	AS_NAMESPACE_QUALIFIER asCBuilder Builder(
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("Direct.as"), TEXT("int G(){ return 2; }")),
		Inputs->Options);
	REQUIRE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed));
	AS_NAMESPACE_QUALIFIER asCASTContext& Context = Builder.GetCompilationSession()->GetASTContext();
	AS_NAMESPACE_QUALIFIER asCASTNode* Target = nullptr;
	for (AS_NAMESPACE_QUALIFIER asCASTNode* Node : Context.GetNodes())
	{
		if (Node && Node->GetFamily() != AS_NAMESPACE_QUALIFIER asEASTNodeFamily::Type
			&& Node->GetSourceRange().IsOrdered())
		{
			Target = Node;
			break;
		}
	}
	REQUIRE(Target != nullptr);
	AS_NAMESPACE_QUALIFIER asCSourceRange Foreign = Target->GetSourceRange();
	Foreign.Begin.SnapshotID ^= 0x9F17ULL;
	Foreign.End.SnapshotID = Foreign.Begin.SnapshotID;
	Target->DebugForceSourceRange(Foreign);
	CHECK_FALSE(Context.FreezeForTooling());
	CHECK_FALSE(Context.IsFrozenForTooling());
	CHECK_FALSE(Context.IsSealed());

	AS_NAMESPACE_QUALIFIER asCToolingSession Recovery(
		AngelscriptNativeToolingTest::MakeInputs(
			{{TEXT("Partial.as"), TEXT("int F(){ return Missing; } int G(){ return 2; }")}}));
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Partial = Recovery.Analyze({});
	CHECK(static_cast<int32>(Partial.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Partial));
	REQUIRE(Partial.Result.IsValid());
	CHECK(Partial.Result->GetASTContext()->IsFrozenForTooling());
	CHECK_FALSE(Partial.Result->GetASTContext()->IsSealed());
}

TEST_CASE("AngelscriptCore.Tooling.ToolingAnalysis.TransitiveLeasesAndPartialFreezeControl", "[Tooling][ToolingAnalysis]")
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Types =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TSharedPtr<asCDefinitions, ESPMode::ThreadSafe> Inner =
		AngelscriptNativeToolingTest::MakeHostType(Types, TEXT("InnerValue"));
	REQUIRE(Inner.IsValid());
	TUniquePtr<asCDefinitions> OuterUnique = MakeUnique<asCDefinitions>();
	AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
	Descriptor.StableScope = TEXT("tooling-host");
	Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
	Descriptor.Name = TEXT("HostValue");
	AS_NAMESPACE_QUALIFIER asSStableKey Key;
	asCObjectType* Type = nullptr;
	REQUIRE(OuterUnique->SetIdentityContext(Types) == asEDefinitionResult::Succeeded);
	REQUIRE(
		Types->GetIdentityRegistry().InternNominalType(Descriptor, Key)
		== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	REQUIRE(OuterUnique->AddDependency(Inner.Get()) == asEDefinitionResult::Succeeded);
	REQUIRE(
		OuterUnique->CreateObjectType(Key, "HostValue", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Type)
		== asEDefinitionResult::Succeeded);
	REQUIRE(
		OuterUnique->SetTypeDeclarationFacts(*Type, AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class, 0)
		== asEDefinitionResult::Succeeded);
	REQUIRE(OuterUnique->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	REQUIRE(OuterUnique->Freeze() == asEDefinitionResult::Succeeded);
	REQUIRE(OuterUnique->ValidateFrozenDefinitions());
	TSharedPtr<asCDefinitions, ESPMode::ThreadSafe> Outer(OuterUnique.Release());

	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> MissingInner =
		AngelscriptNativeToolingTest::MakeInputs(
			{{TEXT("Use.as"), TEXT("int Use(HostValue@ Value){ return 1; }")}},
			Types,
			Outer);
	AS_NAMESPACE_QUALIFIER asCToolingSession Rejected(MissingInner);
	CHECK(static_cast<int32>(Rejected.Analyze({}).Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::InvalidInput));

	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> Retained =
		AngelscriptNativeToolingTest::MakeInputs(
			{{TEXT("Use.as"), TEXT("int Use(HostValue@ Value){ return 1; }")}},
			Types,
			Outer);
	Retained->OwnedDefinitions.Add(Inner);
	Retained->Options.Dependencies.Add(Inner.Get());
	TWeakPtr<asCDefinitions, ESPMode::ThreadSafe> WeakInner = Inner;
	TWeakPtr<asCDefinitions, ESPMode::ThreadSafe> WeakOuter = Outer;
	AS_NAMESPACE_QUALIFIER asCToolingSession Session(Retained);
	Inner.Reset();
	Outer.Reset();
	Retained = MakeShared<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe>();
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Response = Session.Analyze({});
	CHECK(static_cast<int32>(Response.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Success));
	REQUIRE(Response.Result.IsValid());
	CHECK(WeakInner.IsValid());
	CHECK(WeakOuter.IsValid());
	REQUIRE(Response.Result->GetInputs().OwnedDefinitions.Num() == 2);
	CHECK(Response.Result->GetInputs().OwnedDefinitions[0]->IsFrozen());
	CHECK(Response.Result->GetInputs().OwnedDefinitions[1]->IsFrozen());
	CHECK(Response.Result->GetSession()->Lookup(TEXT("Use")).Num() == 1);

	TSharedRef<AS_NAMESPACE_QUALIFIER asSAnalysisInputs, ESPMode::ThreadSafe> PartialInputs =
		AngelscriptNativeToolingTest::MakeInputs(
			{{TEXT("Partial.as"), TEXT("int F(){ return Missing; } int G(){ return 2; }")}});
	AS_NAMESPACE_QUALIFIER asCToolingSession PartialSession(PartialInputs);
	const AS_NAMESPACE_QUALIFIER asSAnalysisResponse Partial = PartialSession.Analyze({});
	CHECK(static_cast<int32>(Partial.Status)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEAnalysisStatus::Partial));
	REQUIRE(Partial.Result.IsValid());
	AS_NAMESPACE_QUALIFIER asCASTContext* Context = Partial.Result->GetASTContext();
	REQUIRE(Context != nullptr);
	CHECK(Context->IsFrozenForTooling());
	CHECK(Context->Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(int64(1),
		AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(
			Partial.Result->GetSession()->Lookup(TEXT("G"))[0])->GetSourceRange()) == nullptr);
	CHECK_FALSE(const_cast<AS_NAMESPACE_QUALIFIER asCCompilationSession*>(
		Partial.Result->GetSession())->VerifyAST());
}
