#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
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

TEST_CLASS_WITH_FLAGS(VMSourceNativeReferences, "Angelscript.UnitTest.NativeEngine.SourceExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	void VerifyMetadata(const TCHAR* Source, const char* Name, bool bReference = true)
	{
		FNativeReferenceHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
		const bool bBuilt = Builder.RunThrough(asEBuilderStage::DefinitionsFrozen); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		asCTypeInfo* Info = Builder.GetDefinitions()->FindType(Name); ASSERT_THAT(IsNotNull(Info));
		ASSERT_THAT(IsTrue(bool(Info->flags & asOBJ_SCRIPT_OBJECT))); auto* Class = static_cast<asCObjectType*>(Info);
		ASSERT_THAT(IsTrue(bool(Class->flags & asOBJ_IMPLICIT_HANDLE) == bReference));
		ASSERT_THAT(IsTrue(bool(Class->flags & asOBJ_NOCOUNT) == bReference));
		auto* Echo = FindSourceFunction(Builder, "Echo"); ASSERT_THAT(IsNotNull(Echo));
		ASSERT_THAT(IsTrue(Echo->returnType.IsObjectHandle() == bReference));
		ASSERT_THAT(IsTrue(Echo->parameterTypes[0].IsObjectHandle() == bReference));
		if (bReference)
		{
			ASSERT_THAT(IsTrue(Class->DerivesFrom(Host.Root)));
			ASSERT_THAT(IsTrue(Class->size >= Host.Root->size));
			for (asUINT Index = 0; Index < Class->localProperties.GetLength(); ++Index)
				ASSERT_THAT(IsTrue(Class->localProperties[Index]->byteOffset >= Host.Root->size));
		}
	}
	TEST_METHOD(ClassInheritsTheNativeReferenceContract)
	{
		VerifyMetadata(TEXT("class Product : Native::Root { int Value; } Product Echo(Product Value) { return Value; }"), "Product");
	}
	TEST_METHOD(ScriptChildrenInheritTheContractWithForwardDeclaredParents)
	{
		VerifyMetadata(TEXT("class Child : Parent { int ChildValue; } class Parent : Native::Root { int ParentValue; } Child Echo(Child Value) { return Value; }"), "Child");
	}
	TEST_METHOD(EarlierFunctionSignaturesSeeTheLaterNativeBase)
	{
		VerifyMetadata(TEXT("Product Echo(Product Value) { return Value; } class Product : Native::Root { int Value; }"), "Product");
	}
	TEST_METHOD(OrdinarySdkClassesKeepTheirExplicitReferencePolicy)
	{
		VerifyMetadata(TEXT("class Product { int Value; } Product Echo(Product Value) { return Value; }"), "Product", false);
	}
	TEST_METHOD(SerializedNativeDerivedHandleKeepsTheCallersPointer)
	{
		FNativeReferenceHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(TEXT("class Product : Native::Root { int Value; } Product Echo(Product Value) { return Value; }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		auto* Echo = FindSourceFunction(Builder, "Echo"); ASSERT_THAT(IsNotNull(Echo)); ASSERT_THAT(IsTrue(Echo->returnType.IsObjectHandle()));
		const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session)); FString Error;
		asCASTProjection Projection, DecodedAST; TArray<uint8> ASTBytes;
		ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, ASTBytes)));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(ASTBytes, DecodedAST)));
		ASSERT_THAT(IsTrue(Projection.Equals(DecodedAST))); ASSERT_THAT(IsTrue(DecodedAST.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error), *Error));
		auto Emitted = EmitFromSession(Builder); ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status)); ASSERT_THAT(IsTrue(bool(Emitted.Image)));
		TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
		ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes)));
		ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Decode(Bytes, Decoded))); Emitted.Image = MoveTemp(Decoded);
		FNativeEngineOwner Engine; ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Host.Graph)));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
		asCExecutableSnapshot* Snapshot = nullptr; ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
		auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
		alignas(16) uint64 Storage[8] = {17, 29, 37}; ASSERT_THAT(AreEqual(0, Context->Prepare(Echo)));
		ASSERT_THAT(AreEqual(0, Context->SetArgObject(0, Storage))); ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(IsTrue(Context->GetReturnObject() == Storage)); ASSERT_THAT(AreEqual(uint64(17), Storage[0]));
	}
};
#endif
