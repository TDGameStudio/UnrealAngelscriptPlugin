#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "frontend/AST/as_ast_context.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_ast_verifier.h"

#include "Async/Async.h"


namespace TypedASTContextTests
{
	static AS_NAMESPACE_QUALIFIER asCSourceManager Snapshot()
	{
		const uint8 Bytes[] = {'c', 'l', 'a', 's', 's', ' ', 'A'};
		return AngelscriptNativeEngineTest::MakeSourceManagerFromBytes(TEXT("A.as"), MakeArrayView(Bytes));
	}

	static AS_NAMESPACE_QUALIFIER asCSourceRange Range(const AS_NAMESPACE_QUALIFIER asCSourceManager& Sources, asUINT Begin, asUINT End)
	{
		return Sources.MakeRange(AS_NAMESPACE_QUALIFIER asCSourceFileID(1), Begin, End);
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.ContextOwnsStableNodeAddresses", "[AST][ASTContext]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* First = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(7, Range(Source, 0, 1));
		for (int32 Index = 0; Index < 128; ++Index)
			Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(Index, Range(Source, 1, 2));
		CHECK(Context.Owns(First));
		CHECK(First->GetValue() == static_cast<int64>(7));
		CHECK(Context.GetNodeCount() == 129);
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.CanonicalBuiltinTypesAreUniquedPerContext", "[AST][ASTContext]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* First = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		auto* Second = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		auto* Other = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Bool);
		CHECK(First == Second);
		CHECK_FALSE(First == Other);
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.CanonicalNominalGenericAndCallableTypesAreUniquedPerContext", "[AST][ASTContext]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
		auto* Int = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asCQualType IntUse;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
			Int, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, IntUse));

		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor NominalDescriptor;
		NominalDescriptor.StableScope = TEXT("ast-context");
		NominalDescriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		NominalDescriptor.Name = TEXT("Box");
		NominalDescriptor.GenericArity = 1;
		AS_NAMESPACE_QUALIFIER asSStableKey DeclarationKey;
		CHECK(Registry.InternNominalType(NominalDescriptor, DeclarationKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor TemplateDescriptor;
		TemplateDescriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;
		TemplateDescriptor.Declaration = DeclarationKey;
		AS_NAMESPACE_QUALIFIER asSStableKey TemplateKey;
		CHECK(Registry.InternTypeUse(TemplateDescriptor, TemplateKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* TemplateA = Context.GetNominalType(DeclarationKey, TemplateKey);
		auto* TemplateB = Context.GetNominalType(DeclarationKey, TemplateKey);
		CHECK(TemplateA == TemplateB);

		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor GenericDescriptor = TemplateDescriptor;
		GenericDescriptor.Arguments = {Int->GetStableIdentity()};
		AS_NAMESPACE_QUALIFIER asSStableKey GenericKey;
		CHECK(Registry.InternTypeUse(GenericDescriptor, GenericKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* GenericA = Context.GetGenericType(
			TemplateA, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{IntUse}, GenericKey);
		auto* GenericB = Context.GetGenericType(
			TemplateA, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{IntUse}, GenericKey);
		CHECK(GenericA == GenericB);

		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor FunctionDescriptor;
		FunctionDescriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable;
		FunctionDescriptor.ReturnType = Int->GetStableIdentity();
		FunctionDescriptor.Parameters = {{Int->GetStableIdentity(), AS_NAMESPACE_QUALIFIER asEParameterPassingMode::In}};
		AS_NAMESPACE_QUALIFIER asSStableKey FunctionKey;
		CHECK(Registry.InternTypeUse(FunctionDescriptor, FunctionKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* FunctionA = Context.GetFunctionType(
			IntUse, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{IntUse}, FunctionKey,
			TArray<AS_NAMESPACE_QUALIFIER asEParameterPassingMode>{AS_NAMESPACE_QUALIFIER asEParameterPassingMode::In});
		auto* FunctionB = Context.GetFunctionType(
			IntUse, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{IntUse}, FunctionKey,
			TArray<AS_NAMESPACE_QUALIFIER asEParameterPassingMode>{AS_NAMESPACE_QUALIFIER asEParameterPassingMode::In});
		CHECK(FunctionA == FunctionB);

		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor OtherDescriptor = NominalDescriptor;
		OtherDescriptor.Name = TEXT("Other");
		AS_NAMESPACE_QUALIFIER asSStableKey OtherDeclaration;
		CHECK(Registry.InternNominalType(OtherDescriptor, OtherDeclaration) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Context.GetNominalType(OtherDeclaration, TemplateKey) == nullptr);
		CHECK(Context.GetGenericType(
			TemplateA, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{}, GenericKey) == nullptr);
		CHECK(Context.GetFunctionType(
			IntUse, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{IntUse}, FunctionKey) == nullptr);
		CHECK(Context.GetNodeCount() == 4);
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.HandlesAreOwnerChecked", "[AST][ASTContext]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext First(Source);
		AS_NAMESPACE_QUALIFIER asCASTContext Second(Source);
		auto* FirstNode = First.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(1, Range(Source, 0, 1));
		auto* SecondNode = Second.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(2, Range(Source, 0, 1));
		const AS_NAMESPACE_QUALIFIER asCASTNodeHandle FirstHandle = First.GetHandle(FirstNode);
		const AS_NAMESPACE_QUALIFIER asCASTNodeHandle SecondHandle = Second.GetHandle(SecondNode);
		CHECK(SecondHandle.LocalID == FirstHandle.LocalID);
		CHECK_FALSE(FirstHandle.OwnerID == SecondHandle.OwnerID);
		CHECK(First.Resolve(FirstHandle) == FirstNode);
		CHECK(Second.Resolve(FirstHandle) == nullptr);
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.CastsAreNullAwareAndFamilyChecked", "[AST][ASTContext]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Literal = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(1, Range(Source, 0, 1));
		CHECK(AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCExpr>(Literal) == Literal);
		CHECK(AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDecl>(Literal) == nullptr);
		CHECK(AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCExpr>(static_cast<AS_NAMESPACE_QUALIFIER asCStmt*>(nullptr)) == nullptr);
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.SealIsOneWayAndRejectsMutation", "[AST][ASTContext]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Root = Context.Create<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Range(Source, 0, 7));
		auto* Before = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(1, Range(Source, 1, 2));
		auto* After = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(2, Range(Source, 3, 4));
		CHECK(Before->SetExpressionSemantics(
			Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32),
			AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(After->SetExpressionSemantics(
			Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32),
			AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(Root->AddStatement(Before));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verification;
		CHECK(Context.VerifyAndSeal(Root, Verification));
		CHECK(Context.IsSealed());
		CHECK_FALSE(Root->AddStatement(After));
		CHECK(Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(2, Range(Source, 0, 1)) == nullptr);
		CHECK(Root->GetStatements().Num() == 1);
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.IndependentWorkersShareSynchronizedAllocationAndBuiltinUniquing", "[AST][ASTContext]")
	{
		struct FWorkerResult
		{
			AS_NAMESPACE_QUALIFIER asCCompoundStmt* Fragment = nullptr;
			AS_NAMESPACE_QUALIFIER asCBuiltinType* SharedType = nullptr;
		};

		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Root = Context.Create<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Range(Source, 0, 7));
		TArray<TFuture<FWorkerResult>> Workers;
		for (int32 WorkerIndex = 0; WorkerIndex < 8; ++WorkerIndex)
		{
			Workers.Add(Async(EAsyncExecution::ThreadPool, [&Context, Source, WorkerIndex]()
			{
				FWorkerResult Result;
				Result.SharedType = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
				Result.Fragment = Context.Create<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Range(Source, 0, 7));
				auto* Literal = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(WorkerIndex, Range(Source, 1, 2));
				Literal->SetExpressionSemantics(Result.SharedType, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue);
				Result.Fragment->AddStatement(Literal);
				return Result;
			}));
		}

		AS_NAMESPACE_QUALIFIER asCBuiltinType* CanonicalType = nullptr;
		for (TFuture<FWorkerResult>& Worker : Workers)
		{
			const FWorkerResult Result = Worker.Get();
			if (!CanonicalType) CanonicalType = Result.SharedType;
			CHECK(Result.SharedType == CanonicalType);
			CHECK(Root->AddStatement(Result.Fragment));
		}
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verification;
		CHECK(Context.VerifyAndSeal(Root, Verification));
		CHECK(Context.GetNodeCount() == 18);
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.ContextOwnsTheSourceSnapshotLease", "[AST][ASTContext]")
	{
		TSharedPtr<const FAngelscriptSource, ESPMode::ThreadSafe> Source =
			AngelscriptNativeEngineTest::MakeSharedSource(TEXT("A.as"), TEXT("class A"));
		TWeakPtr<const FAngelscriptSource, ESPMode::ThreadSafe> Weak = Source;
		{
			TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
			Sources.Add(Source.ToSharedRef());
			AS_NAMESPACE_QUALIFIER asCSourceManager Manager(Sources);
			AS_NAMESPACE_QUALIFIER asCASTContext Context(MoveTemp(Manager));
			Source.Reset();
			CHECK(Weak.IsValid());
		}
		CHECK_FALSE(Weak.IsValid());
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.ContextRetainsItsExplicitCanonicalOwner", "[AST][ASTContext]")
	{
		TSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Owner = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		TWeakPtr<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Weak = Owner;
		{
			AS_NAMESPACE_QUALIFIER asCASTContext Context(Snapshot(), Owner.ToSharedRef());
			Owner.Reset();
			CHECK(Weak.IsValid());
			auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt64);
			REQUIRE(Type != nullptr);
			AS_NAMESPACE_QUALIFIER asEStableIdentityRole Role;
			CHECK(Context.GetTypeContext()->GetIdentityRegistry().ResolveIdentityRole(Type->GetStableIdentity(), Role) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
			CHECK(Role == (AS_NAMESPACE_QUALIFIER asEStableIdentityRole::TypeUse));
		}
		CHECK_FALSE(Weak.IsValid());
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.SharedTypeContextSharesIdentityButNotASTNodeAddresses", "[AST][ASTContext]")
	{
		auto Owner = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		AS_NAMESPACE_QUALIFIER asCASTContext First(Snapshot(), Owner);
		AS_NAMESPACE_QUALIFIER asCASTContext Second(Snapshot(), Owner);
		auto* A = First.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		auto* B = Second.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		CHECK(A != B);
		CHECK(A->GetStableIdentity() == B->GetStableIdentity());
		CHECK(First.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32) == A);
		CHECK_FALSE(Second.Owns(A));
		CHECK(Owner->GetIdentityRegistry().GetIdentityCount() == asUINT(1));
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.KnownKeyCannotDisguiseAnotherBuiltinPrimitive", "[AST][ASTContext]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Actual = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt64);
		auto* Mismatch = Context.Create<AS_NAMESPACE_QUALIFIER asCBuiltinType>(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, Actual->GetStableIdentity());
		REQUIRE(Mismatch != nullptr);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verification;
		CHECK_FALSE(Context.VerifyAndSeal(Mismatch, Verification));
		CHECK_FALSE(Context.IsSealed());
		CHECK(Mismatch->IsInvalid());
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.NominalUseCannotNameAnotherDeclarationKey", "[AST][ASTContext]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("ast"); Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class; Descriptor.Name = TEXT("A");
		AS_NAMESPACE_QUALIFIER asSStableKey A, B, UseB;
		CHECK(Registry.InternNominalType(Descriptor, A) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		Descriptor.Name = TEXT("B");
		CHECK(Registry.InternNominalType(Descriptor, B) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Use;
		Use.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal; Use.Declaration = B;
		CHECK(Registry.InternTypeUse(Use, UseB) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* Mismatch = Context.Create<AS_NAMESPACE_QUALIFIER asCNominalType>(A, UseB);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verification;
		CHECK_FALSE(Context.VerifyAndSeal(Mismatch, Verification));
		CHECK_FALSE(Context.IsSealed());
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.CallableSignatureKeyCannotDisguiseDifferentParameterTypes", "[AST][ASTContext]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Int = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		auto* Bool = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Bool);
		AS_NAMESPACE_QUALIFIER asCQualType IntUse;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(Int, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, IntUse));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Signature;
		Signature.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable;
		Signature.ReturnType = Int->GetStableIdentity();
		Signature.Parameters = {{Bool->GetStableIdentity(), AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value}};
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		CHECK(Context.GetTypeContext()->GetIdentityRegistry().InternTypeUse(Signature, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* Mismatch = Context.Create<AS_NAMESPACE_QUALIFIER asCFunctionType>(IntUse, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{IntUse}, Key);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verification;
		CHECK_FALSE(Context.VerifyAndSeal(Mismatch, Verification));
		CHECK_FALSE(Context.IsSealed());
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.CallableSignatureKeyCannotDisguiseParameterPassingMode", "[AST][ASTContext]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
		auto* Int = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asCQualType Value, Reference;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(Int, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, Value));
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(Int, AS_NAMESPACE_QUALIFIER asETypeQualifiers::Reference, Reference));
		AS_NAMESPACE_QUALIFIER asSStableKey ReferenceKey;
		CHECK(Reference.GetStableIdentity(Registry, ReferenceKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Signature;
		Signature.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable;
		Signature.ReturnType = Int->GetStableIdentity();
		Signature.Parameters = {{ReferenceKey, AS_NAMESPACE_QUALIFIER asEParameterPassingMode::In}};
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		CHECK(Registry.InternTypeUse(Signature, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		// The three-argument constructor describes Value parameters, not In.
		auto* Mismatch = Context.Create<AS_NAMESPACE_QUALIFIER asCFunctionType>(Value, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{Reference}, Key);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verification;
		CHECK_FALSE(Context.VerifyAndSeal(Mismatch, Verification));
		CHECK(Mismatch->IsInvalid());
	}

	TEST_CASE("AngelscriptCore.AST.ASTContext.SharedRegistryDoesNotAuthorizeBorrowingForeignASTTypeNodes", "[AST][ASTContext]")
	{
		auto Owner = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		AS_NAMESPACE_QUALIFIER asCASTContext First(Snapshot(), Owner);
		AS_NAMESPACE_QUALIFIER asCASTContext Second(Snapshot(), Owner);
		auto* Foreign = First.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asCQualType Return;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(Foreign, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, Return));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Signature;
		Signature.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable;
		Signature.ReturnType = Foreign->GetStableIdentity();
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		CHECK(Owner->GetIdentityRegistry().InternTypeUse(Signature, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* DanglingRisk = Second.Create<AS_NAMESPACE_QUALIFIER asCFunctionType>(Return, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{}, Key);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verification;
		CHECK_FALSE(Second.VerifyAndSeal(DanglingRisk, Verification));
		CHECK_FALSE(Second.IsSealed());
	}

}
