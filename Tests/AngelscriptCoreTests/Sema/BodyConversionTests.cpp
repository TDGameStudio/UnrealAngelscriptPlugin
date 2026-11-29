#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "frontend/AST/as_ast_visitor.h"

namespace BodyConversionTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;
			static TArray<const AS_NAMESPACE_QUALIFIER asCUserConversionExpr*> Conversions(const FSessionRun& Run)
		{
			TArray<const AS_NAMESPACE_QUALIFIER asCUserConversionExpr*> Result;
			AS_NAMESPACE_QUALIFIER asCASTVisitor::Walk(Run.Session->GetTranslationUnit(), [&](const AS_NAMESPACE_QUALIFIER asCASTNode& Node)
			{
				if (const auto* Conversion = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCUserConversionExpr>(&Node)) Result.Add(Conversion);
			});
			return Result;
		}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.ImplicitReturnSelectsTheActualDestinationOverload", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("Destinations.as"), TEXT("class Source { int opImplConv() const; float64 opImplConv() const; } int F(Source Value) { return Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const auto Uses = Conversions(Run);
		REQUIRE((Uses.Num()) == (1));
		CHECK(Uses[0]->GetMode() == AS_NAMESPACE_QUALIFIER asEUserConversionMode::Implicit);
		CHECK(Uses[0]->GetConversionFunction()->GetFunctionKind() == AS_NAMESPACE_QUALIFIER asEFunctionKind::Conversion);
		CHECK(Uses[0]->GetExpressionQualType() == Uses[0]->GetConversionFunction()->GetResolvedSignature()->GetReturnType());
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Uses[0]->GetExpressionType())->GetPrimitive()) == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32));
		auto* Source = Run.Record(TEXT("Source"));
		const auto Overloads = Source->Lookup(TEXT("opImplConv"));
		REQUIRE((Overloads.Num()) == (2));
		CHECK(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Overloads[0])->GetStableIdentity() != AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Overloads[1])->GetStableIdentity());
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.ExplicitPrimitiveConstructionPrefersExplicitConversion", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("ExplicitConversion.as"), TEXT("class Source { int opConv() const; int opImplConv() const; } int F(Source Value) { return int(Value); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const auto Uses = Conversions(Run);
		REQUIRE((Uses.Num()) == (1));
		CHECK((Uses[0]->GetConversionFunction()->GetName()) == (FString(TEXT("opConv"))));
		CHECK(Uses[0]->GetMode() == AS_NAMESPACE_QUALIFIER asEUserConversionMode::Explicit);
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.ExplicitOnlyConversionCannotLeakIntoImplicitReturn", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("ExplicitOnly.as"), TEXT("class Source { int opConv() const; } int F(Source Value) { return Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		REQUIRE((Conversions(Run).Num()) == (0));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.ConstReceiverFiltersMutableConversionAndMutableReceiverPrefersIt", "[Sema][BodiesConversions]")
{
		for (const bool ConstReceiver : {false, true})
		{
			FSessionRun Run({{TEXT("ConstConversion.as"), FString::Printf(TEXT("class Source { int opImplConv(); int opImplConv() const; } int F(%sSource Value) { return Value; }"), ConstReceiver ? TEXT("const ") : TEXT(""))}});
			CHECK(Run.ResolveDeclarations());
			CHECK(Run.Session->AnalyzeBodies(1));
			const auto Uses = Conversions(Run);
			REQUIRE((Uses.Num()) == (1));
			CHECK((Uses[0]->GetConversionFunction()->IsConstMethod()) == (ConstReceiver));
			const bool Verified = Run.Session->VerifyAST();
			{
				INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
				CHECK(Verified);
			}
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.ConstReceiverCannotCallOnlyMutableConversion", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("MutableOnly.as"), TEXT("class Source { int opImplConv(); } int F(const Source Value) { return Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.InheritedConversionRetainsItsRealBaseDeclaration", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("InheritedConversion.as"), TEXT("class Base { int opImplConv() const; } class Source : Base {} int F(Source Value) { return Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const auto Uses = Conversions(Run);
		REQUIRE((Uses.Num()) == (1));
		CHECK(Uses[0]->GetConversionFunction()->GetDeclContext()->GetOwnerDecl() == Run.Session->Lookup(TEXT("Base"))[0]);
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.EquallyViableUserConvertedCallOverloadsAreAmbiguous", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("AmbiguousConversions.as"), TEXT("class Source { int opImplConv() const; bool opImplConv() const; } void Use(int Value); void Use(bool Value); void F(Source Value) { Use(Value); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Session->SerializeStableBodyDiagnostics().Contains(TEXT("unresolved-call:Use")));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.ExactCallArgumentWinsOverUserConversion", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("ExactBeforeConversion.as"), TEXT("class Source { int opImplConv() const; } int Use(Source Value); bool Use(int Value); int F(Source Value) { return Use(Value); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		REQUIRE((Conversions(Run).Num()) == (0));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.UserConversionPrecedesASeparateBuiltinNumericConversion", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("NumericAfterConversion.as"), TEXT("class Source { int opImplConv() const; } float64 F(Source Value) { return Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const auto Uses = Conversions(Run);
		REQUIRE((Uses.Num()) == (1));
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Uses[0]->GetExpressionType())->GetPrimitive()) == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32));
		auto* Body = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
		auto* Numeric = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCImplicitCastExpr>(AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0])->GetValue());
		REQUIRE((Numeric) != nullptr);
		CHECK(Numeric->GetOperand() == Uses[0]);
		CHECK((AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCBuiltinType>(Numeric->GetExpressionType())->GetPrimitive()) == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float64));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		{
			INFO(TCHAR_TO_UTF8(*FString(Error)));
			CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(
			Run.Session->GetASTContext(), Run.Session->GetTranslationUnit(), Projection, Error));
		}
		TArray<uint8> Bytes;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Decoded.Equals(Projection));
		FString IdentityError;
		{
			INFO(TCHAR_TO_UTF8(*FString(IdentityError)));
			CHECK(Decoded.ValidateIdentities(
			Run.Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), IdentityError));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.ImplicitHandleCastKeepsActualTargetAndCannotRemoveConst", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("HandleConversion.as"), TEXT("class Target {} class Source { Target@ opImplCast() const; } Target@ F(Source@ Value) { return Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const auto Uses = Conversions(Run);
		REQUIRE((Uses.Num()) == (1));
		CHECK(Uses[0]->GetExpressionQualType().IsHandle());
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
		FSessionRun Denied({{TEXT("ConstHandleConversion.as"), TEXT("class Target {} class Source { Target@ opImplCast() const; } Target@ F(const Source@ Value) { return Value; }")}});
		CHECK(Denied.ResolveDeclarations());
		CHECK_FALSE(Denied.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.ExplicitHandleCastSelectsOpCastInsteadOfOpImplCast", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("ExplicitHandleConversion.as"), TEXT("class Target {} class Source { Target@ opCast() const; Target@ opImplCast() const; } Target@ F(Source@ Value) { return Cast<Target@>(Value); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const auto Uses = Conversions(Run);
		REQUIRE((Uses.Num()) == (1));
		CHECK((Uses[0]->GetConversionFunction()->GetName()) == (FString(TEXT("opCast"))));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.BoolConversionCreatesTypedConditionWithoutNumericTruthiness", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("BoolConversion.as"), TEXT("class Source { bool opImplConv() const; } int F(Source Value) { if (Value) return 1; while (Value) break; for (;Value;) break; do {} while(Value); return Value ? 2 : 3; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		REQUIRE((Conversions(Run).Num()) == (5));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		{
			INFO(TCHAR_TO_UTF8(*FString(Error)));
			CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(
			Run.Session->GetASTContext(), Run.Session->GetTranslationUnit(), Projection, Error));
		}
		TArray<uint8> Bytes;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Decoded.Equals(Projection));
		FString IdentityError;
		{
			INFO(TCHAR_TO_UTF8(*FString(IdentityError)));
			CHECK(Decoded.ValidateIdentities(
			Run.Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), IdentityError));
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.PrivateConversionCannotBypassAccessPolicy", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("PrivateConversion.as"), TEXT("class Source { private int opImplConv() const; } int F(Source Value) { return Value; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.LogicalOperatorsKeepActualBoolConversionOperands", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("LogicalConversions.as"), TEXT("class Source { bool opImplConv() const; } bool F(Source A, Source B) { return !A || (A && B); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		REQUIRE((Conversions(Run).Num()) == (3));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesConversions.UniqueUserConversionMaterializesForACallArgumentAndAssignment", "[Sema][BodiesConversions]")
{
		FSessionRun Run({{TEXT("ConversionConsumers.as"), TEXT("class Source { int opImplConv() const; } int Use(int Value); int F(Source Value) { int Result = Value; Result = Value; return Use(Value); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		REQUIRE((Conversions(Run).Num()) == (3));
		const bool Verified = Run.Session->VerifyAST();
		{
			INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
			CHECK(Verified);
		}
	}

}
