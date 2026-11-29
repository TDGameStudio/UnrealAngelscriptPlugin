#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"

namespace DeclarationLanguageTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	TEST_CASE("AngelscriptCore.Sema.DeclarationsExpandedLanguage.EnumInitializersRemainDeferredUntilResolution", "[Sema][DeclarationsExpandedLanguage]")
{
		FSessionRun Run({{TEXT("EnumSource.as"), TEXT("enum Flags { A = 1 << 2, B }")}});
		CHECK(Run.Session->CloseDeclarationBarrier());
		auto* Enum = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCRecordDecl>(Run.Session->GetTranslationUnit()->GetDecls()[0]);
		auto* First = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCEnumConstantDecl>(Enum->GetDecls()[0]);
		auto* Second = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCEnumConstantDecl>(Enum->GetDecls()[1]);
		CHECK(First->HasExplicitValue());
		CHECK(First->HasDeferredInitializer());
		CHECK_FALSE(First->HasResolvedValue());
		CHECK((First->GetInitializer()) == nullptr);
		CHECK_FALSE(Second->HasResolvedValue());
		CHECK_FALSE(Second->HasDeferredInitializer());
		CHECK((First->GetDeferredInitializerRange().Length()) == (asUINT(6)));
	}

	TEST_CASE("AngelscriptCore.Sema.DeclarationsExpandedLanguage.EnumArithmeticReferencesAndImplicitSequenceUseTypedExpressions", "[Sema][DeclarationsExpandedLanguage]")
{
		FSessionRun Run({{TEXT("EnumValues.as"), TEXT("enum Flags { A = 1 << 2, B = A | 3, C = B + 1, D }")}});
		CHECK(Run.ResolveDeclarations());
		auto* Enum = Run.Record(TEXT("Flags"));
		const int64 Expected[] = {4, 7, 8, 9};
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Expected); ++Index)
		{
			auto* Constant = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCEnumConstantDecl>(Enum->GetDecls()[Index]);
			CHECK(Constant->HasResolvedValue());
			CHECK((Constant->GetValue()) == (Expected[Index]));
			if (Index < 3) REQUIRE((AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(Constant->GetInitializer())) != nullptr);
		}
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.DeclarationsExpandedLanguage.EnumOverflowAndInvalidExpressionPreventResolution", "[Sema][DeclarationsExpandedLanguage]")
{
		for (const TCHAR* Expression : {TEXT("2147483647 + 1"), TEXT("1 / 0"), TEXT("Unknown + 1")})
		{
			FSessionRun Run({{TEXT("EnumInvalid.as"), FString::Printf(TEXT("enum Value { Bad = %s }"), Expression)}});
			CHECK(Run.Session->CloseDeclarationBarrier());
			CHECK_FALSE(Run.Session->ResolveDeclarations(1));
			CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.DeclarationsExpandedLanguage.ScopedEnumReferenceRetainsNominalTypeBeforeIntegralConversion", "[Sema][DeclarationsExpandedLanguage]")
{
		FSessionRun Run({{TEXT("EnumReference.as"), TEXT("enum Flags { Enabled = 4 } int F() { return Flags::Enabled + 1; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		auto* Return = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0]);
		auto* Binary = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(Return->GetValue());
		auto* Conversion = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCImplicitCastExpr>(Binary->GetLeft());
		REQUIRE((Conversion) != nullptr);
		auto* Reference = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Conversion->GetOperand());
		REQUIRE((Reference) != nullptr);
		CHECK((Reference->GetExpressionType()->GetKind()) == (AS_NAMESPACE_QUALIFIER asETypeKind::Nominal));
		CHECK((Reference->GetDecl()->GetKind()) == (AS_NAMESPACE_QUALIFIER asEDeclKind::EnumConstant));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.DeclarationsExpandedLanguage.RemovedPropertySyntaxDoesNotPublishFunctionsOrEatLaterDeclarations", "[Sema][DeclarationsExpandedLanguage]")
{
		for (const TCHAR* Removed : {TEXT("int Bad() property { return 1; }"), TEXT("int Bad { get { return 1; } }")})
		{
			FSessionRun Run({{TEXT("RemovedProperty.as"), FString::Printf(TEXT("class Item { %s int Later() { return 2; } }"), Removed)}});
			CHECK(Run.Session->CloseDeclarationBarrier());
			CHECK_FALSE(Run.Session->ResolveDeclarations(1));
			auto* Record = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCRecordDecl>(Run.Session->GetTranslationUnit()->GetDecls()[0]);
			REQUIRE((Record->Lookup(TEXT("Bad")).Num()) == (0));
			REQUIRE((Record->Lookup(TEXT("Later")).Num()) == (1));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.DeclarationsExpandedLanguage.MaintainedMethodSuffixesRemainTypedDefinitionFacts", "[Sema][DeclarationsExpandedLanguage]")
{
		struct FSuffix { const TCHAR* Source; AS_NAMESPACE_QUALIFIER asEFunctionModifiers Flag; };
		const FSuffix Cases[] = {
			{TEXT("accept_temporary_this"), AS_NAMESPACE_QUALIFIER asEFunctionModifiers::AcceptTemporary},
			{TEXT("external_implicit_this"), AS_NAMESPACE_QUALIFIER asEFunctionModifiers::ExternalImplicitThis},
			{TEXT("no_discard"), AS_NAMESPACE_QUALIFIER asEFunctionModifiers::NoDiscard},
			{TEXT("allow_discard"), AS_NAMESPACE_QUALIFIER asEFunctionModifiers::AllowDiscard},
			{TEXT("__generated"), AS_NAMESPACE_QUALIFIER asEFunctionModifiers::Generated},
			{TEXT("deprecated"), AS_NAMESPACE_QUALIFIER asEFunctionModifiers::Deprecated},
			{TEXT("defaults"), AS_NAMESPACE_QUALIFIER asEFunctionModifiers::Defaults},
			{TEXT("unsafe_during_construction"), AS_NAMESPACE_QUALIFIER asEFunctionModifiers::UnsafeDuringConstruction},
		};
		for (const auto& Case : Cases)
		{
			FSessionRun Run({{TEXT("Suffix.as"), FString::Printf(TEXT("class Item { int Read() %s { return 1; } }"), Case.Source)}});
			CHECK(Run.ResolveDeclarations());
			auto* Record = Run.Record(TEXT("Item"));
			auto* Method = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Record->Lookup(TEXT("Read"))[0]);
			CHECK((static_cast<uint16>(Method->GetModifiers()) & static_cast<uint16>(Case.Flag)) != 0);
			CHECK(Run.Session->AnalyzeBodies(1));
			CHECK(Run.Session->VerifyAST());
		}
	}

}
