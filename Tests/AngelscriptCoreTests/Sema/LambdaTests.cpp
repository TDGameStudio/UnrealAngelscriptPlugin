#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_type_context.h"
#include "Misc/ScopeExit.h"

namespace AngelscriptCoreSemaLambdaTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	static bool HasAnonymousDiagnostic(const FSessionRun& Run)
	{
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		for (const auto& Record : Consumer.GetRecords())
			if (Record.DiagnosticID == 3008 && Record.Severity == asEDiagnosticSeverity::Error
				&& Record.Arguments.Num() == 1 && Record.Arguments[0].TextValue == TEXT("AnonymousFunction")
				&& Record.PrimaryRange.IsOrdered()) return true;
		return false;
	}

	template<class T>
	static constexpr bool HasOriginFactory = requires(T& Image, asCScriptFunction& Function)
	{
		Image.SetLambdaOrigin(Function, Function, asUINT(0));
	};

	template<class T>
	static void SupplyRetiredOrigin(T& Identity, const asSStableKey& Parent)
	{
		// Allows this negative test to run before and after deleting the old fields.
		if constexpr (requires { Identity.EnclosingFunction; Identity.LambdaOrdinal; })
		{
			Identity.EnclosingFunction = Parent;
			Identity.LambdaOrdinal = 0;
		}
	}

TEST_CASE("AngelscriptCore.Sema.Lambda.ImmediateAnonymousFunctionCannotPublish", "[Sema][Lambda]")
{
	FSessionRun Run({{TEXT("Immediate.as"), TEXT("int F(){return function(int V){return V+1;}(41);}")}});
	CHECK(Run.ResolveDeclarations());
	const bool Analyzed = Run.Session->AnalyzeBodies(1);
	CHECK(HasAnonymousDiagnostic(Run));
	CHECK_FALSE(Analyzed);
	CHECK_FALSE(Run.Session->IsPublishable());
}

TEST_CASE("AngelscriptCore.Sema.Lambda.StoredAnonymousFunctionCannotPublish", "[Sema][Lambda]")
{
	FSessionRun Run({{TEXT("Stored.as"), TEXT("DECLARE_DELEGATE_RetVal(int, Read); int F(){Read Op=function(){return 42;}; return Op();}")}});
	CHECK(Run.ResolveDeclarations());
	const bool Analyzed = Run.Session->AnalyzeBodies(1);
	CHECK(HasAnonymousDiagnostic(Run));
	CHECK_FALSE(Analyzed);
	CHECK_FALSE(Run.Session->IsPublishable());
}

TEST_CASE("AngelscriptCore.Sema.Lambda.EmptyValueAndReferenceCaptureListsHaveExplicitRejection", "[Sema][Lambda]")
{
	for (const TCHAR* Expression : {TEXT("[](){return 42;}()"), TEXT("[Value](){return Value;}()"),
		TEXT("[&Value](){return Value;}()"), TEXT("function[Value](){return Value;}()")})
	{
		FSessionRun Run({{TEXT("Captures.as"), FString::Printf(TEXT("int F(){int Value=42; return %s;}"), Expression)}});
		CHECK(Run.ResolveDeclarations());
		const bool Analyzed = Run.Session->AnalyzeBodies(1);
		{
			INFO(TCHAR_TO_UTF8(*FString(Expression)));
			CHECK(HasAnonymousDiagnostic(Run));
		}
		CHECK_FALSE(Analyzed);
		CHECK_FALSE(Run.Session->IsPublishable());
	}
}

TEST_CASE("AngelscriptCore.Sema.Lambda.DefaultAndNestedAnonymousFunctionsCannotEscapeTheBoundary", "[Sema][Lambda]")
{
	for (const TCHAR* Source : {
		TEXT("DECLARE_DELEGATE_RetVal(int, Read); int F(Read Value=function(){return 42;}){return Value();}"),
		TEXT("int F(){return function(){return function(){return 42;}();}();}")})
	{
		FSessionRun Run({{TEXT("Nested.as"), Source}});
		CHECK(Run.Session->CloseDeclarationBarrier());
		if (Run.Session->ResolveDeclarations(1)) Run.Session->AnalyzeBodies(1);
		{
			INFO(TCHAR_TO_UTF8(*FString(Source)));
			CHECK(HasAnonymousDiagnostic(Run));
		}
		CHECK_FALSE(Run.Session->IsPublishable());
	}
}

TEST_CASE("AngelscriptCore.Sema.Lambda.PreviousASTFormatIsRejectedEvenForANamedFunction", "[Sema][Lambda]")
{
	FSessionRun Run({{TEXT("Named.as"), TEXT("int AddOne(int Value){return Value+1;}")}});
	CHECK(Run.ResolveDeclarations());
	CHECK(Run.Session->AnalyzeBodies(1));
	CHECK(Run.Session->VerifyAST());
	asCASTProjection Projection;
	FString Error;
	{
		INFO(TCHAR_TO_UTF8(*FString(Error)));
		CHECK(asCASTProjection::Build(Run.Session->GetASTContext(), Run.Session->GetTranslationUnit(), Projection, Error));
	}
	TArray<uint8> Bytes;
	CHECK((asCASTCodec::Encode(Projection, Bytes)) == (asEASTCodecStatus::Succeeded));
	CHECK(Bytes.Num() > 6);
	Bytes[4] = 8; Bytes[5] = 0; // Last format capable of representing anonymous-function products.
	asCASTProjection Decoded;
	CHECK((asCASTCodec::Decode(Bytes, Decoded)) == (asEASTCodecStatus::IncompatibleVersion));
	REQUIRE((Decoded.GetRecords().Num()) == (0));
}

TEST_CASE("AngelscriptCore.Sema.Lambda.RetiredStatementOrdinalCannotDecodeAsASupportedNode", "[Sema][Lambda]")
{
	FSessionRun Run({{TEXT("Named.as"), TEXT("int F(){return 42;}")}});
	CHECK(Run.ResolveDeclarations());
	CHECK(Run.Session->AnalyzeBodies(1));
	CHECK(Run.Session->VerifyAST());
	asCASTProjection Projection;
	FString Error;
	{
		INFO(TCHAR_TO_UTF8(*FString(Error)));
		CHECK(asCASTProjection::Build(Run.Session->GetASTContext(), Run.Session->GetTranslationUnit(), Projection, Error));
	}
	TArray<uint8> Bytes;
	CHECK((asCASTCodec::Encode(Projection, Bytes)) == (asEASTCodecStatus::Succeeded));
	CHECK(Bytes.Num() > 13);
	Bytes[10] = 1; Bytes[11] = 119; Bytes[12] = 0; // Retired LambdaExpr wire ordinal.
	asCASTProjection Decoded;
	CHECK((asEASTCodecStatus::Succeeded) != (asCASTCodec::Decode(Bytes, Decoded)));
	REQUIRE((Decoded.GetRecords().Num()) == (0));
}

TEST_CASE("AngelscriptCore.Sema.Lambda.RetiredFunctionIdentityCannotBeInterned", "[Sema][Lambda]")
{
	asCTypeContext Types;
	asSStableKey Int, Parent, Rejected;
	CHECK((Types.InternPrimitiveTypeUse(asEPrimitiveType::Int32, Int)) == (asETypeIdentityStatus::Succeeded));
	asSFunctionIdentityDescriptor Identity;
	Identity.StableScope = TEXT("removed-origin");
	Identity.Kind = asEFunctionIdentityKind::Global;
	Identity.Name = TEXT("Named");
	Identity.ReturnType = Int;
	CHECK((Types.GetIdentityRegistry().InternFunction(Identity, Parent)) == (asETypeIdentityStatus::Succeeded));
	Identity.Kind = static_cast<asEFunctionIdentityKind>(7); // Reserved old anonymous origin.
	Identity.Name.Reset();
	SupplyRetiredOrigin(Identity, Parent);
	CHECK((Types.GetIdentityRegistry().InternFunction(Identity, Rejected)) == (asETypeIdentityStatus::InvalidDescriptor));
	CHECK(Rejected.IsZero());
}

TEST_CASE("AngelscriptCore.Sema.Lambda.DefinitionSetExposesNoAnonymousOriginFactory", "[Sema][Lambda]")
{
	CHECK_FALSE(HasOriginFactory<asCDefinitions>);
}

TEST_CASE("AngelscriptCore.Sema.Lambda.NamedFunctionRoundtripAndExecutionPreserveFortyTwo", "[Sema][Lambda]")
{
	FSourceExecutionInput Input(TEXT("int AddOne(int V){return V+1;} int Good(){return AddOne(41);}"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{
		INFO(TCHAR_TO_UTF8(*FString(DescribeBuilderFailure(Builder))));
		CHECK(Builder.RunThrough());
	}
	auto* Session = Builder.GetCompilationSession();
	asCASTProjection Projection, Decoded;
	FString Error;
	{
		INFO(TCHAR_TO_UTF8(*FString(Error)));
		CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error));
	}
	TArray<uint8> Bytes;
	CHECK((asCASTCodec::Encode(Projection, Bytes)) == (asEASTCodecStatus::Succeeded));
	CHECK((asCASTCodec::Decode(Bytes, Decoded)) == (asEASTCodecStatus::Succeeded));
	CHECK(Projection.Equals(Decoded));
	asCScriptFunction* Good = FindSourceFunction(Builder, "Good");
	auto Emitted = EmitFromSession(Builder);
	CHECK((Emitted.Status) == (asEByteCodeImageStatus::Succeeded));
	FNativeEngineOwner Engine;
	CHECK((RegisterCompiledDefinitions(*Engine.Ptr, Builder)) == (asERegistrationResult::Succeeded));
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK((asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
	ON_SCOPE_EXIT { Snapshot->Release(); };
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	ON_SCOPE_EXIT { Context->Release(); };
	CHECK((Context->Prepare(Good)) == (0));
	CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
	CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
}
}
