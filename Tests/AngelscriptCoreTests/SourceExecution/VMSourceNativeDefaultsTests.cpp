#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"


namespace VMSourceNativeDefaultsFileHelpers
{
	void ReadNativeDefaults(asIScriptGeneric* Call)
	{
		Call->SetReturnDWord(Call->GetArgDWord(0) + (Call->GetArgByte(1) ? 1000 : 0));
	}
	void ValidateNativeFloatingDefaults(asIScriptGeneric* Call)
	{
		const bool Valid=Call->GetArgFloat(0)==1.25f && Call->GetArgDouble(1)==-2.5
			&& Call->GetArgDouble(2)==static_cast<double>(0.1f);
		Call->SetReturnDWord(Valid ? 1 : 0);
	}
	void ConstructNativeNumber(asIScriptGeneric* Call) { new (Call->GetObject()) int32(static_cast<int32>(Call->GetArgDWord(0))); }
	void ReadNativeNumber(asIScriptGeneric* Call) { Call->SetReturnDWord(*static_cast<const int32*>(Call->GetArgAddress(0))); }
	struct FNativeDefaultsHost
	{
		FDetachedDefinitionFixture Fixture;
		asCDefinitionGraphLease Graph;
		asCScriptFunction* Function = nullptr;
		asCScriptFunction* Alternate = nullptr;
		bool Initialize(const char* CountDefault = "17", bool bImplicitConstructor = true)
		{
			asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
			Fixture.Set = asCDefinitions::Create(Options); Fixture.Scope = TEXT("vm-source-native-defaults");
			asSDefinitionParameter Parameters[2];
			Parameters[0].Name = "Count"; Parameters[0].Type = Fixture.Set->Primitive(ttInt); Parameters[0].DefaultArgument = CountDefault;
			Parameters[1].Name = "Enabled"; Parameters[1].Type = Fixture.Set->Primitive(ttBool); Parameters[1].DefaultArgument = "true";
			Function = Fixture.DefineFunction(TEXT("ReadDefaults"), TEXT(""), asFUNC_SYSTEM,
				Fixture.Set->Primitive(ttInt), MakeArrayView(Parameters, 2));
			Alternate = Fixture.DefineFunction(TEXT("AlternateDefaults"), TEXT(""), asFUNC_SYSTEM,
				Fixture.Set->Primitive(ttInt), MakeArrayView(Parameters, 2));
			auto* Number = Fixture.DefineType(TEXT("NativeNumber"), TEXT(""), asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS);
			if (!Number || Fixture.Set->SetNativeLayout(*Number, sizeof(int32), alignof(int32)) != asEDefinitionResult::Succeeded) return false;
			asSDefinitionParameter Value; Value.Name = "Value"; Value.Type = Fixture.Set->Primitive(ttInt);
			auto* Constructor = Fixture.DefineFunction(TEXT("NativeNumber"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid),
				MakeArrayView(&Value, 1), Number, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor);
			Value.Type = asCDataType::CreateType(Number, true); Value.Type.MakeReference(true); Value.Flags = asTM_INREF;
			auto* Read = Fixture.DefineFunction(TEXT("ReadNumber"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Value, 1));
			if (!Constructor || !Read) return false;
			Constructor->traits.SetTrait(asTRAIT_IMPLICITCONSTRUCTOR, bImplicitConstructor); Number->hasImplicitConstructors = bImplicitConstructor;
			asSDefinitionParameter FloatingParameters[3];
			FloatingParameters[0].Name="Single"; FloatingParameters[0].Type=Fixture.Set->Primitive(ttFloat32); FloatingParameters[0].DefaultArgument="1.25f";
			FloatingParameters[1].Name="Wide"; FloatingParameters[1].Type=Fixture.Set->Primitive(ttFloat64); FloatingParameters[1].DefaultArgument="-2.5";
			FloatingParameters[2].Name="Rounded"; FloatingParameters[2].Type=Fixture.Set->Primitive(ttFloat64); FloatingParameters[2].DefaultArgument="0.1f";
			auto* Floating=Fixture.DefineFunction(TEXT("ValidateFloatingDefaults"),TEXT(""),asFUNC_SYSTEM,
				Fixture.Set->Primitive(ttInt),MakeArrayView(FloatingParameters));
			if(!Floating || Fixture.Set->BindNativeFunction(*Floating,asFUNCTION(ValidateNativeFloatingDefaults),asCALL_GENERIC)!=asEDefinitionResult::Succeeded) return false;
			if (!Alternate || Fixture.Set->BindNativeFunction(*Alternate, asFUNCTION(ReadNativeDefaults), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| !Function || Fixture.Set->BindNativeFunction(*Function, asFUNCTION(ReadNativeDefaults), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| Fixture.Set->BindNativeFunction(*Constructor, asFUNCTION(ConstructNativeNumber), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| Fixture.Set->AddBehaviour(*Number, asBEHAVE_CONSTRUCT, *Constructor) != asEDefinitionResult::Succeeded
				|| Fixture.Set->BindNativeFunction(*Read, asFUNCTION(ReadNativeNumber), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| !Fixture.FinalizeAndFreeze()) return false;
			Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set)); return bool(Graph);
		}
	};
}

namespace VMSourceNativeDefaultsTestHelpers
{
using namespace VMSourceNativeDefaultsFileHelpers;

void VerifyExecution(const TCHAR* Source, int32 Expected, bool bRoundTrip)
{
	FNativeDefaultsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	const auto* Session = Builder.GetCompilationSession(); REQUIRE(Session != nullptr);
	asCASTProjection Projection; FString Error;
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
	TArray<uint8> ASTBytes; asCASTProjection DecodedAST;
	CHECK(asCASTCodec::Encode(Projection, ASTBytes) == asEASTCodecStatus::Succeeded);
	CHECK(asCASTCodec::Decode(ASTBytes, DecodedAST) == asEASTCodecStatus::Succeeded);
	CHECK(Projection.Equals(DecodedAST));
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(DecodedAST.ValidateIdentities(Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), Error)); }
	auto Emitted = EmitFromSession(Builder); CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	CHECK(bool(Emitted.Image));
	if (bRoundTrip)
	{
		TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
		CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
		CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
		Emitted.Image = MoveTemp(Decoded);
	}
	auto* Run = FindSourceFunction(Builder, "Run"); REQUIRE(Run != nullptr);
	FNativeEngineOwner Engine; CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	CHECK(Context->Prepare(Run) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == Expected);
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeDefaults.FloatingDefaultsKeepTheirWidthsAndLiteralPrecisionAcrossSerialization", "[SourceExecution][VMSourceNativeDefaults]")
{
 VerifyExecution(TEXT("int Run() { return ValidateFloatingDefaults(); }"),1,true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeDefaults.NativeLiteralDefaultsExecute", "[SourceExecution][VMSourceNativeDefaults]")
{
 VerifyExecution(TEXT("int Run() { return ReadDefaults(); }"), 1017, false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeDefaults.SerializedNativeDefaultsExecute", "[SourceExecution][VMSourceNativeDefaults]")
{
 VerifyExecution(TEXT("int Run() { return ReadDefaults(); }"), 1017, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeDefaults.NamedArgumentsKeepDefaultAndAuthoredPositionsDistinct", "[SourceExecution][VMSourceNativeDefaults]")
{
 VerifyExecution(TEXT("int Run() { return ReadDefaults(Enabled:false); }"), 17, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeDefaults.ExplicitArgumentsOverrideNativeDefaults", "[SourceExecution][VMSourceNativeDefaults]")
{
 VerifyExecution(TEXT("int Run() { return ReadDefaults(5, false); }"), 5, false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeDefaults.ImplicitNativeConstructorRetainsItsTargetAcrossSerialization", "[SourceExecution][VMSourceNativeDefaults]")
{
 VerifyExecution(TEXT("int Run() { return ReadNumber(23); }"), 23, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeDefaults.ExplicitOnlyNativeConstructorDoesNotConvertArguments", "[SourceExecution][VMSourceNativeDefaults]")
{
	FNativeDefaultsHost Host; CHECK(Host.Initialize("17", false));
	FSourceExecutionInput Input(TEXT("int Run() { return ReadNumber(23); }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); CHECK_FALSE(Builder.RunThrough());
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeDefaults.UnsupportedNativeDefaultIsRejected", "[SourceExecution][VMSourceNativeDefaults]")
{
	FNativeDefaultsHost Host; CHECK(Host.Initialize("MissingDefault()"));
	FSourceExecutionInput Input(TEXT("int Run() { return ReadDefaults(); }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); CHECK_FALSE(Builder.RunThrough());
	CHECK(DescribeBuilderFailure(Builder).Contains(TEXT("unsupported-default")));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeDefaults.SerializedDefaultFormalCoordinateIsAuthenticated", "[SourceExecution][VMSourceNativeDefaults]")
{
	FNativeDefaultsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { return ReadDefaults(); }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	const auto* Session = Builder.GetCompilationSession(); REQUIRE(Session != nullptr);
	asCASTProjection Projection; FString Error;
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
	bool bFound = false;
	for (const auto& Record : Projection.GetRecords())
	{
		const auto* Default = Record.TryGetPayload<asSASTDefaultArgumentPayload>();
		if (!Default || Default->NativeParameterIndex < 0) continue;
		CHECK(Record.CrossReferences.Num() == 1);
		CHECK(Record.CrossReferences[0].Kind == asEASTCrossReferenceKind::NativeDefaultFunction);
		CHECK(Record.CrossReferences[0].StableIdentity == Host.Function->GetStableKey());
		// Tamper a decoded coordinate without changing its authenticated owner.
		auto& Changed = const_cast<asSASTProjectionRecord&>(Record);
		Changed.Payload.Set<asSASTDefaultArgumentPayload>(asSASTDefaultArgumentPayload{999});
		bFound = true; break;
	}
	CHECK(bFound);
	TArray<uint8> Bytes; asCASTProjection Decoded;
	CHECK(asCASTCodec::Encode(Projection, Bytes) == asEASTCodecStatus::Succeeded);
	CHECK(asCASTCodec::Decode(Bytes, Decoded) == asEASTCodecStatus::Succeeded);
	CHECK_FALSE(Decoded.ValidateIdentities(Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), Error));
	Bytes[4] = 9; Bytes[5] = 0;
	asCASTProjection Old;
	CHECK(asCASTCodec::Decode(Bytes, Old) == asEASTCodecStatus::IncompatibleVersion);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeDefaults.SerializedDefaultOwnerMustMatchItsCallTarget", "[SourceExecution][VMSourceNativeDefaults]")
{
	FNativeDefaultsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { return ReadDefaults(); }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool Built = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(Built); }
	const auto* Session = Builder.GetCompilationSession(); REQUIRE(Session != nullptr);
	asCASTProjection Projection; FString Error;
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
	bool Changed = false;
	for (const auto& Record : Projection.GetRecords())
	{
		const auto* Default = Record.TryGetPayload<asSASTDefaultArgumentPayload>();
		if (!Default || Default->NativeParameterIndex != 0) continue;
		auto& Mutable = const_cast<asSASTProjectionRecord&>(Record);
		CHECK(Mutable.CrossReferences.Num() == 1);
		Mutable.CrossReferences[0].StableIdentity = Host.Alternate->GetStableKey();
		Changed = true; break;
	}
	CHECK(Changed);
	TArray<uint8> Bytes; asCASTProjection Decoded;
	CHECK(asCASTCodec::Encode(Projection, Bytes) == asEASTCodecStatus::Succeeded);
	CHECK(asCASTCodec::Decode(Bytes, Decoded) == asEASTCodecStatus::Succeeded);
	CHECK_FALSE(Decoded.ValidateIdentities(Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), Error));
}
}

