#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_bytecode_image_codec.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "frontend/Sema/as_type_identity.h"


namespace VMSourceIntegrationFileHelpers
{
	TArray<int32> GSourceCacheMarkTrace;

	void GenericSourceCacheMark(asIScriptGeneric* Generic)
	{
		const int32 Value = static_cast<int32>(Generic->GetArgDWord(0));
		GSourceCacheMarkTrace.Add(Value);
		Generic->SetReturnDWord(static_cast<asDWORD>(Value));
	}

	asSDefinitionParameter MakeSourceCacheIntParam(const char* Name, asCDefinitions& Set)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = Name;
		Parameter.Type = Set.Primitive(ttInt);
		return Parameter;
	}

	asCScriptFunction* DefineSourceCacheMark(FDetachedDefinitionFixture& Fixture)
	{
		Fixture.Scope = TEXT("vm-source-host");
		asSDefinitionParameter Param = MakeSourceCacheIntParam("n", *Fixture.Set);
		return Fixture.DefineFunction(TEXT("Mark"), TEXT("Host"), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Param, 1));
	}

	asCScriptFunction* DefineSourceCacheConstRead(FDetachedDefinitionFixture& Fixture, asCObjectType* Owner)
	{
		if (!Fixture.BindContext() || !Owner) return nullptr;
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor IntUse;
		IntUse.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		IntUse.Primitive = AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32;
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Descriptor;
		Descriptor.StableScope = Fixture.Scope;
		Descriptor.Name = TEXT("Read");
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
		Descriptor.Owner = Owner->GetStableKey();
		Descriptor.Modifiers = AS_NAMESPACE_QUALIFIER asEFunctionIdentityModifiers::ConstMethod;
		if (Fixture.Context->GetIdentityRegistry().InternTypeUse(IntUse, Descriptor.ReturnType)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			return nullptr;
		}
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		if (Fixture.Context->GetIdentityRegistry().InternFunction(Descriptor, Key)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			return nullptr;
		}
		asCScriptFunction* Function = nullptr;
		if (Fixture.Set->CreateFunction(Key, "Read", "", asFUNC_SCRIPT, Function) != asEDefinitionResult::Succeeded
			|| Fixture.Set->DefineFunction(*Function, Fixture.Set->Primitive(ttInt), {}, Owner) != asEDefinitionResult::Succeeded
			|| Fixture.Set->SetFunctionDeclarationFacts(*Function, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method, Owner) != asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		Function->SetReadOnly(true);
		return Function;
	}

	asCObjectType* DefineSourceCacheValueClass(FDetachedDefinitionFixture& Fixture, asCScriptFunction*& OutCtor, asCScriptFunction*& OutRead)
	{
		OutCtor = nullptr;
		OutRead = nullptr;
		Fixture.Scope = TEXT("vm-source");
		asCObjectType* Value = Fixture.DefineType(TEXT("Value"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		if (!Value) return nullptr;
		if (!Fixture.DefineProperty(*Value, "Number", Fixture.Set->Primitive(ttInt))) return nullptr;
		asSDefinitionParameter Initial = MakeSourceCacheIntParam("Initial", *Fixture.Set);
		OutCtor = Fixture.DefineFunction(
			TEXT("Value"),
			TEXT(""),
			asFUNC_SCRIPT,
			Fixture.Set->Primitive(ttVoid),
			MakeArrayView(&Initial, 1),
			Value,
			AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor);
		if (!OutCtor) return nullptr;
		if (Fixture.Set->AddBehaviour(*Value, asBEHAVE_CONSTRUCT, *OutCtor) != asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		OutRead = DefineSourceCacheConstRead(Fixture, Value);
		if (!OutRead) return nullptr;
		return Value;
	}

	asCScriptFunction* DefineSourceCacheRun(FDetachedDefinitionFixture& Fixture, bool bWithFlag)
	{
		Fixture.Scope = TEXT("vm-source");
		if (!bWithFlag)
		{
			return Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		}
		asSDefinitionParameter Flag = MakeSourceCacheIntParam("flag", *Fixture.Set);
		return Fixture.DefineFunction(
			TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Flag, 1));
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceIntegration.SourceProducedCacheRunsAfterProducerRelease", "[SourceExecution][VMSourceIntegration]")
{
	using namespace VMSourceIntegrationFileHelpers;

	GSourceCacheMarkTrace.Reset();
	TArray<uint8> Bytes;
	asSStableKey RunKey;
	{
		FDetachedDefinitionFixture Host;
		asCScriptFunction* Mark = DefineSourceCacheMark(Host);
		REQUIRE(Mark != nullptr);
		CHECK(Host.FinalizeAndFreeze());
		FSourceExecutionInput Input(
			TEXT("class Value { int Number; Value(int Initial) { this.Number = Initial; } int Read() const { return Number; } } int Run() { Value Local(Host::Mark(7)); return Local.Read(); }"),
			Host.Context, Host.Set.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		REQUIRE(Function != nullptr);
		RunKey = Function->GetStableKey();
		FSessionEmission Emitted = EmitFromSession(Builder);
		CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
		FNativeEngineOwner EngineA;
		CHECK(EngineA.Ptr->RegisterExternalDefinitions(Host.TakeSet()) == asERegistrationResult::Succeeded);
		CHECK(RegisterCompiledDefinitions(*EngineA.Ptr, Builder) == asERegistrationResult::Succeeded);
		CHECK(EngineA.Ptr->BindNativeFunction(Mark->GetStableKey(), asFUNCTION(GenericSourceCacheMark), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);
		asCExecutableSnapshot* SnapshotA = nullptr;
		CHECK(asLinkByteCodeImage(*EngineA.Ptr, *Emitted.Image, SnapshotA) == asEByteCodeLinkStatus::Succeeded);
		asIScriptContext* ContextA = EngineA.Ptr->CreateContext();
		CHECK(ContextA->Prepare(Function) == 0);
		CHECK(ContextA->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(ContextA->GetReturnDWord()) == 7);
		CHECK(GSourceCacheMarkTrace.Num() == 1);
		CHECK(GSourceCacheMarkTrace[0] == 7);
		ContextA->Release();
		SnapshotA->Release();
		CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
	}
	GSourceCacheMarkTrace.Reset();
	FDetachedDefinitionFixture HostB;
	asCScriptFunction* MarkB = DefineSourceCacheMark(HostB);
	REQUIRE(MarkB != nullptr);
	CHECK(HostB.FinalizeAndFreeze());
	FDetachedDefinitionFixture Dest;
	asCScriptFunction* DestCtor = nullptr;
	asCScriptFunction* DestRead = nullptr;
	REQUIRE(DefineSourceCacheValueClass(Dest, DestCtor, DestRead) != nullptr);
	asCScriptFunction* FunctionB = DefineSourceCacheRun(Dest, false);
	REQUIRE(FunctionB != nullptr);
	CHECK(Dest.FinalizeAndFreeze());
	{ INFO(TCHAR_TO_UTF8(TEXT("Run key"))); CHECK(FunctionB->GetStableKey() == RunKey); }
	FNativeEngineOwner EngineB;
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(HostB.TakeSet()) == asERegistrationResult::Succeeded);
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(Dest.TakeSet()) == asERegistrationResult::Succeeded);
	CHECK(EngineB.Ptr->BindNativeFunction(MarkB->GetStableKey(), asFUNCTION(GenericSourceCacheMark), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* SnapshotB = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *Decoded, SnapshotB) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* ContextB = EngineB.Ptr->CreateContext();
	CHECK(ContextB->Prepare(FunctionB) == 0);
	CHECK(ContextB->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(ContextB->GetReturnDWord()) == 7);
	CHECK(GSourceCacheMarkTrace.Num() == 1);
	CHECK(GSourceCacheMarkTrace[0] == 7);
	ContextB->Release();
	SnapshotB->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceIntegration.SourceMixedLoopObjectExceptionCache", "[SourceExecution][VMSourceIntegration]")
{
	using namespace VMSourceIntegrationFileHelpers;

	TArray<uint8> Bytes;
	asSStableKey RunKey;
	{
		FSourceExecutionInput Input(TEXT(
			"class Value { int Number; Value(int Initial) { this.Number = Initial; } int Read() const { return Number; } } "
			"int Run(int flag) { int s = 0; for (int i = 1; i <= 3; i = i + 1) { s = s + i; } Value Local(s); if (flag == 0) return Local.Read(); int z = 0; return 1 / z; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		REQUIRE(Function != nullptr);
		RunKey = Function->GetStableKey();
		FSessionEmission Emitted = EmitFromSession(Builder);
		CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
		FNativeEngineOwner EngineA;
		CHECK(RegisterCompiledDefinitions(*EngineA.Ptr, Builder) == asERegistrationResult::Succeeded);
		asCExecutableSnapshot* SnapshotA = nullptr;
		CHECK(asLinkByteCodeImage(*EngineA.Ptr, *Emitted.Image, SnapshotA) == asEByteCodeLinkStatus::Succeeded);
		asIScriptContext* ContextA = EngineA.Ptr->CreateContext();
		CHECK(ContextA->Prepare(Function) == 0);
		CHECK(ContextA->SetArgDWord(0, 0) == 0);
		CHECK(ContextA->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(ContextA->GetReturnDWord()) == 6);
		CHECK(ContextA->Prepare(Function) == 0);
		CHECK(ContextA->SetArgDWord(0, 1) == 0);
		CHECK(ContextA->Execute() == asEXECUTION_EXCEPTION);
		ContextA->Release();
		SnapshotA->Release();
		CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
	}
	FDetachedDefinitionFixture Dest;
	asCScriptFunction* DestCtor = nullptr;
	asCScriptFunction* DestRead = nullptr;
	REQUIRE(DefineSourceCacheValueClass(Dest, DestCtor, DestRead) != nullptr);
	asCScriptFunction* FunctionB = DefineSourceCacheRun(Dest, true);
	REQUIRE(FunctionB != nullptr);
	CHECK(Dest.FinalizeAndFreeze());
	{ INFO(TCHAR_TO_UTF8(TEXT("mixed Run key"))); CHECK(FunctionB->GetStableKey() == RunKey); }
	FNativeEngineOwner EngineB;
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(Dest.TakeSet()) == asERegistrationResult::Succeeded);
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* SnapshotB = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *Decoded, SnapshotB) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* ContextB = EngineB.Ptr->CreateContext();
	CHECK(ContextB->Prepare(FunctionB) == 0);
	CHECK(ContextB->SetArgDWord(0, 0) == 0);
	CHECK(ContextB->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(ContextB->GetReturnDWord()) == 6);
	CHECK(ContextB->Prepare(FunctionB) == 0);
	CHECK(ContextB->SetArgDWord(0, 1) == 0);
	CHECK(ContextB->Execute() == asEXECUTION_EXCEPTION);
	CHECK(ContextB->Prepare(FunctionB) == 0);
	CHECK(ContextB->SetArgDWord(0, 0) == 0);
	CHECK(ContextB->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(ContextB->GetReturnDWord()) == 6);
	ContextB->Release();
	SnapshotB->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceIntegration.MissingDestinationFunctionRejectsSourceCache", "[SourceExecution][VMSourceIntegration]")
{
	using namespace VMSourceIntegrationFileHelpers;

	TArray<uint8> Bytes;
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		FSessionEmission Emitted = EmitFromSession(Builder);
		CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
	}
	FNativeEngineOwner EngineB;
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Snapshot) == asEByteCodeLinkStatus::MissingDeclaration);
	CHECK(Snapshot == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceIntegration.PreinstalledBodyRejectsSourceCache", "[SourceExecution][VMSourceIntegration]")
{
	using namespace VMSourceIntegrationFileHelpers;

	FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	TArray<uint8> Bytes;
	CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* First = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, First) == asEByteCodeLinkStatus::Succeeded);
	TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
	asCExecutableSnapshot* Second = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Decoded, Second) == asEByteCodeLinkStatus::BodyConflict);
	CHECK(Second == nullptr);
	First->Release();
}

