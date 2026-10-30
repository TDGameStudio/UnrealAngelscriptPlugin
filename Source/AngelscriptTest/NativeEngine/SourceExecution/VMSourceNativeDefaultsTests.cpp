#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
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

TEST_CLASS_WITH_FLAGS(VMSourceNativeDefaults, "Angelscript.UnitTest.NativeEngine.SourceExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	void VerifyExecution(const TCHAR* Source, int32 Expected, bool bRoundTrip)
	{
		FNativeDefaultsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session));
		asCASTProjection Projection; FString Error;
		ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
		TArray<uint8> ASTBytes; asCASTProjection DecodedAST;
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, ASTBytes)));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(ASTBytes, DecodedAST)));
		ASSERT_THAT(IsTrue(Projection.Equals(DecodedAST)));
		ASSERT_THAT(IsTrue(DecodedAST.ValidateIdentities(Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), Error), *Error));
		auto Emitted = EmitFromSession(Builder); ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status));
		ASSERT_THAT(IsTrue(bool(Emitted.Image)));
		if (bRoundTrip)
		{
			TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
			ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes)));
			ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Decode(Bytes, Decoded)));
			Emitted.Image = MoveTemp(Decoded);
		}
		auto* Run = FindSourceFunction(Builder, "Run"); ASSERT_THAT(IsNotNull(Run));
		FNativeEngineOwner Engine; ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Host.Graph)));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
		auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
		ASSERT_THAT(AreEqual(0, Context->Prepare(Run)));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(Expected, static_cast<int32>(Context->GetReturnDWord())));
	}
	TEST_METHOD(FloatingDefaultsKeepTheirWidthsAndLiteralPrecisionAcrossSerialization) { VerifyExecution(TEXT("int Run() { return ValidateFloatingDefaults(); }"),1,true); }
	TEST_METHOD(NativeLiteralDefaultsExecute) { VerifyExecution(TEXT("int Run() { return ReadDefaults(); }"), 1017, false); }
	TEST_METHOD(SerializedNativeDefaultsExecute) { VerifyExecution(TEXT("int Run() { return ReadDefaults(); }"), 1017, true); }
	TEST_METHOD(NamedArgumentsKeepDefaultAndAuthoredPositionsDistinct) { VerifyExecution(TEXT("int Run() { return ReadDefaults(Enabled:false); }"), 17, true); }
	TEST_METHOD(ExplicitArgumentsOverrideNativeDefaults) { VerifyExecution(TEXT("int Run() { return ReadDefaults(5, false); }"), 5, false); }
	TEST_METHOD(ImplicitNativeConstructorRetainsItsTargetAcrossSerialization) { VerifyExecution(TEXT("int Run() { return ReadNumber(23); }"), 23, true); }
	TEST_METHOD(ExplicitOnlyNativeConstructorDoesNotConvertArguments)
	{
		FNativeDefaultsHost Host; ASSERT_THAT(IsTrue(Host.Initialize("17", false)));
		FSourceExecutionInput Input(TEXT("int Run() { return ReadNumber(23); }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); ASSERT_THAT(IsFalse(Builder.RunThrough()));
	}
	TEST_METHOD(UnsupportedNativeDefaultIsRejected)
	{
		FNativeDefaultsHost Host; ASSERT_THAT(IsTrue(Host.Initialize("MissingDefault()")));
		FSourceExecutionInput Input(TEXT("int Run() { return ReadDefaults(); }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); ASSERT_THAT(IsFalse(Builder.RunThrough()));
		ASSERT_THAT(IsTrue(DescribeBuilderFailure(Builder).Contains(TEXT("unsupported-default"))));
	}
	TEST_METHOD(SerializedDefaultFormalCoordinateIsAuthenticated)
	{
		FNativeDefaultsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(TEXT("int Run() { return ReadDefaults(); }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session));
		asCASTProjection Projection; FString Error;
		ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
		bool bFound = false;
		for (const auto& Record : Projection.GetRecords())
		{
			const auto* Default = Record.TryGetPayload<asSASTDefaultArgumentPayload>();
			if (!Default || Default->NativeParameterIndex < 0) continue;
			ASSERT_THAT(AreEqual(1, Record.CrossReferences.Num()));
			ASSERT_THAT(AreEqual(asEASTCrossReferenceKind::NativeDefaultFunction, Record.CrossReferences[0].Kind));
			ASSERT_THAT(IsTrue(Record.CrossReferences[0].StableIdentity == Host.Function->GetStableKey()));
			// Tamper a decoded coordinate without changing its authenticated owner.
			auto& Changed = const_cast<asSASTProjectionRecord&>(Record);
			Changed.Payload.Set<asSASTDefaultArgumentPayload>(asSASTDefaultArgumentPayload{999});
			bFound = true; break;
		}
		ASSERT_THAT(IsTrue(bFound));
		TArray<uint8> Bytes; asCASTProjection Decoded;
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, Bytes)));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(Bytes, Decoded)));
		ASSERT_THAT(IsFalse(Decoded.ValidateIdentities(Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), Error)));
		Bytes[4] = 9; Bytes[5] = 0;
		asCASTProjection Old;
		ASSERT_THAT(AreEqual(asEASTCodecStatus::IncompatibleVersion, asCASTCodec::Decode(Bytes, Old)));
	}
	TEST_METHOD(SerializedDefaultOwnerMustMatchItsCallTarget)
	{
		FNativeDefaultsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(TEXT("int Run() { return ReadDefaults(); }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool Built = Builder.RunThrough(); ASSERT_THAT(IsTrue(Built, *DescribeBuilderFailure(Builder)));
		const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session));
		asCASTProjection Projection; FString Error;
		ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
		bool Changed = false;
		for (const auto& Record : Projection.GetRecords())
		{
			const auto* Default = Record.TryGetPayload<asSASTDefaultArgumentPayload>();
			if (!Default || Default->NativeParameterIndex != 0) continue;
			auto& Mutable = const_cast<asSASTProjectionRecord&>(Record);
			ASSERT_THAT(AreEqual(1, Mutable.CrossReferences.Num()));
			Mutable.CrossReferences[0].StableIdentity = Host.Alternate->GetStableKey();
			Changed = true; break;
		}
		ASSERT_THAT(IsTrue(Changed));
		TArray<uint8> Bytes; asCASTProjection Decoded;
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, Bytes)));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(Bytes, Decoded)));
		ASSERT_THAT(IsFalse(Decoded.ValidateIdentities(Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), Error)));
	}
};
#endif
