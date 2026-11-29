#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_bytecode_image_codec.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"


namespace VMSourceCacheContractsPrivate
{
	TArray<int32> GSourceCacheMarkTrace;
	int32 GFillWrites = 0;
	FString GLastError;

	void Reset()
	{
		GSourceCacheMarkTrace.Reset();
		GFillWrites = 0;
		GLastError.Reset();
	}

	void GenericMark(asIScriptGeneric* Generic)
	{
		const int32 Value = static_cast<int32>(Generic->GetArgDWord(0));
		GSourceCacheMarkTrace.Add(Value);
		Generic->SetReturnDWord(static_cast<asDWORD>(Value));
	}

	void GenericFail(asIScriptGeneric* Generic)
	{
		(void)Generic;
		if (asIScriptContext* Context = asGetActiveContext())
		{
			Context->SetException("fail");
		}
	}

	void GenericFill(asIScriptGeneric* Generic)
	{
		++GFillWrites;
		Generic->SetReturnDWord(42);
	}

	asSDefinitionParameter MakeIntParam(const char* Name)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = Name;
		Parameter.Type = asCDataType::CreatePrimitive(ttInt, false);
		return Parameter;
	}

	struct FHost
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Mark = nullptr;
		asCScriptFunction* Fail = nullptr;
		asCScriptFunction* Fill = nullptr;

		bool Initialize()
		{
			Fixture.Scope = TEXT("vm-source-host");
			asSDefinitionParameter Param = MakeIntParam("n");
			Param.Type = Fixture.Set->Primitive(ttInt);
			Mark = Fixture.DefineFunction(TEXT("Mark"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Param, 1));
			Fail = Fixture.DefineFunction(TEXT("Fail"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
			Fill = Fixture.DefineFunction(TEXT("Fill"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {});
			return Mark && Fail && Fill && Fixture.FinalizeAndFreeze();
		}
	};

	const TCHAR* BoxSource()
	{
		return TEXT("class Box { int Id; Box(int Initial) { Id = Initial; } ~Box() { Host::Mark(Id); } } ");
	}

	asCScriptFunction* DefineRun(FDetachedDefinitionFixture& Fixture, bool bWithThrowAt)
	{
		Fixture.Scope = TEXT("vm-source");
		if (!bWithThrowAt)
		{
			return Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		}
		asSDefinitionParameter Param = MakeIntParam("ThrowAt");
		Param.Type = Fixture.Set->Primitive(ttInt);
		return Fixture.DefineFunction(
			TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Param, 1));
	}

	asCScriptFunction* DefineRecovery(FDetachedDefinitionFixture& Fixture)
	{
		Fixture.Scope = TEXT("vm-source");
		return Fixture.DefineFunction(TEXT("Recovery"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
	}

	bool DefineBoxClass(FDetachedDefinitionFixture& Fixture)
	{
		Fixture.Scope = TEXT("vm-source");
		asCObjectType* Box = Fixture.DefineType(TEXT("Box"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		if (!Box) return false;
		if (!Fixture.DefineProperty(*Box, "Id", Fixture.Set->Primitive(ttInt))) return false;
		asSDefinitionParameter Initial = MakeIntParam("Initial");
		Initial.Type = Fixture.Set->Primitive(ttInt);
		asCScriptFunction* Ctor = Fixture.DefineFunction(
			TEXT("Box"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), MakeArrayView(&Initial, 1),
			Box, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor);
		asCScriptFunction* Dtor = Fixture.DefineFunction(
			TEXT("~Box"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {},
			Box, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Destructor);
		if (!Ctor || !Dtor) return false;
		return Fixture.Set->AddBehaviour(*Box, asBEHAVE_CONSTRUCT, *Ctor) == asEDefinitionResult::Succeeded
			&& Fixture.Set->AddBehaviour(*Box, asBEHAVE_DESTRUCT, *Dtor) == asEDefinitionResult::Succeeded;
	}

	bool BindHost(asCScriptEngine& Engine, FHost& Host)
	{
		if (RegisterCompiledDefinitions(Engine, MoveTemp(Host.Fixture.Set)) != asERegistrationResult::Succeeded)
		{
			GLastError = TEXT("register-host");
			return false;
		}
		if (Engine.BindNativeFunction(Host.Mark->GetStableKey(), asFUNCTION(GenericMark), asCALL_GENERIC) != asEByteCodeLinkStatus::Succeeded
			|| Engine.BindNativeFunction(Host.Fail->GetStableKey(), asFUNCTION(GenericFail), asCALL_GENERIC) != asEByteCodeLinkStatus::Succeeded
			|| Engine.BindNativeFunction(Host.Fill->GetStableKey(), asFUNCTION(GenericFill), asCALL_GENERIC) != asEByteCodeLinkStatus::Succeeded)
		{
			GLastError = TEXT("bind-host");
			return false;
		}
		return true;
	}

	bool EmitAndEncode(asCBuilder& Builder, TArray<uint8>& OutBytes)
	{
		if (!Builder.RunThrough())
		{
			GLastError = TEXT("compile:") + DescribeBuilderFailure(Builder);
			return false;
		}
		FSessionEmission Emitted = EmitFromSession(Builder);
		if (Emitted.EmissionStatus != asEByteCodeEmissionStatus::Succeeded || !Emitted.Image.Get())
		{
			GLastError = FString::Printf(TEXT("emit-%d"), int32(Emitted.EmissionStatus));
			return false;
		}
		if (asCDefinitions* Set = Builder.GetDefinitions())
		{
			(void)Set->TakeEmittedByteCode();
		}
		if (asCByteCodeImageCodec::Encode(*Emitted.Image, OutBytes) != asEByteCodeImageStatus::Succeeded)
		{
			GLastError = TEXT("encode");
			return false;
		}
		return true;
	}

	bool RecoverNinetySeven(asIScriptContext* Context, asCScriptFunction* Recovery)
	{
		return Context && Recovery
			&& Context->Prepare(Recovery) == 0
			&& Context->Execute() == asEXECUTION_FINISHED
			&& static_cast<int32>(Context->GetReturnDWord()) == 97;
	}

	int ExceptionLine(asIScriptContext* Context)
	{
		int Column = 0;
		const char* Section = nullptr;
		return Context ? Context->GetExceptionLineNumber(&Column, &Section) : 0;
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCacheContracts.IntegerControlStillSeven", "[SourceExecution][VMSourceCacheContracts]")
{
	using namespace VMSourceCacheContractsPrivate;
	Reset();
	TArray<uint8> Bytes;
	asSStableKey RunKey;
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 1+2*3; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(EmitAndEncode(Builder, Bytes)); }
		asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
		REQUIRE(Run != nullptr);
		RunKey = Run->GetStableKey();
	}
	FDetachedDefinitionFixture Dest;
	asCScriptFunction* RunB = DefineRun(Dest, false);
	REQUIRE(RunB != nullptr);
	CHECK(Dest.FinalizeAndFreeze());
	CHECK(RunB->GetStableKey() == RunKey);
	FNativeEngineOwner EngineB;
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(Dest.TakeSet()) == asERegistrationResult::Succeeded);
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = EngineB.Ptr->CreateContext();
	CHECK(Context->Prepare(RunB) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 7);
	CHECK((Context->Prepare(RunB) == 0 && EngineB.Ptr->FindFunction(RunKey) == RunB));
	Context->Release();
	if (Snapshot) Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCacheContracts.SourceCacheExecutesOnBAfterProducerRelease", "[SourceExecution][VMSourceCacheContracts]")
{
	using namespace VMSourceCacheContractsPrivate;
	Reset();
	TArray<uint8> Bytes;
	asSStableKey RunKey;
	{
		FHost HostA;
		CHECK(HostA.Initialize());
		FSourceExecutionInput Input(
			FString(BoxSource()) + TEXT("int Run() { Box Local(7); return Host::Fill() + Local.Id; }"),
			HostA.Fixture.Context, HostA.Fixture.Set.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
		FSessionEmission Emitted = EmitFromSession(Builder);
		CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
		asCScriptFunction* RunA = FindSourceFunction(Builder, "Run");
		REQUIRE(RunA != nullptr);
		RunKey = RunA->GetStableKey();
		FNativeEngineOwner EngineA;
		{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(BindHost(*EngineA.Ptr, HostA)); }
		CHECK((RegisterCompiledDefinitions(*EngineA.Ptr, Builder) == asERegistrationResult::Succeeded
			|| RegisterCompiledDefinitions(*EngineA.Ptr, Builder) == asERegistrationResult::AlreadyRegistered));
		asCExecutableSnapshot* SnapshotA = nullptr;
		CHECK(asLinkByteCodeImage(*EngineA.Ptr, *Emitted.Image, SnapshotA) == asEByteCodeLinkStatus::Succeeded);
		asIScriptContext* ContextA = EngineA.Ptr->CreateContext();
		CHECK(ContextA->Prepare(RunA) == 0);
		CHECK(ContextA->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(ContextA->GetReturnDWord()) == 49);
		CHECK(GSourceCacheMarkTrace.Num() == 1);
		CHECK(GSourceCacheMarkTrace[0] == 7);
		CHECK(GFillWrites == 1);
		ContextA->Release();
		if (SnapshotA) SnapshotA->Release();
		const TUniquePtr<asCDefinitions> KeepDefs = Builder.TakeDefinitions();
		(void)KeepDefs;
		CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
	}
	Reset();
	FHost HostB;
	CHECK(HostB.Initialize());
	FDetachedDefinitionFixture Dest;
	CHECK(DefineBoxClass(Dest));
	asCScriptFunction* RunB = DefineRun(Dest, false);
	REQUIRE(RunB != nullptr);
	CHECK(Dest.FinalizeAndFreeze());
	CHECK(RunB->GetStableKey() == RunKey);
	FNativeEngineOwner EngineB;
	{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(BindHost(*EngineB.Ptr, HostB)); }
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(Dest.TakeSet()) == asERegistrationResult::Succeeded);
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* SnapshotB = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *Decoded, SnapshotB) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* ContextB = EngineB.Ptr->CreateContext();
	CHECK(ContextB->Prepare(RunB) == 0);
	CHECK(ContextB->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(ContextB->GetReturnDWord()) == 49);
	CHECK(GSourceCacheMarkTrace.Num() == 1);
	CHECK(GSourceCacheMarkTrace[0] == 7);
	CHECK(GFillWrites == 1);
	CHECK(EngineB.Ptr->FindFunction(RunKey) == RunB);
	ContextB->Release();
	if (SnapshotB) SnapshotB->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCacheContracts.MixedLoopBodyObjectsContinueThrowRecoverOnAAndB", "[SourceExecution][VMSourceCacheContracts]")
{
	using namespace VMSourceCacheContractsPrivate;
	Reset();
	const FString Program = FString(BoxSource())
		+ TEXT("int Run(int ThrowAt) { int I = 0; for (Box Init(10); I < 3; I = I + 1) { Box Body(20 + I); if (I == 0) continue; if (I == ThrowAt) Host::Fail(); } return 41; } ")
		+ TEXT("int Recovery() { return 97; }");
	TArray<uint8> Bytes;
	asSStableKey RunKey;
	asSStableKey RecoveryKey;
	int LineA = 0;
	{
		FHost HostA;
		CHECK(HostA.Initialize());
		FSourceExecutionInput Input(Program, HostA.Fixture.Context, HostA.Fixture.Set.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
		FSessionEmission Emitted = EmitFromSession(Builder);
		CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
		asCScriptFunction* RunA = FindSourceFunction(Builder, "Run");
		asCScriptFunction* RecoveryA = FindSourceFunction(Builder, "Recovery");
		REQUIRE(RunA != nullptr);
		REQUIRE(RecoveryA != nullptr);
		RunKey = RunA->GetStableKey();
		RecoveryKey = RecoveryA->GetStableKey();
		FNativeEngineOwner EngineA;
		{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(BindHost(*EngineA.Ptr, HostA)); }
		CHECK((RegisterCompiledDefinitions(*EngineA.Ptr, Builder) == asERegistrationResult::Succeeded
			|| RegisterCompiledDefinitions(*EngineA.Ptr, Builder) == asERegistrationResult::AlreadyRegistered));
		asCExecutableSnapshot* SnapshotA = nullptr;
		CHECK(asLinkByteCodeImage(*EngineA.Ptr, *Emitted.Image, SnapshotA) == asEByteCodeLinkStatus::Succeeded);
		asIScriptContext* ContextA = EngineA.Ptr->CreateContext();
		CHECK(ContextA->Prepare(RunA) == 0);
		ContextA->SetArgDWord(0, -1);
		CHECK(ContextA->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(ContextA->GetReturnDWord()) == 41);
		CHECK(GSourceCacheMarkTrace.Num() == 4);
		CHECK(GSourceCacheMarkTrace[0] == 20);
		CHECK(GSourceCacheMarkTrace[1] == 21);
		CHECK(GSourceCacheMarkTrace[2] == 22);
		CHECK(GSourceCacheMarkTrace[3] == 10);
		Reset();
		CHECK(ContextA->Prepare(RunA) == 0);
		ContextA->SetArgDWord(0, 1);
		CHECK(ContextA->Execute() == asEXECUTION_EXCEPTION);
		CHECK(GSourceCacheMarkTrace.Num() == 3);
		CHECK(GSourceCacheMarkTrace[0] == 20);
		CHECK(GSourceCacheMarkTrace[1] == 21);
		CHECK(GSourceCacheMarkTrace[2] == 10);
		LineA = ExceptionLine(ContextA);
		CHECK(LineA > 0);
		CHECK(RecoverNinetySeven(ContextA, RecoveryA));
		CHECK(GSourceCacheMarkTrace.Num() == 3);
		ContextA->Release();
		if (SnapshotA) SnapshotA->Release();
		const TUniquePtr<asCDefinitions> KeepDefs = Builder.TakeDefinitions();
		(void)KeepDefs;
		CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
	}
	Reset();
	FHost HostB;
	CHECK(HostB.Initialize());
	FDetachedDefinitionFixture Dest;
	CHECK(DefineBoxClass(Dest));
	asCScriptFunction* RunB = DefineRun(Dest, true);
	asCScriptFunction* RecoveryB = DefineRecovery(Dest);
	REQUIRE(RunB != nullptr);
	REQUIRE(RecoveryB != nullptr);
	CHECK(Dest.FinalizeAndFreeze());
	CHECK(RunB->GetStableKey() == RunKey);
	CHECK(RecoveryB->GetStableKey() == RecoveryKey);
	FNativeEngineOwner EngineB;
	{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(BindHost(*EngineB.Ptr, HostB)); }
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(Dest.TakeSet()) == asERegistrationResult::Succeeded);
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* SnapshotB = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *Decoded, SnapshotB) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* ContextB = EngineB.Ptr->CreateContext();
	CHECK(ContextB->Prepare(RunB) == 0);
	ContextB->SetArgDWord(0, -1);
	CHECK(ContextB->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(ContextB->GetReturnDWord()) == 41);
	CHECK(GSourceCacheMarkTrace.Num() == 4);
	CHECK(GSourceCacheMarkTrace[0] == 20);
	CHECK(GSourceCacheMarkTrace[1] == 21);
	CHECK(GSourceCacheMarkTrace[2] == 22);
	CHECK(GSourceCacheMarkTrace[3] == 10);
	Reset();
	CHECK(ContextB->Prepare(RunB) == 0);
	ContextB->SetArgDWord(0, 1);
	CHECK(ContextB->Execute() == asEXECUTION_EXCEPTION);
	CHECK(GSourceCacheMarkTrace.Num() == 3);
	CHECK(GSourceCacheMarkTrace[0] == 20);
	CHECK(GSourceCacheMarkTrace[1] == 21);
	CHECK(GSourceCacheMarkTrace[2] == 10);
	const int LineB = ExceptionLine(ContextB);
	CHECK(LineB > 0);
	CHECK(LineB == LineA);
	CHECK(RecoverNinetySeven(ContextB, RecoveryB));
	CHECK(GSourceCacheMarkTrace.Num() == 3);
	CHECK(EngineB.Ptr->FindFunction(RunKey) == RunB);
	ContextB->Release();
	if (SnapshotB) SnapshotB->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCacheContracts.MissingClassRejectsWithoutInstalling", "[SourceExecution][VMSourceCacheContracts]")
{
	using namespace VMSourceCacheContractsPrivate;
	Reset();
	TArray<uint8> Bytes;
	{
		FHost HostA;
		CHECK(HostA.Initialize());
		FSourceExecutionInput Input(
			FString(BoxSource()) + TEXT("int Run() { Box Local(7); return Local.Id; }"),
			HostA.Fixture.Context, HostA.Fixture.Set.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(EmitAndEncode(Builder, Bytes)); }
	}
	FHost HostB;
	CHECK(HostB.Initialize());
	FDetachedDefinitionFixture Dest;
	asCScriptFunction* RunB = DefineRun(Dest, false);
	REQUIRE(RunB != nullptr);
	CHECK(Dest.FinalizeAndFreeze());
	FNativeEngineOwner EngineB;
	{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(BindHost(*EngineB.Ptr, HostB)); }
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(Dest.TakeSet()) == asERegistrationResult::Succeeded);
	const auto Counts = EngineB.Ptr->GetRegistrationCounts();
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* Failed = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Failed) == asEByteCodeLinkStatus::MissingDeclaration);
	CHECK(Failed == nullptr);
	CHECK(EngineB.Ptr->FindPublishedExecutable(RunB->GetStableKey()) == nullptr);
	CHECK(EngineB.Ptr->GetRegistrationCounts() == Counts);
	CHECK(GFillWrites == 0);
	CHECK(GSourceCacheMarkTrace.Num() == 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCacheContracts.MissingFreeFunctionRejectsWithoutInstalling", "[SourceExecution][VMSourceCacheContracts]")
{
	using namespace VMSourceCacheContractsPrivate;
	Reset();
	TArray<uint8> Bytes;
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(EmitAndEncode(Builder, Bytes)); }
	}
	FDetachedDefinitionFixture Dest;
	asCScriptFunction* Other = Dest.DefineFunction(TEXT("Other"), TEXT(""), asFUNC_SCRIPT, Dest.Set->Primitive(ttInt), {});
	REQUIRE(Other != nullptr);
	CHECK(Dest.FinalizeAndFreeze());
	FNativeEngineOwner EngineB;
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(Dest.TakeSet()) == asERegistrationResult::Succeeded);
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* Failed = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Failed) == asEByteCodeLinkStatus::MissingDeclaration);
	CHECK(Failed == nullptr);
	CHECK(EngineB.Ptr->FindPublishedExecutable(Other->GetStableKey()) == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCacheContracts.ChangedMethodReturnRejects", "[SourceExecution][VMSourceCacheContracts]")
{
	using namespace VMSourceCacheContractsPrivate;
	Reset();
	TArray<uint8> Bytes;
	asSStableKey RunKey;
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(EmitAndEncode(Builder, Bytes)); }
		asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
		REQUIRE(Run != nullptr);
		RunKey = Run->GetStableKey();
	}
	FDetachedDefinitionFixture Dest;
	Dest.Scope = TEXT("vm-source");
	asCScriptFunction* RunB = Dest.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Dest.Set->Primitive(ttFloat64), {});
	REQUIRE(RunB != nullptr);
	CHECK(Dest.FinalizeAndFreeze());
	CHECK(RunB->GetStableKey() == RunKey);
	FNativeEngineOwner EngineB;
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(Dest.TakeSet()) == asERegistrationResult::Succeeded);
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* Failed = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Failed) == asEByteCodeLinkStatus::SchemaMismatch);
	CHECK(Failed == nullptr);
	CHECK(EngineB.Ptr->FindPublishedExecutable(RunKey) == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCacheContracts.MissingNativeBindingRejects", "[SourceExecution][VMSourceCacheContracts]")
{
	using namespace VMSourceCacheContractsPrivate;
	Reset();
	TArray<uint8> Bytes;
	{
		FHost HostA;
		CHECK(HostA.Initialize());
		FSourceExecutionInput Input(
			TEXT("int Run() { return Host::Fill(); }"),
			HostA.Fixture.Context, HostA.Fixture.Set.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(EmitAndEncode(Builder, Bytes)); }
	}
	FHost HostB;
	CHECK(HostB.Initialize());
	FDetachedDefinitionFixture Dest;
	asCScriptFunction* RunB = DefineRun(Dest, false);
	REQUIRE(RunB != nullptr);
	CHECK(Dest.FinalizeAndFreeze());
	FNativeEngineOwner EngineB;
	CHECK(RegisterCompiledDefinitions(*EngineB.Ptr, MoveTemp(HostB.Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(Dest.TakeSet()) == asERegistrationResult::Succeeded);
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* Failed = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Failed) == asEByteCodeLinkStatus::MissingBinding);
	CHECK(Failed == nullptr);
	CHECK(EngineB.Ptr->FindPublishedExecutable(RunB->GetStableKey()) == nullptr);
	CHECK(GFillWrites == 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCacheContracts.ForeignImageRejects", "[SourceExecution][VMSourceCacheContracts]")
{
	using namespace VMSourceCacheContractsPrivate;
	Reset();
	FHost HostA;
	CHECK(HostA.Initialize());
	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"), HostA.Fixture.Context, HostA.Fixture.Set.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	TArray<uint8> Bytes;
	{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(EmitAndEncode(Builder, Bytes)); }
	asCDefinitions* Compiled = Builder.GetDefinitions();
	FNativeEngineOwner EngineA;
	{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(BindHost(*EngineA.Ptr, HostA)); }
	CHECK(RegisterCompiledDefinitions(*EngineA.Ptr, Builder) == asERegistrationResult::Succeeded);
	FNativeEngineOwner EngineB;
	CHECK(RegisterCompiledDefinitions(*EngineB.Ptr, *Compiled) == asERegistrationResult::ForeignEngine);
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* Failed = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Failed) == asEByteCodeLinkStatus::MissingDeclaration);
	CHECK(Failed == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceCacheContracts.ConflictingBodyLeavesInstalledCallable", "[SourceExecution][VMSourceCacheContracts]")
{
	using namespace VMSourceCacheContractsPrivate;
	Reset();
	TArray<uint8> SimpleBytes;
	TArray<uint8> LoopBytes;
	asSStableKey RunKey;
	{
		FSourceExecutionInput Simple(TEXT("int Run(int ThrowAt) { return 7; }"));
		asCBuilder SimpleBuilder(Simple.Sources, Simple.Options);
		{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(EmitAndEncode(SimpleBuilder, SimpleBytes)); }
		asCScriptFunction* SimpleRun = FindSourceFunction(SimpleBuilder, "Run");
		REQUIRE(SimpleRun != nullptr);
		RunKey = SimpleRun->GetStableKey();
	}
	{
		FHost HostA;
		CHECK(HostA.Initialize());
		FSourceExecutionInput Loop(
			FString(BoxSource())
			+ TEXT("int Run(int ThrowAt) { Box Local(1); if (ThrowAt == 1) Host::Fail(); return 41; }"),
			HostA.Fixture.Context, HostA.Fixture.Set.Get());
		asCBuilder LoopBuilder(Loop.Sources, Loop.Options);
		{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(EmitAndEncode(LoopBuilder, LoopBytes)); }
		asCScriptFunction* LoopRun = FindSourceFunction(LoopBuilder, "Run");
		REQUIRE(LoopRun != nullptr);
		CHECK(LoopRun->GetStableKey() == RunKey);
	}
	FHost HostB;
	CHECK(HostB.Initialize());
	FDetachedDefinitionFixture Dest;
	CHECK(DefineBoxClass(Dest));
	asCScriptFunction* RunB = DefineRun(Dest, true);
	REQUIRE(RunB != nullptr);
	CHECK(Dest.FinalizeAndFreeze());
	FNativeEngineOwner EngineB;
	{ INFO(TCHAR_TO_UTF8(*(GLastError))); CHECK(BindHost(*EngineB.Ptr, HostB)); }
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(Dest.TakeSet()) == asERegistrationResult::Succeeded);
	TUniquePtr<asCByteCodeImage> SimpleDecoded;
	CHECK(asCByteCodeImageCodec::Decode(SimpleBytes, SimpleDecoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* First = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *SimpleDecoded, First) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = EngineB.Ptr->CreateContext();
	CHECK(Context->Prepare(RunB) == 0);
	Context->SetArgDWord(0, 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 7);
	TUniquePtr<asCByteCodeImage> LoopDecoded;
	CHECK(asCByteCodeImageCodec::Decode(LoopBytes, LoopDecoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* Second = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *LoopDecoded, Second) == asEByteCodeLinkStatus::BodyConflict);
	CHECK(Second == nullptr);
	CHECK(Context->Prepare(RunB) == 0);
	Context->SetArgDWord(0, 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 7);
	CHECK(GSourceCacheMarkTrace.Num() == 0);
	Context->Release();
	if (First) First->Release();
}

