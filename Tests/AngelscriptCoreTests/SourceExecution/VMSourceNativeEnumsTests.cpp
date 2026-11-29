#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_typeinfo.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"


namespace VMSourceNativeEnumsFileHelpers
{
	void ReadNativeEnum(asIScriptGeneric* Call) { Call->SetReturnDWord(static_cast<int32>(Call->GetArgDWord(0)) + 100); }
	struct FNativeEnumsHost
	{
		FDetachedDefinitionFixture Fixture;
		asCDefinitionGraphLease Graph;
		asCScriptFunction* Read = nullptr;
		bool Initialize(const char* NativeDefault = nullptr)
		{
			asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
			Fixture.Set = asCDefinitions::Create(Options); Fixture.Scope = TEXT("vm-source-native-enums");
			if (!Fixture.BindContext()) return false;
			asCEnumType* Mode = nullptr;
			for (const TCHAR* Namespace : {TEXT("Native"), TEXT("Other")})
			{
				asSNominalTypeDescriptor Descriptor; Descriptor.StableScope = Fixture.Scope;
				Descriptor.Kind = asETypeDeclKind::Enum; Descriptor.Name = TEXT("Mode"); Descriptor.NamespacePath.Add(Namespace);
				asSStableKey Key; asCEnumType* Enum = nullptr;
				const auto Space = StringCast<ANSICHAR>(Namespace);
				if (Fixture.Context->GetIdentityRegistry().InternNominalType(Descriptor, Key) != asETypeIdentityStatus::Succeeded
					|| Fixture.Set->CreateEnumType(Key, "Mode", Space.Get(), Enum) != asEDefinitionResult::Succeeded
					|| Fixture.Set->AddEnumValue(*Enum, "Active", 13) != asEDefinitionResult::Succeeded
					|| Fixture.Set->AddEnumValue(*Enum, "Quiet", -7) != asEDefinitionResult::Succeeded) return false;
				if (FString(Namespace) == TEXT("Native")) Mode = Enum;
			}
			asSDefinitionParameter Parameter; Parameter.Name = "Mode"; Parameter.Type = asCDataType::CreateType(Mode, false); Parameter.DefaultArgument = NativeDefault;
			Read = Fixture.DefineFunction(TEXT("ReadMode"), TEXT("Native"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Parameter, 1));
			if (!Read || Fixture.Set->BindNativeFunction(*Read, asFUNCTION(ReadNativeEnum), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| !Fixture.FinalizeAndFreeze()) return false;
			Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set)); return bool(Graph);
		}
	};
}

namespace VMSourceNativeEnumsTestHelpers
{
using namespace VMSourceNativeEnumsFileHelpers;

void VerifyExecution(const TCHAR* Source, int32 Expected, const char* NativeDefault = nullptr)
{
	FNativeEnumsHost Host; CHECK(Host.Initialize(NativeDefault));
	FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
	const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	const auto* Session = Builder.GetCompilationSession(); REQUIRE(Session != nullptr);
	asCASTProjection Projection, DecodedAST; FString Error; TArray<uint8> ASTBytes;
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
	CHECK(asCASTCodec::Encode(Projection, ASTBytes) == asEASTCodecStatus::Succeeded);
	CHECK(asCASTCodec::Decode(ASTBytes, DecodedAST) == asEASTCodecStatus::Succeeded);
	CHECK(Projection.Equals(DecodedAST));
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(DecodedAST.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error)); }
	auto Emitted = EmitFromSession(Builder); CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	CHECK(bool(Emitted.Image)); TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded); Emitted.Image = MoveTemp(Decoded);
	auto* Run = FindSourceFunction(Builder, "Run"); REQUIRE(Run != nullptr); FNativeEngineOwner Engine;
	CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr; CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	CHECK(Context->Prepare(Run) == 0); CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == Expected);
}
void VerifyRejected(const TCHAR* Source, const char* NativeDefault = nullptr)
{
	FNativeEnumsHost Host; CHECK(Host.Initialize(NativeDefault));
	FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
	CHECK_FALSE(Builder.RunThrough());
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.ScopedEnumConstantReachesItsNativeParameter", "[SourceExecution][VMSourceNativeEnums]")
{
 VerifyExecution(TEXT("int Run() { return Native::ReadMode(Native::Mode::Active); }"), 113);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.NegativeEnumConstantKeepsItsSignedValue", "[SourceExecution][VMSourceNativeEnums]")
{
 VerifyExecution(TEXT("int Run() { return Native::ReadMode(Native::Mode::Quiet); }"), 93);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.LexicalNamespaceAndExplicitGlobalQualificationResolveTheEnum", "[SourceExecution][VMSourceNativeEnums]")
{
	VerifyExecution(TEXT("namespace Native { int Read() { int Active = 31; return Native::ReadMode(Mode::Active) + Native::ReadMode(::Native::Mode::Quiet) + Active; } } int Run() { return Native::Read(); }"), 237);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.SourceDefaultUsesTheNativeEnumConstant", "[SourceExecution][VMSourceNativeEnums]")
{
 VerifyExecution(TEXT("int Read(Native::Mode Mode = Native::Mode::Active) { return Native::ReadMode(Mode); } int Run() { return Read(); }"), 113);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.UnknownEnumeratorIsRejected", "[SourceExecution][VMSourceNativeEnums]")
{
 VerifyRejected(TEXT("int Run() { return Native::ReadMode(Native::Mode::Missing); }"));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.EnumConstantsAreNotWritable", "[SourceExecution][VMSourceNativeEnums]")
{
 VerifyRejected(TEXT("int Run() { Native::Mode::Active = Native::Mode::Quiet; return 0; }"));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.DifferentEnumDoesNotBindToTheNativeParameter", "[SourceExecution][VMSourceNativeEnums]")
{
 VerifyRejected(TEXT("int Run() { return Native::ReadMode(Other::Mode::Active); }"));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.NativeScopedEnumDefaultExecutesAcrossSerialization", "[SourceExecution][VMSourceNativeEnums]")
{
 VerifyExecution(TEXT("int Run() { return Native::ReadMode(); }"), 113, "Native::Mode::Active");
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.NativeEnumDefaultResolvesWithinFunctionNamespace", "[SourceExecution][VMSourceNativeEnums]")
{
 VerifyExecution(TEXT("int Run() { return Native::ReadMode(); }"), 93, "Mode::Quiet");
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.NativeEnumDefaultAllowsExplicitGlobalQualification", "[SourceExecution][VMSourceNativeEnums]")
{
 VerifyExecution(TEXT("int Run() { return Native::ReadMode(); }"), 113, "::Native::Mode::Active");
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.OtherEnumDefaultWithSameNameAndValueIsRejected", "[SourceExecution][VMSourceNativeEnums]")
{
 VerifyRejected(TEXT("int Run() { return Native::ReadMode(); }"), "Other::Mode::Active");
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.UnknownNativeEnumeratorDefaultIsRejected", "[SourceExecution][VMSourceNativeEnums]")
{
 VerifyRejected(TEXT("int Run() { return Native::ReadMode(); }"), "Native::Mode::Missing");
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeEnums.SerializedEnumReferenceRejectsFunctionIdentity", "[SourceExecution][VMSourceNativeEnums]")
{
	FNativeEnumsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { return Native::ReadMode(Native::Mode::Active); }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	const auto* Session = Builder.GetCompilationSession(); REQUIRE(Session != nullptr); asCASTProjection Projection; FString Error;
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
	TArray<uint8> Bytes; asCASTProjection Decoded;
	CHECK(asCASTCodec::Encode(Projection, Bytes) == asEASTCodecStatus::Succeeded);
	CHECK(asCASTCodec::Decode(Bytes, Decoded) == asEASTCodecStatus::Succeeded);
	bool bChanged = false;
	for (const auto& Record : Decoded.GetRecords()) for (const auto& Reference : Record.CrossReferences)
	{
		asSDeclarationIdentityDescriptor Declaration;
		if (Reference.LocalIndex == 0 && Host.Fixture.Context->GetIdentityRegistry().ResolveDeclaration(Reference.StableIdentity, Declaration) == asETypeIdentityStatus::Succeeded
			&& Declaration.Kind == asEDeclarationIdentityKind::EnumConstant)
		{ const_cast<asSASTProjectedCrossReference&>(Reference).StableIdentity = Host.Read->GetStableKey(); bChanged = true; }
	}
	CHECK(bChanged); CHECK_FALSE(Decoded.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error));
}
}

