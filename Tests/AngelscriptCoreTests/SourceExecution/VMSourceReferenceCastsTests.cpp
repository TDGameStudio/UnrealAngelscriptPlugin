#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_vm_object.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"


namespace VMSourceReferenceCastsFileHelpers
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

namespace VMSourceReferenceCastsTestHelpers
{
using namespace VMSourceReferenceCastsFileHelpers;

// 0: matching VM object; 1: sibling VM object; 2: null; 3: opaque native storage.
void VerifyCast(const TCHAR* Functions, int32 InputKind, bool bExpectedMatch, bool bInputReference = false)
{
	FReferenceCastHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(ReferenceCastSource(Functions), Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
	const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	auto* Run = FindSourceFunction(Builder, "Run"); REQUIRE(Run != nullptr); CHECK(Run->returnType.IsObjectHandle());
	auto* Type = static_cast<asCObjectType*>(Builder.GetDefinitions()->FindType(InputKind == 1 ? "Sibling" : "Product")); REQUIRE(Type != nullptr);
	const auto* Session = Builder.GetCompilationSession(); REQUIRE(Session != nullptr); asCASTProjection Projection, DecodedAST; FString Error;
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
	TArray<uint8> ASTBytes; CHECK(asCASTCodec::Encode(Projection, ASTBytes) == asEASTCodecStatus::Succeeded);
	CHECK(asCASTCodec::Decode(ASTBytes, DecodedAST) == asEASTCodecStatus::Succeeded); CHECK(Projection.Equals(DecodedAST));
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(DecodedAST.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error)); }
	auto Emitted = EmitFromSession(Builder); CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded); CHECK(bool(Emitted.Image));
	TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded); Emitted.Image = MoveTemp(Decoded);
	FNativeEngineOwner Engine; CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr; CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	auto* Context = Engine.Ptr->CreateContext(); void* Owned = InputKind < 2 ? asVmAllocateObject(Type) : nullptr;
	ON_SCOPE_EXIT { Context->Release(); if (Owned) asVmFreeObject(Owned); Snapshot->Release(); };
	if (InputKind < 2) REQUIRE(Owned != nullptr);
	alignas(16) uint64 Opaque[8] = {17, 29, 37}; void* Object = InputKind == 3 ? Opaque : Owned;
	CHECK(Context->Prepare(Run) == 0); CHECK((bInputReference ? Context->SetArgAddress(0, &Object) : Context->SetArgObject(0, Object)) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	{ INFO(TCHAR_TO_UTF8(TEXT("Reference conversion must preserve the full object pointer or return null"))); CHECK(Context->GetReturnObject() == (bExpectedMatch ? Object : nullptr)); }
	CHECK(Opaque[0] == uint64(17));
}
void VerifyRejected(const TCHAR* Functions, const TCHAR* ExpectedDiagnostic = TEXT(""))
{
	FReferenceCastHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(ReferenceCastSource(Functions), Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
	CHECK_FALSE(Builder.RunThrough());
	const FString Failure = DescribeBuilderFailure(Builder);
	{ INFO(TCHAR_TO_UTF8(*Failure)); CHECK(Failure.Contains(ExpectedDiagnostic)); }
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.ImplicitUpcastPreservesTheObjectPointer", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyCast(TEXT("Native::Root Run(Product Value) { return Value; }"), 0, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.ScriptParametersAcceptDerivedInput", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyCast(TEXT("Native::Root Identity(Native::Root Value) { return Value; } Native::Root Run(Product Value) { return Identity(Value); }"), 0, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.NativeParametersAcceptDerivedInput", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyCast(TEXT("Native::Root Run(Product Value) { if (Native::CheckRoot(Value) != 73) return nullptr; return Value; }"), 0, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.CheckedDowncastAcceptsTheDynamicType", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyCast(TEXT("Product Run(Native::Root Value) { return Cast<Product>(Value); }"), 0, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.CheckedDowncastRejectsSiblingObjects", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyCast(TEXT("Product Run(Native::Root Value) { return Cast<Product>(Value); }"), 1, false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.CheckedDowncastPreservesNull", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyCast(TEXT("Product Run(Native::Root Value) { return Cast<Product>(Value); }"), 2, false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.OpaqueNativeReferencesNeedAHostCastProvider", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyCast(TEXT("Product Run(Native::Root Value) { return Cast<Product>(Value); }"), 3, false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.InputReferenceUpcastPreservesTheFullPointer", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyCast(TEXT("const Native::Root Run(const Product& Value) { return Value; }"), 0, true, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.InputReferenceDowncastPreservesTheFullPointer", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyCast(TEXT("const Product Run(const Native::Root& Value) { return Cast<const Product>(Value); }"), 0, true, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.UnrelatedReferenceFamiliesAreRejected", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyRejected(TEXT("Product Run(Native::Alien Value) { return Cast<Product>(Value); }"), TEXT("incompatible-explicit-cast"));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.CastsCannotDropConst", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyRejected(TEXT("Product Run(const Native::Root Value) { return Cast<Product>(Value); }"), TEXT("incompatible-explicit-cast"));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceCasts.OutputReferencesRemainInvariant", "[SourceExecution][VMSourceReferenceCasts]")
{
 VerifyRejected(TEXT("void Clear(Native::Root& Value) { Value = nullptr; } void Run(Product Value) { Clear(Value); }"));
}
}

