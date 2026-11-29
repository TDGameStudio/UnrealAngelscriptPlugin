#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_property.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"


namespace VMSourceNativeGlobalsFileHelpers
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

namespace VMSourceNativeGlobalsTestHelpers
{
using namespace VMSourceNativeGlobalsFileHelpers;

void VerifyExecution(const TCHAR* Source, int32 Expected, bool bRoundTrip = false, int32 ExpectedCounter = 5)
{
	FNativeGlobalsHost Host; CHECK(Host.Initialize());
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
	FNativeEngineOwner Engine; CHECK(Host.Bind(*Engine.Ptr));
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	CHECK(Context->Prepare(Run) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == Expected);
	{ INFO(TCHAR_TO_UTF8(TEXT("Writes reach the host cell; reads leave it intact"))); CHECK(Host.CounterStorage == ExpectedCounter); }
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.NativeScalarReadExecutes", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("int Run() { return Native::Answer; }"), 17);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.SerializedGlobalsKeepTheirNamespaces", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("int Run() { return Native::Answer + Other::Answer; }"), 117, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.SourceDefaultReadsNativeScalar", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("int Read(int Value = Native::Answer) { return Value; } int Run() { return Read(); }"), 17, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.EnclosingNamespaceFindsNativeGlobal", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("namespace Native { int Read() { return Answer; } } int Run() { return Native::Read(); }"), 17);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.LocalDeclarationShadowsNativeGlobal", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("namespace Native { int Read() { int Answer = 31; return Answer; } } int Run() { return Native::Read(); }"), 31);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.NativeValueGlobalPassesByReference", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("int Run() { return ReadNumber(Native::Number); }"), 23, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.SourceDefaultReadsNativeValue", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("int Read(const NativeGlobalValue& Value = Native::Number) { return ReadNumber(Value); } int Run() { return Read(); }"), 23, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.MutableNativeGlobalUpdatesHostStorage", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("int Run() { ++Native::Counter; Native::Counter += 2; return Native::Counter; }"), 8, true, 8);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.MutableNativeGlobalAssignmentPersists", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("int Run() { Native::Counter = 9; return Native::Counter; }"), 9, true, 9);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.NativeNamespacePrecedesOuterSourceGlobal", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("int Answer; namespace Native { int Read() { return Answer; } } int Run() { Answer = 31; return Native::Read(); }"), 17);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.ExplicitGlobalQualificationBypassesLocals", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("namespace Native { int Read() { int Answer = 31; return ::Native::Answer + Answer; } } int Run() { return Native::Read(); }"), 48, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.MutableNativeGlobalBindsToSourceReference", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("void Change(int&inout Value) { Value += 7; } int Run() { Change(Native::Counter); return Native::Counter; }"), 12, true, 12);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.MissingStorageRejectsLinking", "[SourceExecution][VMSourceNativeGlobals]")
{
	FNativeGlobalsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { return Native::Answer; }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	auto Emitted = EmitFromSession(Builder); CHECK(bool(Emitted.Image));
	FNativeEngineOwner Engine; CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded);
	CHECK(Snapshot == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.SerializedGlobalReferenceRejectsFunctionIdentity", "[SourceExecution][VMSourceNativeGlobals]")
{
	FNativeGlobalsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { return Native::Answer; }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	const auto* Session = Builder.GetCompilationSession(); REQUIRE(Session != nullptr);
	asCASTProjection Projection; FString Error;
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
	bool bChanged = false;
	for (const auto& Record : Projection.GetRecords())
		for (const auto& Reference : Record.CrossReferences)
			if (Reference.Kind == asEASTCrossReferenceKind::GlobalVariable)
			{
				const_cast<asSASTProjectedCrossReference&>(Reference).StableIdentity = Host.Graph->GetFunctions()[0]->GetStableKey();
				bChanged = true;
			}
	CHECK(bChanged);
	TArray<uint8> Bytes; asCASTProjection Decoded;
	CHECK(asCASTCodec::Encode(Projection, Bytes) == asEASTCodecStatus::Succeeded);
	CHECK(asCASTCodec::Decode(Bytes, Decoded) == asEASTCodecStatus::Succeeded);
	CHECK_FALSE(Decoded.ValidateIdentities(Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), Error));
	Bytes[4] = 10; Bytes[5] = 0;
	asCASTProjection Old;
	CHECK(asCASTCodec::Decode(Bytes, Old) == asEASTCodecStatus::IncompatibleVersion);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.OwnedNativeValueIsBoundBeforeAutomaticLinking", "[SourceExecution][VMSourceNativeGlobals]")
{
	FNativeGlobalsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("const NativeGlobalValue Cached; int Run() { return ReadNumber(Cached); }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	auto* Global = Builder.GetDefinitions()->GetGlobals()[0]; auto* Run = FindSourceFunction(Builder, "Run"); REQUIRE(Run != nullptr);
	CHECK(Global->GetAddressOfValue() == nullptr);
	FNativeEngineOwner Engine; CHECK(Host.Bind(*Engine.Ptr));
	TMap<asSStableKey, std::shared_ptr<void>> Storage; Storage.Add(Global->GetStableKey(), std::make_shared<int32>(47));
	asCEngineCompileRegistration Registration(*Engine.Ptr, MoveTemp(Storage));
	TArray<TUniquePtr<asCDefinitions>> Units; Units.Add(Builder.TakeDefinitions());
	CHECK(Registration.Register(MoveTemp(Units), *Builder.GetCompileOutput()) == asERegistrationResult::Succeeded);
	auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); };
	CHECK(Context->Prepare(Run) == 0); CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 47);
	{ INFO(TCHAR_TO_UTF8(TEXT("Runtime storage never migrates into frozen declarations"))); CHECK(Global->GetAddressOfValue() == nullptr); }
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.SnapshotRetainsOwnedNativeCellAfterEngineRetirement", "[SourceExecution][VMSourceNativeGlobals]")
{
	FNativeGlobalsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("const NativeGlobalValue Cached; int Run() { return ReadNumber(Cached); }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	auto* Definitions = Builder.GetDefinitions(); const auto Key = Definitions->GetGlobals()[0]->GetStableKey();
	auto* Run = FindSourceFunction(Builder, "Run"); REQUIRE(Run != nullptr); const auto FunctionKey = Run->GetStableKey();
	FNativeEngineOwner Engine; CHECK(Host.Bind(*Engine.Ptr));
	std::weak_ptr<void> Lifetime;
	{
		auto Cell = std::make_shared<int32>(59); Lifetime = Cell;
		TMap<asSStableKey, std::shared_ptr<void>> Storage; Storage.Add(Key, MoveTemp(Cell));
		asCEngineCompileRegistration Registration(*Engine.Ptr, MoveTemp(Storage));
		TArray<TUniquePtr<asCDefinitions>> Units; Units.Add(Builder.TakeDefinitions());
		CHECK(Registration.Register(MoveTemp(Units), *Builder.GetCompileOutput()) == asERegistrationResult::Succeeded);
	}
	asCExecutableSnapshot* Snapshot = nullptr;
	REQUIRE(Engine.Ptr->AcquirePublishedExecutable(FunctionKey, Snapshot) != nullptr); REQUIRE(Snapshot != nullptr);
	asCDefinitions* Sets[] = {Definitions}; Engine.Ptr->RetireDefinitionSets(MakeArrayView(Sets));
	CHECK(Engine.Ptr->FindBoundGlobalStorage(Key) == nullptr);
	Engine.Ptr->ShutDownAndRelease(); Engine.Ptr = nullptr;
	CHECK_FALSE(Lifetime.expired());
	Snapshot->Release(); CHECK(Lifetime.expired());
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.OwnedCellForAnUnsubmittedGlobalRejectsRegistration", "[SourceExecution][VMSourceNativeGlobals]")
{
	FNativeGlobalsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { return 3; }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	FNativeEngineOwner Engine; CHECK(Host.Bind(*Engine.Ptr));
	TMap<asSStableKey, std::shared_ptr<void>> Storage; Storage.Add(Host.Answer->GetStableKey(), std::make_shared<int32>(83));
	asCEngineCompileRegistration Registration(*Engine.Ptr, MoveTemp(Storage));
	auto* Run = FindSourceFunction(Builder, "Run"); REQUIRE(Run != nullptr); const auto FunctionKey = Run->GetStableKey();
	TArray<TUniquePtr<asCDefinitions>> Units; Units.Add(Builder.TakeDefinitions());
	CHECK(Registration.Register(MoveTemp(Units), *Builder.GetCompileOutput()) == asERegistrationResult::InvalidArgument);
	CHECK(Engine.Ptr->FindFunction(FunctionKey) == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.NullLiteralReachesNativeHandleParameter", "[SourceExecution][VMSourceNativeGlobals]")
{
 VerifyExecution(TEXT("int Run() { return ReadNullableObject(nullptr); }"), 73, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.NullLiteralCannotBindToNativeOutputReference", "[SourceExecution][VMSourceNativeGlobals]")
{
	FNativeGlobalsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { WriteObject(nullptr); return 0; }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); CHECK_FALSE(Builder.RunThrough());
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeGlobals.ConstNativeGlobalRejectsAssignment", "[SourceExecution][VMSourceNativeGlobals]")
{
	FNativeGlobalsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { Native::Answer = 9; return 0; }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); CHECK_FALSE(Builder.RunThrough());
	CHECK(DescribeBuilderFailure(Builder).Contains(TEXT("assignment-requires-modifiable-lvalue")));
}
}

