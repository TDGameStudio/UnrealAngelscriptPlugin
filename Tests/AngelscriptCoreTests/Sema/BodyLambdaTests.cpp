#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_ast_visitor.h"

namespace BodyLambdaTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;
	TEST_CASE("AngelscriptCore.Sema.BodiesLambdas.ImmediateAnonymousInvocationIsRejected", "[Sema][BodiesLambdas]")
{
		FSessionRun Run({{TEXT("Lambda.as"), TEXT("int F() { return function(int Value) { return Value + 1; }(41); }")}});
		Run.ResolveDeclarations();
		CHECK_FALSE(Run.Session->AnalyzeBodies(2));
		CHECK_FALSE(Run.Session->VerifyAST());
		CHECK_FALSE(Run.Session->IsPublishable());
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		bool Found = false;
		for (const auto& Record : Consumer.GetRecords())
			Found |= Record.DiagnosticID == 3008 && Record.Arguments.Num() == 1
				&& Record.Arguments[0].TextValue == TEXT("AnonymousFunction");
		CHECK(Found);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLambdas.ContextualDelegateDoesNotAdmitAnonymousFunction", "[Sema][BodiesLambdas]")
{
		FSessionRun Run({{TEXT("Contextual.as"), TEXT("DECLARE_DELEGATE_RetVal_OneParam(int, Transform, int); int F() { Transform Op = function(Value) { return Value + 1; }; return Op(41); }")}});
		Run.ResolveDeclarations();
		CHECK_FALSE(Run.Session->AnalyzeBodies(2));
		CHECK_FALSE(Run.Session->VerifyAST());
		CHECK_FALSE(Run.Session->IsPublishable());
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		bool Found = false;
		for (const auto& Record : Consumer.GetRecords())
			Found |= Record.DiagnosticID == 3008 && Record.Arguments.Num() == 1
				&& Record.Arguments[0].TextValue == TEXT("AnonymousFunction");
		CHECK(Found);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLambdas.ImmediateOuterCaptureIsRejected", "[Sema][BodiesLambdas]")
{
		FSessionRun Run({{TEXT("Capture.as"), TEXT("int F() { int Base = 40; return function(int Value) { return Base + Value; }(2); }")}});
		Run.ResolveDeclarations();
		CHECK_FALSE(Run.Session->AnalyzeBodies(2));
		CHECK_FALSE(Run.Session->VerifyAST());
		CHECK_FALSE(Run.Session->IsPublishable());
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		bool Found = false;
		for (const auto& Record : Consumer.GetRecords())
			Found |= Record.DiagnosticID == 3008 && Record.Arguments.Num() == 1
				&& Record.Arguments[0].TextValue == TEXT("AnonymousFunction");
		CHECK(Found);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLambdas.StoredCapturedAnonymousFunctionIsRejected", "[Sema][BodiesLambdas]")
{
		FSessionRun Run({{TEXT("Escaping.as"), TEXT("DECLARE_DELEGATE_RetVal(int, Read); int F() { int Value = 42; Read Op = function() { return Value; }; return Op(); }")}});
		Run.ResolveDeclarations();
		CHECK_FALSE(Run.Session->AnalyzeBodies(2));
		CHECK_FALSE(Run.Session->VerifyAST());
		CHECK_FALSE(Run.Session->IsPublishable());
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		bool Found = false;
		for (const auto& Record : Consumer.GetRecords())
			Found |= Record.DiagnosticID == 3008 && Record.Arguments.Num() == 1
				&& Record.Arguments[0].TextValue == TEXT("AnonymousFunction");
		CHECK(Found);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLambdas.AnonymousReturnInferenceIsRemoved", "[Sema][BodiesLambdas]")
{
		FSessionRun Run({{TEXT("ReturnMismatch.as"), TEXT("int F() { return function(bool Pick) { if (Pick) return 1; return true; }(true); }")}});
		Run.ResolveDeclarations();
		CHECK_FALSE(Run.Session->AnalyzeBodies(2));
		CHECK_FALSE(Run.Session->VerifyAST());
		CHECK_FALSE(Run.Session->IsPublishable());
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		bool Found = false;
		for (const auto& Record : Consumer.GetRecords())
			Found |= Record.DiagnosticID == 3008 && Record.Arguments.Num() == 1
				&& Record.Arguments[0].TextValue == TEXT("AnonymousFunction");
		CHECK(Found);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLambdas.MultipleAnonymousOriginsAreRejected", "[Sema][BodiesLambdas]")
{
		FSessionRun Run({{TEXT("Origins.as"), TEXT("int F() { int A = function() { return 1; }(); int B = function() { return 2; }(); return A + B; }")}});
		Run.ResolveDeclarations();
		CHECK_FALSE(Run.Session->AnalyzeBodies(2));
		CHECK_FALSE(Run.Session->VerifyAST());
		CHECK_FALSE(Run.Session->IsPublishable());
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		bool Found = false;
		for (const auto& Record : Consumer.GetRecords())
			Found |= Record.DiagnosticID == 3008 && Record.Arguments.Num() == 1
				&& Record.Arguments[0].TextValue == TEXT("AnonymousFunction");
		CHECK(Found);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLambdas.DefaultAndNestedAnonymousOriginsAreRejected", "[Sema][BodiesLambdas]")
{
		const FString Script = TEXT("DECLARE_DELEGATE_RetVal(int, Read); int F(Read First = function() { return 1; }, Read Second = function() { return 2; }) { return function() { return function() { return 3; }(); }(); }");
		FSessionRun Run({{TEXT("NestedOrigins.as"), Script}});
		Run.ResolveDeclarations();
		CHECK_FALSE(Run.Session->AnalyzeBodies(2));
		CHECK_FALSE(Run.Session->VerifyAST());
		CHECK_FALSE(Run.Session->IsPublishable());
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		bool Found = false;
		for (const auto& Record : Consumer.GetRecords())
			Found |= Record.DiagnosticID == 3008 && Record.Arguments.Num() == 1
				&& Record.Arguments[0].TextValue == TEXT("AnonymousFunction");
		CHECK(Found);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLambdas.TypedAnonymousFunctionIsRejected", "[Sema][BodiesLambdas]")
{
		FSessionRun Run({{TEXT("SignatureMismatch.as"), TEXT("DECLARE_DELEGATE_RetVal_OneParam(int, Read, int); void F() { Read Op = function(bool Value) { return 1; }; }")}});
		Run.ResolveDeclarations();
		CHECK_FALSE(Run.Session->AnalyzeBodies(2));
		CHECK_FALSE(Run.Session->VerifyAST());
		CHECK_FALSE(Run.Session->IsPublishable());
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		bool Found = false;
		for (const auto& Record : Consumer.GetRecords())
			Found |= Record.DiagnosticID == 3008 && Record.Arguments.Num() == 1
				&& Record.Arguments[0].TextValue == TEXT("AnonymousFunction");
		CHECK(Found);
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesLambdas.MethodAnonymousThisCaptureIsRejected", "[Sema][BodiesLambdas]")
{
		FSessionRun Run({{TEXT("ScopedLambda.as"), TEXT("namespace Example { class Item { int Value; int Read() { return function() { return this.Value; }(); } } }")}});
		Run.ResolveDeclarations();
		CHECK_FALSE(Run.Session->AnalyzeBodies(2));
		CHECK_FALSE(Run.Session->VerifyAST());
		CHECK_FALSE(Run.Session->IsPublishable());
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		bool Found = false;
		for (const auto& Record : Consumer.GetRecords())
			Found |= Record.DiagnosticID == 3008 && Record.Arguments.Num() == 1
				&& Record.Arguments[0].TextValue == TEXT("AnonymousFunction");
		CHECK(Found);
	}

}
