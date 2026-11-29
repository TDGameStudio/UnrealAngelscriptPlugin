#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Definitions/NativeDetachedDefinitionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"


namespace VMSourceNativeReferencesFileHelpers
{
	struct FNativeReferenceHost
	{
		FDetachedDefinitionFixture Fixture;
		asCDefinitionGraphLease Graph;
		asCObjectType* Root = nullptr;
		bool Initialize()
		{
			asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
			Fixture.Set = asCDefinitions::Create(Options); Fixture.Scope = TEXT("vm-source-native-references");
			Root = Fixture.DefineType(TEXT("Root"), TEXT("Native"), asOBJ_REF | asOBJ_NOCOUNT | asOBJ_IMPLICIT_HANDLE);
			if (!Root || Fixture.Set->SetNativeLayout(*Root, 16, 8) != asEDefinitionResult::Succeeded || !Fixture.FinalizeAndFreeze()) return false;
			Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set)); return bool(Graph);
		}
	};
}

namespace VMSourceNativeReferencesTestHelpers
{
using namespace VMSourceNativeReferencesFileHelpers;

void VerifyMetadata(const TCHAR* Source, const char* Name, bool bReference = true)
{
	FNativeReferenceHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
	const bool bBuilt = Builder.RunThrough(asEBuilderStage::DefinitionsFrozen); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	asCTypeInfo* Info = Builder.GetDefinitions()->FindType(Name); REQUIRE(Info != nullptr);
	CHECK(bool(Info->flags & asOBJ_SCRIPT_OBJECT)); auto* Class = static_cast<asCObjectType*>(Info);
	CHECK(bool(Class->flags & asOBJ_IMPLICIT_HANDLE) == bReference);
	CHECK(bool(Class->flags & asOBJ_NOCOUNT) == bReference);
	auto* Echo = FindSourceFunction(Builder, "Echo"); REQUIRE(Echo != nullptr);
	CHECK(Echo->returnType.IsObjectHandle() == bReference);
	CHECK(Echo->parameterTypes[0].IsObjectHandle() == bReference);
	if (bReference)
	{
		CHECK(Class->DerivesFrom(Host.Root));
		CHECK(Class->size >= Host.Root->size);
		for (asUINT Index = 0; Index < Class->localProperties.GetLength(); ++Index)
			CHECK(Class->localProperties[Index]->byteOffset >= Host.Root->size);
	}
}
void VerifyLocalHandle(const TCHAR* Body, bool bExpectedPointer, int32 ExpectedCalls, bool bSerialized = false)
{
	FNativeReferenceHost Host; CHECK(Host.Initialize());
	const FString Source = FString(TEXT("int Count; void Reset() { Count = 0; } int Calls() { return Count; } Native::Root Make(Native::Root Value) { Count += 1; return Value; } void After() { Count += 10; } ")) + Body;
	FSourceExecutionInput Input(*Source, Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	auto* Run = FindSourceFunction(Builder, "Run"); auto* Calls = FindSourceFunction(Builder, "Calls"); auto* Reset = FindSourceFunction(Builder, "Reset");
	REQUIRE(Run != nullptr); REQUIRE(Calls != nullptr); REQUIRE(Reset != nullptr);
	auto Emitted = EmitFromSession(Builder); CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	if (bSerialized)
	{
		TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
		CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
		CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded); Emitted.Image = MoveTemp(Decoded);
	}
	FNativeEngineOwner Engine; CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr; CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	CHECK(Context->Prepare(Reset) == 0); CHECK(Context->Execute() == asEXECUTION_FINISHED);
	alignas(16) uint64 Storage[8] = {17, 29, 37};
	CHECK(Context->Prepare(Run) == 0); CHECK(Context->SetArgObject(0, Storage) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(Context->GetReturnObject() == (bExpectedPointer ? static_cast<void*>(Storage) : nullptr));
	CHECK(Storage[0] == uint64(17)); CHECK(Storage[1] == uint64(29));
	CHECK(Context->Prepare(Calls) == 0); CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == ExpectedCalls);
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeReferences.LocalHandleEvaluatesFactoryOnceAndSurvivesLaterCalls", "[SourceExecution][VMSourceNativeReferences]")
{
	VerifyLocalHandle(TEXT("Native::Root Run(Native::Root Value) { Native::Root Local = Make(Value); After(); return Local; }"), true, 11);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeReferences.SerializedLocalHandleKeepsTheCompletePointer", "[SourceExecution][VMSourceNativeReferences]")
{
	VerifyLocalHandle(TEXT("Native::Root Run(Native::Root Value) { Native::Root Local = Make(Value); After(); return Local; }"), true, 11, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeReferences.DefaultLocalHandleIsNull", "[SourceExecution][VMSourceNativeReferences]")
{
	VerifyLocalHandle(TEXT("Native::Root Run(Native::Root Value) { Native::Root Local; return Local; }"), false, 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeReferences.NullFactoryResultStillExecutesTheInitializer", "[SourceExecution][VMSourceNativeReferences]")
{
	VerifyLocalHandle(TEXT("Native::Root Run(Native::Root Value) { Native::Root Local = Make(nullptr); return Local; }"), false, 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeReferences.ClassInheritsTheNativeReferenceContract", "[SourceExecution][VMSourceNativeReferences]")
{
	VerifyMetadata(TEXT("class Product : Native::Root { int Value; } Product Echo(Product Value) { return Value; }"), "Product");
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeReferences.ScriptChildrenInheritTheContractWithForwardDeclaredParents", "[SourceExecution][VMSourceNativeReferences]")
{
	VerifyMetadata(TEXT("class Child : Parent { int ChildValue; } class Parent : Native::Root { int ParentValue; } Child Echo(Child Value) { return Value; }"), "Child");
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeReferences.EarlierFunctionSignaturesSeeTheLaterNativeBase", "[SourceExecution][VMSourceNativeReferences]")
{
	VerifyMetadata(TEXT("Product Echo(Product Value) { return Value; } class Product : Native::Root { int Value; }"), "Product");
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeReferences.OrdinarySdkClassesKeepTheirExplicitReferencePolicy", "[SourceExecution][VMSourceNativeReferences]")
{
	VerifyMetadata(TEXT("class Product { int Value; } Product Echo(Product Value) { return Value; }"), "Product", false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeReferences.SerializedNativeDerivedHandleKeepsTheCallersPointer", "[SourceExecution][VMSourceNativeReferences]")
{
	FNativeReferenceHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("class Product : Native::Root { int Value; } Product Echo(Product Value) { return Value; }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	auto* Echo = FindSourceFunction(Builder, "Echo"); REQUIRE(Echo != nullptr); CHECK(Echo->returnType.IsObjectHandle());
	const auto* Session = Builder.GetCompilationSession(); REQUIRE(Session != nullptr); FString Error;
	asCASTProjection Projection, DecodedAST; TArray<uint8> ASTBytes;
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
	CHECK(asCASTCodec::Encode(Projection, ASTBytes) == asEASTCodecStatus::Succeeded);
	CHECK(asCASTCodec::Decode(ASTBytes, DecodedAST) == asEASTCodecStatus::Succeeded);
	CHECK(Projection.Equals(DecodedAST)); { INFO(TCHAR_TO_UTF8(*Error)); CHECK(DecodedAST.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error)); }
	auto Emitted = EmitFromSession(Builder); CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded); CHECK(bool(Emitted.Image));
	TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded); Emitted.Image = MoveTemp(Decoded);
	FNativeEngineOwner Engine; CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr; CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	alignas(16) uint64 Storage[8] = {17, 29, 37}; CHECK(Context->Prepare(Echo) == 0);
	CHECK(Context->SetArgObject(0, Storage) == 0); CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(Context->GetReturnObject() == Storage); CHECK(Storage[0] == uint64(17));
}
}

