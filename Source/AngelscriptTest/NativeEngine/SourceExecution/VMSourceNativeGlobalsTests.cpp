#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_property.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	void ReadNullableNativeObject(asIScriptGeneric* Call) { Call->SetReturnDWord(Call->GetArgObject(0) ? 0 : 73); }
	void WriteNativeObject(asIScriptGeneric*) {}
	void ReadGlobalNativeValue(asIScriptGeneric* Call) { Call->SetReturnDWord(*static_cast<const int32*>(Call->GetArgAddress(0))); }
	struct FNativeGlobalsHost
	{
		FDetachedDefinitionFixture Fixture;
		asCDefinitionGraphLease Graph;
		asCGlobalProperty* Answer = nullptr;
		asCGlobalProperty* OtherAnswer = nullptr;
		asCGlobalProperty* Number = nullptr;
		asCGlobalProperty* Counter = nullptr;
		int32 AnswerStorage = 17, OtherStorage = 100, NumberStorage = 23, CounterStorage = 5;
		asCGlobalProperty* DefineGlobal(const char* Name, const char* Namespace, const asCDataType& Type)
		{
			auto& Registry = Fixture.Context->GetIdentityRegistry();
			asSStableKey Owner;
			TArray<FString> Parts; FString(UTF8_TO_TCHAR(Namespace)).ParseIntoArray(Parts, TEXT("::"), true);
			for (const FString& Part : Parts)
			{
				asSDeclarationIdentityDescriptor Space; Space.StableScope = Fixture.Scope;
				Space.Kind = asEDeclarationIdentityKind::Namespace; Space.Name = Part; Space.Owner = Owner;
				if (Registry.InternDeclaration(Space, Owner) != asETypeIdentityStatus::Succeeded) return nullptr;
			}
			asSDeclarationIdentityDescriptor Declaration; Declaration.StableScope = Fixture.Scope;
			Declaration.Kind = asEDeclarationIdentityKind::GlobalVariable; Declaration.Name = UTF8_TO_TCHAR(Name); Declaration.Owner = Owner;
			asSStableTypeUseDescriptor Use;
			if (Type.GetTypeInfo()) { Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Type.GetTypeInfo()->GetStableKey(); }
			else { Use.Kind = asETypeUseKind::Primitive; Use.Primitive = asEPrimitiveType::Int32; }
			if (Type.IsReadOnly()) Use.Qualifiers = asETypeUseQualifiers::Const;
			asSStableKey Key, TypeKey; asCGlobalProperty* Result = nullptr;
			if (Registry.InternDeclaration(Declaration, Key) != asETypeIdentityStatus::Succeeded
				|| Registry.InternTypeUse(Use, TypeKey) != asETypeIdentityStatus::Succeeded
				|| Fixture.Set->CreateNativeGlobalProperty(Key, TypeKey, Name, Namespace, Type, Result) != asEDefinitionResult::Succeeded) return nullptr;
			return Result;
		}
		bool Initialize()
		{
			asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
			Fixture.Set = asCDefinitions::Create(Options); Fixture.Scope = TEXT("vm-source-native-globals");
			auto* Type = Fixture.DefineType(TEXT("NativeGlobalValue"), TEXT(""), asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS);
			if (!Type || Fixture.Set->SetNativeLayout(*Type, sizeof(int32), alignof(int32)) != asEDefinitionResult::Succeeded) return false;
			auto* Object = Fixture.DefineType(TEXT("NativeGlobalObject"), TEXT(""), asOBJ_REF | asOBJ_NOCOUNT | asOBJ_IMPLICIT_HANDLE);
			if (!Object || Fixture.Set->SetNativeLayout(*Object, sizeof(void*), alignof(void*)) != asEDefinitionResult::Succeeded) return false;
			asSDefinitionParameter ObjectParameter; ObjectParameter.Name = "Object"; ObjectParameter.Type = asCDataType::CreateType(Object, false); ObjectParameter.Type.MakeHandle(true);
			auto* ReadObject = Fixture.DefineFunction(TEXT("ReadNullableObject"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&ObjectParameter, 1));
			ObjectParameter.Type.MakeReference(true); ObjectParameter.Flags = asTM_OUTREF;
			auto* WriteObject = Fixture.DefineFunction(TEXT("WriteObject"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), MakeArrayView(&ObjectParameter, 1));
			if (!ReadObject || !WriteObject
				|| Fixture.Set->BindNativeFunction(*ReadObject, asFUNCTION(ReadNullableNativeObject), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| Fixture.Set->BindNativeFunction(*WriteObject, asFUNCTION(WriteNativeObject), asCALL_GENERIC) != asEDefinitionResult::Succeeded) return false;
			Answer = DefineGlobal("Answer", "Native", Fixture.Set->Primitive(ttInt, true));
			OtherAnswer = DefineGlobal("Answer", "Other", Fixture.Set->Primitive(ttInt, true));
			Number = DefineGlobal("Number", "Native", asCDataType::CreateType(Type, true));
			Counter = DefineGlobal("Counter", "Native", Fixture.Set->Primitive(ttInt));
			asSDefinitionParameter Value; Value.Name = "Value"; Value.Type = asCDataType::CreateType(Type, true);
			Value.Type.MakeReference(true); Value.Flags = asTM_INREF;
			auto* Read = Fixture.DefineFunction(TEXT("ReadNumber"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Value, 1));
			if (!Answer || !OtherAnswer || !Number || !Counter || !Read
				|| Fixture.Set->BindNativeFunction(*Read, asFUNCTION(ReadGlobalNativeValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| !Fixture.FinalizeAndFreeze()) return false;
			Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set)); return bool(Graph);
		}
		bool Bind(asCScriptEngine& Engine)
		{
			return Engine.InjectDefinitions(*Graph) == asERegistrationResult::Succeeded
				&& Engine.BindGlobalStorage(Answer->GetStableKey(), &AnswerStorage) == asEByteCodeLinkStatus::Succeeded
				&& Engine.BindGlobalStorage(OtherAnswer->GetStableKey(), &OtherStorage) == asEByteCodeLinkStatus::Succeeded
				&& Engine.BindGlobalStorage(Number->GetStableKey(), &NumberStorage) == asEByteCodeLinkStatus::Succeeded
				&& Engine.BindGlobalStorage(Counter->GetStableKey(), &CounterStorage) == asEByteCodeLinkStatus::Succeeded;
		}
	};
}

TEST_CLASS_WITH_FLAGS(VMSourceNativeGlobals, "Angelscript.UnitTest.NativeEngine.SourceExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	void VerifyExecution(const TCHAR* Source, int32 Expected, bool bRoundTrip = false, int32 ExpectedCounter = 5)
	{
		FNativeGlobalsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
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
		FNativeEngineOwner Engine; ASSERT_THAT(IsTrue(Host.Bind(*Engine.Ptr)));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
		auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
		ASSERT_THAT(AreEqual(0, Context->Prepare(Run)));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(Expected, static_cast<int32>(Context->GetReturnDWord())));
		ASSERT_THAT(AreEqual(ExpectedCounter, Host.CounterStorage, TEXT("Writes reach the host cell; reads leave it intact")));
	}
	TEST_METHOD(NativeScalarReadExecutes) { VerifyExecution(TEXT("int Run() { return Native::Answer; }"), 17); }
	TEST_METHOD(SerializedGlobalsKeepTheirNamespaces) { VerifyExecution(TEXT("int Run() { return Native::Answer + Other::Answer; }"), 117, true); }
	TEST_METHOD(SourceDefaultReadsNativeScalar) { VerifyExecution(TEXT("int Read(int Value = Native::Answer) { return Value; } int Run() { return Read(); }"), 17, true); }
	TEST_METHOD(EnclosingNamespaceFindsNativeGlobal) { VerifyExecution(TEXT("namespace Native { int Read() { return Answer; } } int Run() { return Native::Read(); }"), 17); }
	TEST_METHOD(LocalDeclarationShadowsNativeGlobal) { VerifyExecution(TEXT("namespace Native { int Read() { int Answer = 31; return Answer; } } int Run() { return Native::Read(); }"), 31); }
	TEST_METHOD(NativeValueGlobalPassesByReference) { VerifyExecution(TEXT("int Run() { return ReadNumber(Native::Number); }"), 23, true); }
	TEST_METHOD(SourceDefaultReadsNativeValue) { VerifyExecution(TEXT("int Read(const NativeGlobalValue& Value = Native::Number) { return ReadNumber(Value); } int Run() { return Read(); }"), 23, true); }
	TEST_METHOD(MutableNativeGlobalUpdatesHostStorage) { VerifyExecution(TEXT("int Run() { ++Native::Counter; Native::Counter += 2; return Native::Counter; }"), 8, true, 8); }
	TEST_METHOD(MutableNativeGlobalAssignmentPersists) { VerifyExecution(TEXT("int Run() { Native::Counter = 9; return Native::Counter; }"), 9, true, 9); }
	TEST_METHOD(NativeNamespacePrecedesOuterSourceGlobal) { VerifyExecution(TEXT("int Answer; namespace Native { int Read() { return Answer; } } int Run() { Answer = 31; return Native::Read(); }"), 17); }
	TEST_METHOD(ExplicitGlobalQualificationBypassesLocals) { VerifyExecution(TEXT("namespace Native { int Read() { int Answer = 31; return ::Native::Answer + Answer; } } int Run() { return Native::Read(); }"), 48, true); }
	TEST_METHOD(MutableNativeGlobalBindsToSourceReference) { VerifyExecution(TEXT("void Change(int&inout Value) { Value += 7; } int Run() { Change(Native::Counter); return Native::Counter; }"), 12, true, 12); }
	TEST_METHOD(MissingStorageRejectsLinking)
	{
		FNativeGlobalsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(TEXT("int Run() { return Native::Answer; }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		auto Emitted = EmitFromSession(Builder); ASSERT_THAT(IsTrue(bool(Emitted.Image)));
		FNativeEngineOwner Engine; ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Host.Graph)));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(IsTrue(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded));
		ASSERT_THAT(IsNull(Snapshot));
	}
	TEST_METHOD(SerializedGlobalReferenceRejectsFunctionIdentity)
	{
		FNativeGlobalsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(TEXT("int Run() { return Native::Answer; }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session));
		asCASTProjection Projection; FString Error;
		ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
		bool bChanged = false;
		for (const auto& Record : Projection.GetRecords())
			for (const auto& Reference : Record.CrossReferences)
				if (Reference.Kind == asEASTCrossReferenceKind::GlobalVariable)
				{
					const_cast<asSASTProjectedCrossReference&>(Reference).StableIdentity = Host.Graph->GetFunctions()[0]->GetStableKey();
					bChanged = true;
				}
		ASSERT_THAT(IsTrue(bChanged));
		TArray<uint8> Bytes; asCASTProjection Decoded;
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, Bytes)));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(Bytes, Decoded)));
		ASSERT_THAT(IsFalse(Decoded.ValidateIdentities(Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), Error)));
		Bytes[4] = 10; Bytes[5] = 0;
		asCASTProjection Old;
		ASSERT_THAT(AreEqual(asEASTCodecStatus::IncompatibleVersion, asCASTCodec::Decode(Bytes, Old)));
	}
	TEST_METHOD(OwnedNativeValueIsBoundBeforeAutomaticLinking)
	{
		FNativeGlobalsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(TEXT("const NativeGlobalValue Cached; int Run() { return ReadNumber(Cached); }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		auto* Global = Builder.GetDefinitions()->GetGlobals()[0]; auto* Run = FindSourceFunction(Builder, "Run"); ASSERT_THAT(IsNotNull(Run));
		ASSERT_THAT(IsNull(Global->GetAddressOfValue()));
		FNativeEngineOwner Engine; ASSERT_THAT(IsTrue(Host.Bind(*Engine.Ptr)));
		TMap<asSStableKey, std::shared_ptr<void>> Storage; Storage.Add(Global->GetStableKey(), std::make_shared<int32>(47));
		asCEngineCompileRegistration Registration(*Engine.Ptr, MoveTemp(Storage));
		TArray<TUniquePtr<asCDefinitions>> Units; Units.Add(Builder.TakeDefinitions());
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Registration.Register(MoveTemp(Units), *Builder.GetCompileOutput())));
		auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); };
		ASSERT_THAT(AreEqual(0, Context->Prepare(Run))); ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(47, static_cast<int32>(Context->GetReturnDWord())));
		ASSERT_THAT(IsNull(Global->GetAddressOfValue(), TEXT("Runtime storage never migrates into frozen declarations")));
	}
	TEST_METHOD(SnapshotRetainsOwnedNativeCellAfterEngineRetirement)
	{
		FNativeGlobalsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(TEXT("const NativeGlobalValue Cached; int Run() { return ReadNumber(Cached); }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		auto* Definitions = Builder.GetDefinitions(); const auto Key = Definitions->GetGlobals()[0]->GetStableKey();
		auto* Run = FindSourceFunction(Builder, "Run"); ASSERT_THAT(IsNotNull(Run)); const auto FunctionKey = Run->GetStableKey();
		FNativeEngineOwner Engine; ASSERT_THAT(IsTrue(Host.Bind(*Engine.Ptr)));
		std::weak_ptr<void> Lifetime;
		{
			auto Cell = std::make_shared<int32>(59); Lifetime = Cell;
			TMap<asSStableKey, std::shared_ptr<void>> Storage; Storage.Add(Key, MoveTemp(Cell));
			asCEngineCompileRegistration Registration(*Engine.Ptr, MoveTemp(Storage));
			TArray<TUniquePtr<asCDefinitions>> Units; Units.Add(Builder.TakeDefinitions());
			ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Registration.Register(MoveTemp(Units), *Builder.GetCompileOutput())));
		}
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(IsNotNull(Engine.Ptr->AcquirePublishedExecutable(FunctionKey, Snapshot))); ASSERT_THAT(IsNotNull(Snapshot));
		asCDefinitions* Sets[] = {Definitions}; Engine.Ptr->RetireDefinitionSets(MakeArrayView(Sets));
		ASSERT_THAT(IsNull(Engine.Ptr->FindBoundGlobalStorage(Key)));
		Engine.Ptr->ShutDownAndRelease(); Engine.Ptr = nullptr;
		ASSERT_THAT(IsFalse(Lifetime.expired()));
		Snapshot->Release(); ASSERT_THAT(IsTrue(Lifetime.expired()));
	}
	TEST_METHOD(OwnedCellForAnUnsubmittedGlobalRejectsRegistration)
	{
		FNativeGlobalsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(TEXT("int Run() { return 3; }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		FNativeEngineOwner Engine; ASSERT_THAT(IsTrue(Host.Bind(*Engine.Ptr)));
		TMap<asSStableKey, std::shared_ptr<void>> Storage; Storage.Add(Host.Answer->GetStableKey(), std::make_shared<int32>(83));
		asCEngineCompileRegistration Registration(*Engine.Ptr, MoveTemp(Storage));
		auto* Run = FindSourceFunction(Builder, "Run"); ASSERT_THAT(IsNotNull(Run)); const auto FunctionKey = Run->GetStableKey();
		TArray<TUniquePtr<asCDefinitions>> Units; Units.Add(Builder.TakeDefinitions());
		ASSERT_THAT(AreEqual(asERegistrationResult::InvalidArgument, Registration.Register(MoveTemp(Units), *Builder.GetCompileOutput())));
		ASSERT_THAT(IsNull(Engine.Ptr->FindFunction(FunctionKey)));
	}
	TEST_METHOD(NullLiteralReachesNativeHandleParameter) { VerifyExecution(TEXT("int Run() { return ReadNullableObject(nullptr); }"), 73, true); }
	TEST_METHOD(NullLiteralCannotBindToNativeOutputReference)
	{
		FNativeGlobalsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(TEXT("int Run() { WriteObject(nullptr); return 0; }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); ASSERT_THAT(IsFalse(Builder.RunThrough()));
	}
	TEST_METHOD(ConstNativeGlobalRejectsAssignment)
	{
		FNativeGlobalsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(TEXT("int Run() { Native::Answer = 9; return 0; }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); ASSERT_THAT(IsFalse(Builder.RunThrough()));
		ASSERT_THAT(IsTrue(DescribeBuilderFailure(Builder).Contains(TEXT("assignment-requires-modifiable-lvalue"))));
	}
};
#endif
