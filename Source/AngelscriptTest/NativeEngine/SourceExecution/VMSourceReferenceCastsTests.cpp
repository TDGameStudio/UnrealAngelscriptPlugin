#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_vm_object.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	void CheckReferenceRoot(asIScriptGeneric* Call) { Call->SetReturnDWord(Call->GetArgObject(0) ? 73 : 0); }
	struct FReferenceCastHost
	{
		FDetachedDefinitionFixture Fixture;
		asCDefinitionGraphLease Graph;
		bool Initialize()
		{
			asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
			Fixture.Set = asCDefinitions::Create(Options); Fixture.Scope = TEXT("vm-source-reference-casts");
			auto* Root = Fixture.DefineType(TEXT("Root"), TEXT("Native"), asOBJ_REF | asOBJ_NOCOUNT | asOBJ_IMPLICIT_HANDLE);
			auto* Alien = Fixture.DefineType(TEXT("Alien"), TEXT("Native"), asOBJ_REF | asOBJ_NOCOUNT | asOBJ_IMPLICIT_HANDLE);
			if (!Root || !Alien || Fixture.Set->SetNativeLayout(*Root, 16, 8) != asEDefinitionResult::Succeeded
				|| Fixture.Set->SetNativeLayout(*Alien, 16, 8) != asEDefinitionResult::Succeeded) return false;
			asSDefinitionParameter Parameter; Parameter.Name = "Object"; Parameter.Type = asCDataType::CreateType(Root, false); Parameter.Type.MakeHandle(true);
			auto* Check = Fixture.DefineFunction(TEXT("CheckRoot"), TEXT("Native"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Parameter, 1));
			if (!Check || Fixture.Set->BindNativeFunction(*Check, asFUNCTION(CheckReferenceRoot), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| !Fixture.FinalizeAndFreeze()) return false;
			Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set)); return bool(Graph);
		}
	};
	FString ReferenceCastSource(const TCHAR* Functions)
	{
		return FString(TEXT("class Product : Native::Root {} class Sibling : Native::Root {} ")) + Functions;
	}
}

TEST_CLASS_WITH_FLAGS(VMSourceReferenceCasts, "Angelscript.UnitTest.NativeEngine.SourceExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	// 0: matching VM object; 1: sibling VM object; 2: null; 3: opaque native storage.
	void VerifyCast(const TCHAR* Functions, int32 InputKind, bool bExpectedMatch, bool bInputReference = false)
	{
		FReferenceCastHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(ReferenceCastSource(Functions), Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
		const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		auto* Run = FindSourceFunction(Builder, "Run"); ASSERT_THAT(IsNotNull(Run)); ASSERT_THAT(IsTrue(Run->returnType.IsObjectHandle()));
		auto* Type = static_cast<asCObjectType*>(Builder.GetDefinitions()->FindType(InputKind == 1 ? "Sibling" : "Product")); ASSERT_THAT(IsNotNull(Type));
		const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session)); asCASTProjection Projection, DecodedAST; FString Error;
		ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
		TArray<uint8> ASTBytes; ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, ASTBytes)));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(ASTBytes, DecodedAST))); ASSERT_THAT(IsTrue(Projection.Equals(DecodedAST)));
		ASSERT_THAT(IsTrue(DecodedAST.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error), *Error));
		auto Emitted = EmitFromSession(Builder); ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status)); ASSERT_THAT(IsTrue(bool(Emitted.Image)));
		TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
		ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes)));
		ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Decode(Bytes, Decoded))); Emitted.Image = MoveTemp(Decoded);
		FNativeEngineOwner Engine; ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Host.Graph)));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
		asCExecutableSnapshot* Snapshot = nullptr; ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
		auto* Context = Engine.Ptr->CreateContext(); void* Owned = InputKind < 2 ? asVmAllocateObject(Type) : nullptr;
		ON_SCOPE_EXIT { Context->Release(); if (Owned) asVmFreeObject(Owned); Snapshot->Release(); };
		if (InputKind < 2) ASSERT_THAT(IsNotNull(Owned));
		alignas(16) uint64 Opaque[8] = {17, 29, 37}; void* Object = InputKind == 3 ? Opaque : Owned;
		ASSERT_THAT(AreEqual(0, Context->Prepare(Run))); ASSERT_THAT(AreEqual(0, (bInputReference ? Context->SetArgAddress(0, &Object) : Context->SetArgObject(0, Object))));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(IsTrue(Context->GetReturnObject() == (bExpectedMatch ? Object : nullptr), TEXT("Reference conversion must preserve the full object pointer or return null")));
		ASSERT_THAT(AreEqual(uint64(17), Opaque[0]));
	}
	void VerifyRejected(const TCHAR* Functions, const TCHAR* ExpectedDiagnostic = TEXT(""))
	{
		FReferenceCastHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(ReferenceCastSource(Functions), Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsFalse(Builder.RunThrough()));
		const FString Failure = DescribeBuilderFailure(Builder);
		ASSERT_THAT(IsTrue(Failure.Contains(ExpectedDiagnostic), *Failure));
	}
	TEST_METHOD(ImplicitUpcastPreservesTheObjectPointer) { VerifyCast(TEXT("Native::Root Run(Product Value) { return Value; }"), 0, true); }
	TEST_METHOD(ScriptParametersAcceptDerivedInput) { VerifyCast(TEXT("Native::Root Identity(Native::Root Value) { return Value; } Native::Root Run(Product Value) { return Identity(Value); }"), 0, true); }
	TEST_METHOD(NativeParametersAcceptDerivedInput) { VerifyCast(TEXT("Native::Root Run(Product Value) { if (Native::CheckRoot(Value) != 73) return nullptr; return Value; }"), 0, true); }
	TEST_METHOD(CheckedDowncastAcceptsTheDynamicType) { VerifyCast(TEXT("Product Run(Native::Root Value) { return Cast<Product>(Value); }"), 0, true); }
	TEST_METHOD(CheckedDowncastRejectsSiblingObjects) { VerifyCast(TEXT("Product Run(Native::Root Value) { return Cast<Product>(Value); }"), 1, false); }
	TEST_METHOD(CheckedDowncastPreservesNull) { VerifyCast(TEXT("Product Run(Native::Root Value) { return Cast<Product>(Value); }"), 2, false); }
	TEST_METHOD(OpaqueNativeReferencesNeedAHostCastProvider) { VerifyCast(TEXT("Product Run(Native::Root Value) { return Cast<Product>(Value); }"), 3, false); }
	TEST_METHOD(InputReferenceUpcastPreservesTheFullPointer) { VerifyCast(TEXT("Native::Root Run(Product&in Value) { return Value; }"), 0, true, true); }
	TEST_METHOD(InputReferenceDowncastPreservesTheFullPointer) { VerifyCast(TEXT("Product Run(Native::Root&in Value) { return Cast<Product>(Value); }"), 0, true, true); }
	TEST_METHOD(UnrelatedReferenceFamiliesAreRejected) { VerifyRejected(TEXT("Product Run(Native::Alien Value) { return Cast<Product>(Value); }"), TEXT("incompatible-explicit-cast")); }
	TEST_METHOD(CastsCannotDropConst) { VerifyRejected(TEXT("Product Run(const Native::Root Value) { return Cast<Product>(Value); }"), TEXT("incompatible-explicit-cast")); }
	TEST_METHOD(OutputReferencesRemainInvariant) { VerifyRejected(TEXT("void Clear(Native::Root&out Value) { Value = nullptr; } void Run(Product Value) { Clear(Value); }")); }
};
#endif
