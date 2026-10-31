#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_typeinfo.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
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

TEST_CLASS_WITH_FLAGS(VMSourceNativeEnums, "Angelscript.UnitTest.NativeEngine.SourceExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	void VerifyExecution(const TCHAR* Source, int32 Expected, const char* NativeDefault = nullptr)
	{
		FNativeEnumsHost Host; ASSERT_THAT(IsTrue(Host.Initialize(NativeDefault)));
		FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
		const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session));
		asCASTProjection Projection, DecodedAST; FString Error; TArray<uint8> ASTBytes;
		ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, ASTBytes)));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(ASTBytes, DecodedAST)));
		ASSERT_THAT(IsTrue(Projection.Equals(DecodedAST)));
		ASSERT_THAT(IsTrue(DecodedAST.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error), *Error));
		auto Emitted = EmitFromSession(Builder); ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status));
		ASSERT_THAT(IsTrue(bool(Emitted.Image))); TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
		ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes)));
		ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Decode(Bytes, Decoded))); Emitted.Image = MoveTemp(Decoded);
		auto* Run = FindSourceFunction(Builder, "Run"); ASSERT_THAT(IsNotNull(Run)); FNativeEngineOwner Engine;
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Host.Graph)));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
		asCExecutableSnapshot* Snapshot = nullptr; ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
		auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
		ASSERT_THAT(AreEqual(0, Context->Prepare(Run))); ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(Expected, static_cast<int32>(Context->GetReturnDWord())));
	}
	void VerifyRejected(const TCHAR* Source, const char* NativeDefault = nullptr)
	{
		FNativeEnumsHost Host; ASSERT_THAT(IsTrue(Host.Initialize(NativeDefault)));
		FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsFalse(Builder.RunThrough()));
	}
	TEST_METHOD(ScopedEnumConstantReachesItsNativeParameter) { VerifyExecution(TEXT("int Run() { return Native::ReadMode(Native::Mode::Active); }"), 113); }
	TEST_METHOD(NegativeEnumConstantKeepsItsSignedValue) { VerifyExecution(TEXT("int Run() { return Native::ReadMode(Native::Mode::Quiet); }"), 93); }
	TEST_METHOD(LexicalNamespaceAndExplicitGlobalQualificationResolveTheEnum)
	{
		VerifyExecution(TEXT("namespace Native { int Read() { int Active = 31; return Native::ReadMode(Mode::Active) + Native::ReadMode(::Native::Mode::Quiet) + Active; } } int Run() { return Native::Read(); }"), 237);
	}
	TEST_METHOD(SourceDefaultUsesTheNativeEnumConstant) { VerifyExecution(TEXT("int Read(Native::Mode Mode = Native::Mode::Active) { return Native::ReadMode(Mode); } int Run() { return Read(); }"), 113); }
	TEST_METHOD(UnknownEnumeratorIsRejected) { VerifyRejected(TEXT("int Run() { return Native::ReadMode(Native::Mode::Missing); }")); }
	TEST_METHOD(EnumConstantsAreNotWritable) { VerifyRejected(TEXT("int Run() { Native::Mode::Active = Native::Mode::Quiet; return 0; }")); }
	TEST_METHOD(DifferentEnumDoesNotBindToTheNativeParameter) { VerifyRejected(TEXT("int Run() { return Native::ReadMode(Other::Mode::Active); }")); }
	TEST_METHOD(NativeScopedEnumDefaultExecutesAcrossSerialization) { VerifyExecution(TEXT("int Run() { return Native::ReadMode(); }"), 113, "Native::Mode::Active"); }
	TEST_METHOD(NativeEnumDefaultResolvesWithinFunctionNamespace) { VerifyExecution(TEXT("int Run() { return Native::ReadMode(); }"), 93, "Mode::Quiet"); }
	TEST_METHOD(NativeEnumDefaultAllowsExplicitGlobalQualification) { VerifyExecution(TEXT("int Run() { return Native::ReadMode(); }"), 113, "::Native::Mode::Active"); }
	TEST_METHOD(OtherEnumDefaultWithSameNameAndValueIsRejected) { VerifyRejected(TEXT("int Run() { return Native::ReadMode(); }"), "Other::Mode::Active"); }
	TEST_METHOD(UnknownNativeEnumeratorDefaultIsRejected) { VerifyRejected(TEXT("int Run() { return Native::ReadMode(); }"), "Native::Mode::Missing"); }
	TEST_METHOD(SerializedEnumReferenceRejectsFunctionIdentity)
	{
		FNativeEnumsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(TEXT("int Run() { return Native::ReadMode(Native::Mode::Active); }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session)); asCASTProjection Projection; FString Error;
		ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
		TArray<uint8> Bytes; asCASTProjection Decoded;
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, Bytes)));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(Bytes, Decoded)));
		bool bChanged = false;
		for (const auto& Record : Decoded.GetRecords()) for (const auto& Reference : Record.CrossReferences)
		{
			asSDeclarationIdentityDescriptor Declaration;
			if (Reference.LocalIndex == 0 && Host.Fixture.Context->GetIdentityRegistry().ResolveDeclaration(Reference.StableIdentity, Declaration) == asETypeIdentityStatus::Succeeded
				&& Declaration.Kind == asEDeclarationIdentityKind::EnumConstant)
			{ const_cast<asSASTProjectedCrossReference&>(Reference).StableIdentity = Host.Read->GetStableKey(); bChanged = true; }
		}
		ASSERT_THAT(IsTrue(bChanged)); ASSERT_THAT(IsFalse(Decoded.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error)));
	}
};
#endif
