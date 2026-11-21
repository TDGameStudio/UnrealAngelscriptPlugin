#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	alignas(16) uint64 GDeterminedReturnObject[2] = {73, 89};
	void DeterminedClassToken(asIScriptGeneric* Call) { Call->SetReturnObject(GDeterminedReturnObject); }
	void DeterminedFactory(asIScriptGeneric* Call) { Call->SetReturnObject(Call->GetArgObject(0)); }
	void ReadDeterminedProduct(asIScriptGeneric* Call) { Call->SetReturnDWord(Call->GetObject() == GDeterminedReturnObject ? 89 : 0); }
	struct FDeterminedReturnHost
	{
		FDetachedDefinitionFixture Fixture;
		asCDefinitionGraphLease Graph;
		bool Initialize(bool bDeterminesOutput = true)
		{
			asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
			Fixture.Set = asCDefinitions::Create(Options); Fixture.Scope = TEXT("vm-source-determined-returns");
			const asQWORD Flags = asOBJ_REF | asOBJ_NOCOUNT | asOBJ_IMPLICIT_HANDLE;
			auto* Root = Fixture.DefineType(TEXT("UObject"), TEXT(""), Flags);
			auto* Product = Fixture.DefineType(TEXT("Product"), TEXT(""), Flags);
			auto* Alien = Fixture.DefineType(TEXT("Alien"), TEXT(""), Flags);
			auto* Class = Fixture.DefineType(TEXT("UClass"), TEXT(""), Flags);
			for (auto* Type : {Root, Product, Alien, Class})
				if (!Type || Fixture.Set->SetNativeLayout(*Type, 16, 8) != asEDefinitionResult::Succeeded) return false;
			if (Fixture.Set->SetBaseType(*Product, *Root) != asEDefinitionResult::Succeeded) return false;
			auto Handle = [](asCObjectType* Type) { auto Value = asCDataType::CreateType(Type, false); Value.MakeHandle(true); return Value; };
			asSDefinitionParameter Kind; Kind.Name = "Kind"; Kind.Type = Handle(Class);
			auto* Factory = Fixture.DefineFunction(TEXT("MakeObject"), TEXT(""), asFUNC_SYSTEM, Handle(Root), MakeArrayView(&Kind, 1));
			if (!Factory) return false;
			asSNativeFunctionFacts Facts; Facts.DeterminesOutputTypeArgument = bDeterminesOutput ? 0 : -1;
			if (Fixture.Set->SetNativeFunctionFacts(*Factory, Facts) != asEDefinitionResult::Succeeded
				|| Fixture.Set->BindNativeFunction(*Factory, asFUNCTION(DeterminedFactory), asCALL_GENERIC) != asEDefinitionResult::Succeeded) return false;
			for (const TCHAR* Namespace : {TEXT("Product"), TEXT("Alien")})
			{
				auto* Getter = Fixture.DefineFunction(TEXT("StaticClass"), Namespace, asFUNC_SYSTEM, Handle(Class), {});
				if (!Getter || Fixture.Set->BindNativeFunction(*Getter, asFUNCTION(DeterminedClassToken), asCALL_GENERIC) != asEDefinitionResult::Succeeded) return false;
			}
			auto* Dynamic = Fixture.DefineFunction(TEXT("GetDynamicClass"), TEXT(""), asFUNC_SYSTEM, Handle(Class), {});
			auto* Read = Fixture.DefineFunction(TEXT("ReadProduct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {}, Product);
			if (!Dynamic || !Read || Fixture.Set->BindNativeFunction(*Dynamic, asFUNCTION(DeterminedClassToken), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| Fixture.Set->BindNativeFunction(*Read, asFUNCTION(ReadDeterminedProduct), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| !Fixture.FinalizeAndFreeze()) return false;
			Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set)); return bool(Graph);
		}
	};
}

TEST_CLASS_WITH_FLAGS(VMSourceDeterminedReturns, "Angelscript.UnitTest.NativeEngine.SourceExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	void VerifyExecution(const TCHAR* Source, bool bSerialize)
	{
		FDeterminedReturnHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
		const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder))); if (!bBuilt) return;
		auto* Run = FindSourceFunction(Builder, "Run"); ASSERT_THAT(IsNotNull(Run)); if (!Run) return;
		if (bSerialize)
		{
			const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session));
			asCASTProjection Projection, DecodedAST; FString Error;
			ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
			TArray<uint8> ASTBytes; ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, ASTBytes)));
			ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(ASTBytes, DecodedAST)));
			ASSERT_THAT(IsTrue(Projection.Equals(DecodedAST)));
			ASSERT_THAT(IsTrue(DecodedAST.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error), *Error));
		}
		auto Emitted = EmitFromSession(Builder); ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status)); ASSERT_THAT(IsTrue(bool(Emitted.Image)));
		if (bSerialize)
		{
			TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
			ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes)));
			ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Decode(Bytes, Decoded))); Emitted.Image = MoveTemp(Decoded);
		}
		FNativeEngineOwner Engine; ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Host.Graph)));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
		asCExecutableSnapshot* Snapshot = nullptr; ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
		auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
		ASSERT_THAT(AreEqual(0, Context->Prepare(Run))); ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(89, static_cast<int32>(Context->GetReturnDWord())));
	}
	void VerifyRejected(const TCHAR* Source, bool bDeterminesOutput = true)
	{
		FDeterminedReturnHost Host; ASSERT_THAT(IsTrue(Host.Initialize(bDeterminesOutput)));
		FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsFalse(Builder.RunThrough()));
	}
	TEST_METHOD(NamedClassArgumentDeterminesNativeResult)
	{
		VerifyExecution(TEXT("int Run() { Product Value = MakeObject(Kind:Product); return Value.ReadProduct(); }"), false);
	}
	TEST_METHOD(DeterminedResultSurvivesASTAndByteCodeSerialization)
	{
		VerifyExecution(TEXT("int Run() { Product Value = MakeObject(Product::StaticClass()); return Value.ReadProduct(); }"), true);
	}
	TEST_METHOD(UnrelatedClassCannotDetermineNativeResult)
	{
		VerifyRejected(TEXT("int Run() { UObject Value = MakeObject(Alien); return 1; }"));
	}
	TEST_METHOD(UnmarkedFactoryCannotInventDerivedResult)
	{
		VerifyRejected(TEXT("int Run() { Product Value = MakeObject(Product); return 1; }"), false);
	}
	TEST_METHOD(DynamicClassValueKeepsDeclaredFactoryResult)
	{
		VerifyRejected(TEXT("int Run() { Product Value = MakeObject(GetDynamicClass()); return 1; }"));
	}
};
#endif
