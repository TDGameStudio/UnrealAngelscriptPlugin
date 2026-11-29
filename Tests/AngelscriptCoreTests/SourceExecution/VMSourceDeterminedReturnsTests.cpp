#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Definitions/NativeDetachedDefinitionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"


namespace VMSourceDeterminedReturnsFileHelpers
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

namespace VMSourceDeterminedReturnsTestHelpers
{
using namespace VMSourceDeterminedReturnsFileHelpers;

void VerifyExecution(const TCHAR* Source, bool bSerialize)
{
	FDeterminedReturnHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
	const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); } if (!bBuilt) return;
	auto* Run = FindSourceFunction(Builder, "Run"); REQUIRE(Run != nullptr); if (!Run) return;
	if (bSerialize)
	{
		const auto* Session = Builder.GetCompilationSession(); REQUIRE(Session != nullptr);
		asCASTProjection Projection, DecodedAST; FString Error;
		{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
		TArray<uint8> ASTBytes; CHECK(asCASTCodec::Encode(Projection, ASTBytes) == asEASTCodecStatus::Succeeded);
		CHECK(asCASTCodec::Decode(ASTBytes, DecodedAST) == asEASTCodecStatus::Succeeded);
		CHECK(Projection.Equals(DecodedAST));
		{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(DecodedAST.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error)); }
	}
	auto Emitted = EmitFromSession(Builder); CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded); CHECK(bool(Emitted.Image));
	if (bSerialize)
	{
		TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
		CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
		CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded); Emitted.Image = MoveTemp(Decoded);
	}
	FNativeEngineOwner Engine; CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr; CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	CHECK(Context->Prepare(Run) == 0); CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 89);
}
void VerifyRejected(const TCHAR* Source, bool bDeterminesOutput = true)
{
	FDeterminedReturnHost Host; CHECK(Host.Initialize(bDeterminesOutput));
	FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
	CHECK_FALSE(Builder.RunThrough());
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceDeterminedReturns.NamedClassArgumentDeterminesNativeResult", "[SourceExecution][VMSourceDeterminedReturns]")
{
	VerifyExecution(TEXT("int Run() { Product Value = MakeObject(Kind:Product); return Value.ReadProduct(); }"), false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceDeterminedReturns.DeterminedResultSurvivesASTAndByteCodeSerialization", "[SourceExecution][VMSourceDeterminedReturns]")
{
	VerifyExecution(TEXT("int Run() { Product Value = MakeObject(Product::StaticClass()); return Value.ReadProduct(); }"), true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceDeterminedReturns.UnrelatedClassCannotDetermineNativeResult", "[SourceExecution][VMSourceDeterminedReturns]")
{
	VerifyRejected(TEXT("int Run() { UObject Value = MakeObject(Alien); return 1; }"));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceDeterminedReturns.UnmarkedFactoryCannotInventDerivedResult", "[SourceExecution][VMSourceDeterminedReturns]")
{
	VerifyRejected(TEXT("int Run() { Product Value = MakeObject(Product); return 1; }"), false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceDeterminedReturns.DynamicClassValueKeepsDeclaredFactoryResult", "[SourceExecution][VMSourceDeterminedReturns]")
{
	VerifyRejected(TEXT("int Run() { Product Value = MakeObject(GetDynamicClass()); return 1; }"));
}
}

