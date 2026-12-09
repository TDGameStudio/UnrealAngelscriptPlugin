#include "TestHarness.h"

#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_decl.h"
#include "frontend/AST/as_expr.h"
#include "frontend/AST/as_stmt.h"
#include "frontend/AST/as_type.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/Parser/as_parser.h"

namespace DelegateBindingTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	const AS_NAMESPACE_QUALIFIER asCFunctionDecl* FindIntAdd(const FSessionRun& Run)
	{
		for (AS_NAMESPACE_QUALIFIER asCDecl* Decl : Run.Session->Lookup(TEXT("Add")))
		{
			const auto* Function = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Decl);
			if (!Function || Function->GetParameters().Num() != 1) continue;
			const auto* Builtin = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Function->GetParameters()[0]->GetResolvedType());
			if (Builtin && Builtin->GetPrimitive() == AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32) return Function;
		}
		return nullptr;
	}

	const AS_NAMESPACE_QUALIFIER asCCallExpr* BindCall(const FSessionRun& Run)
	{
		const AS_NAMESPACE_QUALIFIER asCFunctionDecl* Test = Run.Function(TEXT("Test"));
		if (!Test) return nullptr;
		const auto* Body = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Test->GetBody());
		if (!Body || Body->GetStatements().IsEmpty()) return nullptr;
		return AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Body->GetStatements()[0]);
	}

	const AS_NAMESPACE_QUALIFIER asCFunctionDecl* SelectedBindTarget(const FSessionRun& Run)
	{
		const AS_NAMESPACE_QUALIFIER asCCallExpr* Call = BindCall(Run);
		if (!Call) return nullptr;
		const auto* Member = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCMemberExpr>(Call->GetCallee());
		return Member ? AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Member->GetMember()) : nullptr;
	}

	TArray<AS_NAMESPACE_QUALIFIER asSDiagnosticRecord> GetDiagnostics(FSessionRun& Run)
	{
		AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		TArray<AS_NAMESPACE_QUALIFIER asSDiagnosticRecord> Records;
		Records.Append(Consumer.GetRecords().GetData(), Consumer.GetRecords().Num());
		return Records;
	}
}

TEST_CASE("AngelscriptCore.Sema.DelegateBinding.OrdinaryMethodsDoNotCaptureBareDelegateTargets", "[Sema][DelegateBinding]")
{
	DelegateBindingTests::FSessionRun Run({{TEXT("OrdinaryMemberCalls.as"), TEXT(
		"class Item { int Add(int Value) { return Value; } int Bind(int Value) { return Value; } int Create(int Value) { return Value; } }\n"
		"int Run(Item@ Object, int Value) { return Object.Add(Value) + Object.Bind(Value) + Object.Create(Value); }\n")}});
	CHECK(Run.ResolveDeclarations());
	{
		INFO(TCHAR_TO_UTF8(*Run.Session->SerializeStableBodyDiagnostics()));
		CHECK(Run.Session->AnalyzeBodies(1));
	}
	{
		INFO(TCHAR_TO_UTF8(*Run.Session->GetVerificationError()));
		CHECK(Run.Session->VerifyAST());
	}
}

TEST_CASE("AngelscriptCore.Sema.DelegateBinding.BindIntOverload", "[Sema][DelegateBinding]")
{
	DelegateBindingTests::FSessionRun Run({{TEXT("BindInt.as"), TEXT(
		"DECLARE_DELEGATE_RetVal_OneParam(int, FAdd, int);\n"
		"int Add(bool Value);\n"
		"int Add(int Value);\n"
		"void Test(FAdd Handler) { Handler.Bind(Add); }\n")}});
	CHECK(Run.ResolveDeclarations());
	CHECK(Run.Session->AnalyzeBodies(1));
	const auto* Selected = DelegateBindingTests::SelectedBindTarget(Run);
	REQUIRE((Selected) != nullptr);
	CHECK(Selected == DelegateBindingTests::FindIntAdd(Run));
}

TEST_CASE("AngelscriptCore.Sema.DelegateBinding.RejectBoolOnly", "[Sema][DelegateBinding]")
{
	DelegateBindingTests::FSessionRun Run({{TEXT("RejectBool.as"), TEXT(
		"DECLARE_DELEGATE_RetVal_OneParam(int, FAdd, int);\n"
		"int Add(bool Value);\n"
		"void Test(FAdd Handler) { Handler.Bind(Add); }\n")}});
	CHECK(Run.ResolveDeclarations());
	CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("signature-mismatch")));
	CHECK((DelegateBindingTests::SelectedBindTarget(Run)) == nullptr);
}

TEST_CASE("AngelscriptCore.Sema.DelegateBinding.RejectRemovedKeywordBind", "[Sema][DelegateBinding]")
{
	DelegateBindingTests::FSessionRun Run({{TEXT("Keyword.as"), TEXT("delegate int FAdd(int);")}});
	CHECK(Run.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Run.Session->ResolveDeclarations(1));
	REQUIRE((Run.Session->Lookup(TEXT("FAdd")).Num()) == (0));
	bool bRemoved = false;
	for (const auto& Record : DelegateBindingTests::GetDiagnostics(Run))
	{
		if (Record.DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDeclarationDiagnostic::RemovedDelegateEventKeyword))
			bRemoved = true;
	}
	CHECK(bRemoved);
}

TEST_CASE("AngelscriptCore.Sema.DelegateBinding.DynamicNamedBind", "[Sema][DelegateBinding]")
{
	DelegateBindingTests::FSessionRun Run({{TEXT("DynamicBind.as"), TEXT(
		"DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int, FAdd, int, Value);\n"
		"int Add(int Value);\n"
		"void Test(FAdd Handler) { Handler.Bind(Add); }\n")}});
	CHECK(Run.ResolveDeclarations());
	CHECK(Run.Session->AnalyzeBodies(1));
	REQUIRE((DelegateBindingTests::SelectedBindTarget(Run)) != nullptr);
}

TEST_CASE("AngelscriptCore.Sema.DelegateBinding.BindDynamicUFunction", "[Sema][DelegateBinding]")
{
	DelegateBindingTests::FSessionRun Run({{TEXT("BindDynamic.as"), TEXT(
		"DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int, FAdd, int, Value);\n"
		"int Add(int Value);\n"
		"void Test(FAdd Handler) { Handler.BindDynamic(Add); }\n")}});
	CHECK(Run.ResolveDeclarations());
	CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("bind-requires-ufunction")));
}

TEST_CASE("AngelscriptCore.Sema.DelegateBinding.RejectMismatchedBindingsTable", "[Sema][DelegateBinding]")
{
	struct FBadBindingCase
	{
		const TCHAR* Name;
		const TCHAR* Source;
		const TCHAR* ExpectedDiagnostic;
	};

	static const FBadBindingCase Cases[] =
	{
		{
			TEXT("ReturnTypeMismatchVoidVsInt.as"),
			TEXT(
				"DECLARE_DELEGATE_RetVal_OneParam(int, FRetInt, int);\n"
				"void Target(int Value) {}\n"
				"void Test(FRetInt Handler) { Handler.Bind(Target); }\n"),
			TEXT("signature-mismatch"),
		},
		{
			TEXT("ReturnTypeMismatchFloatVsInt.as"),
			TEXT(
				"DECLARE_DELEGATE_RetVal_OneParam(int, FRetInt, int);\n"
				"float Target(int Value) { return 1.0f; }\n"
				"void Test(FRetInt Handler) { Handler.Bind(Target); }\n"),
			TEXT("signature-mismatch"),
		},
		{
			TEXT("ParamCountMismatchTooMany.as"),
			TEXT(
				"DECLARE_DELEGATE_OneParam(FOne, int);\n"
				"void Target(int A, int B) {}\n"
				"void Test(FOne Handler) { Handler.Bind(Target); }\n"),
			TEXT("signature-mismatch"),
		},
		{
			TEXT("ParamCountMismatchTooFew.as"),
			TEXT(
				"DECLARE_DELEGATE_TwoParams(FTwo, int, int);\n"
				"void Target(int A) {}\n"
				"void Test(FTwo Handler) { Handler.Bind(Target); }\n"),
			TEXT("signature-mismatch"),
		},
		{
			TEXT("MulticastReturnMismatch.as"),
			TEXT(
				"DECLARE_MULTICAST_DELEGATE_OneParam(FStep, int);\n"
				"int Target(int Value) { return Value; }\n"
				"void Test(FStep Handler) { Handler.Add(Target); }\n"),
			TEXT("signature-mismatch"),
		},
		{
			TEXT("MulticastArityMismatch.as"),
			TEXT(
				"DECLARE_MULTICAST_DELEGATE_OneParam(FStep, int);\n"
				"void Target(int A, int B) {}\n"
				"void Test(FStep Handler) { Handler.Add(Target); }\n"),
			TEXT("signature-mismatch"),
		},
		{
			TEXT("NonConstMethodOnConstReceiver.as"),
			TEXT(
				"DECLARE_DELEGATE_OneParam(FStep, int);\n"
				"class FTarget { void Mutate(int Value) {} }\n"
				"void Test(FStep Handler, const FTarget& Target) { Handler.Bind(Target, FTarget::Mutate); }\n"),
			TEXT("signature-mismatch"),
		},
		{
			TEXT("PayloadCountMismatch.as"),
			TEXT(
				"DECLARE_DELEGATE_OneParam(FOne, int);\n"
				"void Target(int Value, int Extra) {}\n"
				"void Test(FOne Handler) { Handler.Bind(Target, 1, 2); }\n"),
			TEXT("signature-mismatch"),
		},
		{
			TEXT("PayloadTypeMismatch.as"),
			TEXT(
				"DECLARE_DELEGATE_OneParam(FOne, int);\n"
				"void Target(int Value, int Extra) {}\n"
				"void Test(FOne Handler) { Handler.Bind(Target, true); }\n"),
			TEXT("signature-mismatch"),
		},
		{
			TEXT("EscapingStackRefPayload.as"),
			TEXT(
				"DECLARE_DELEGATE_OneParam(FOne, int);\n"
				"void Target(int Value, int& Extra) { Extra += Value; }\n"
				"void Test(FOne Handler) { int Local = 3; Handler.Bind(Target, Local); }\n"),
			TEXT("escaping-stack-ref-payload"),
		},
	};

	for (const FBadBindingCase& Case : Cases)
	{
		CAPTURE(TCHAR_TO_UTF8(Case.Name));
		DelegateBindingTests::FSessionRun Run({{Case.Name, Case.Source}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		const FString BodyDiagnostics = Run.Session->SerializeStableBodyDiagnostics();
		INFO(TCHAR_TO_UTF8(*BodyDiagnostics));
		CHECK(BodyDiagnostics.Contains(Case.ExpectedDiagnostic));
	}
}
