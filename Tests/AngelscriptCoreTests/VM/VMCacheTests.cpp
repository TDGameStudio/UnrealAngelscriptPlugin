#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_bytecode_image_codec.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_property.h"

namespace AngelscriptCoreTests_VM_VMCacheTests
{
namespace
{
	int32 GCacheAddCalls = 0;

	void ResetCacheAdd()
	{
		GCacheAddCalls = 0;
	}

	void GenericCacheAdd(asIScriptGeneric* Generic)
	{
		const int32 A = static_cast<int32>(Generic->GetArgDWord(0));
		const int32 B = static_cast<int32>(Generic->GetArgDWord(1));
		++GCacheAddCalls;
		Generic->SetReturnDWord(static_cast<asDWORD>(A + B));
	}

	asSDefinitionParameter MakeCacheIntParam(const char* Name)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = Name;
		Parameter.Type = asCDataType::CreatePrimitive(ttInt, false);
		return Parameter;
	}

	TUniquePtr<asCByteCodeImage> MakeReturn42(asCScriptFunction* Function, asCTypeInfo* ExtraType = nullptr)
	{
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		if (ExtraType)
		{
			Builder.AddTypeRequirement(*ExtraType, Slot);
		}
		Builder.AddFunctionRequirement(*Function, Slot);
		Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, 0);
		asSByteCodeOperand Push = ByteImm32(42);
		Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1));
		asSByteCodeOperand Ret = ByteImm16(0);
		Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		Builder.EndFunction();
		TUniquePtr<asCByteCodeImage> Image;
		Builder.Finish(Image);
		return Image;
	}

	TUniquePtr<asCByteCodeImage> MakeNativeAddImage(asCScriptFunction* Run, asCScriptFunction* Add)
	{
		asCByteCodeImageBuilder Builder;
		asUINT AddSlot = 0;
		asUINT RunSlot = 0;
		Builder.AddFunctionRequirement(*Add, AddSlot);
		Builder.AddFunctionRequirement(*Run, RunSlot);
		Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, 0);
		asSByteCodeOperand Right = ByteImm32(22);
		Builder.Emit(asBC_PshC4, MakeArrayView(&Right, 1));
		asSByteCodeOperand Left = ByteImm32(20);
		Builder.Emit(asBC_PshC4, MakeArrayView(&Left, 1));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, AddSlot);
		Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1));
		asSByteCodeOperand Ret = ByteImm16(0);
		Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		Builder.EndFunction();
		TUniquePtr<asCByteCodeImage> Image;
		Builder.Finish(Image);
		return Image;
	}

	asCObjectType* DefinePoint(FDetachedDefinitionFixture& Fixture, eTokenType FieldToken = ttInt)
	{
		asCObjectType* Type = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		if (!Type) return nullptr;
		Fixture.DefineProperty(*Type, "x", Fixture.Set->Primitive(FieldToken));
		return Type;
	}
}



	TEST_CASE("AngelscriptCore.VM.VMCache.EncodedImageExecutesOnFreshEngineAfterProducerRelease", "[VM][VMCache]")
	{
		TArray<uint8> Bytes;
		asSStableKey FunctionKey;
		{
			FDetachedDefinitionFixture Fixture;
			asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
			CHECK(Fixture.FinalizeAndFreeze());
			FunctionKey = Function->GetStableKey();
			FNativeEngineOwner EngineA;
			CHECK((RegisterCompiledDefinitions(*EngineA.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
			TUniquePtr<asCByteCodeImage> Image = MakeReturn42(Function);
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*EngineA.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			asIScriptContext* Context = EngineA.Ptr->CreateContext();
			CHECK((Context->Prepare(Function)) == (0));
			CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
			CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
			Context->Release();
			Snapshot->Release();
			CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		}
		FDetachedDefinitionFixture FixtureB;
		asCScriptFunction* FunctionB = FixtureB.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {});
		CHECK(FixtureB.FinalizeAndFreeze());
		CHECK(FunctionB->GetStableKey() == FunctionKey);
		FNativeEngineOwner EngineB;
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(FixtureB.TakeSet())) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* SnapshotB = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, SnapshotB)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* ContextB = EngineB.Ptr->CreateContext();
		CHECK((ContextB->Prepare(FunctionB)) == (0));
		CHECK((ContextB->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(ContextB->GetReturnDWord())) == (42));
		ContextB->Release();
		SnapshotB->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMCache.TwoLiveEnginesHaveIndependentSnapshots", "[VM][VMCache]")
	{
		FDetachedDefinitionFixture FixtureA;
		asCScriptFunction* FunctionA = FixtureA.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureA.Set->Primitive(ttInt), {});
		CHECK(FixtureA.FinalizeAndFreeze());
		FDetachedDefinitionFixture FixtureB;
		asCScriptFunction* FunctionB = FixtureB.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {});
		CHECK(FixtureB.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = MakeReturn42(FunctionA);
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		FNativeEngineOwner EngineA;
		FNativeEngineOwner EngineB;
		CHECK((EngineA.Ptr->RegisterExternalDefinitions(FixtureA.TakeSet())) == (asERegistrationResult::Succeeded));
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(FixtureB.TakeSet())) == (asERegistrationResult::Succeeded));
		asCExecutableSnapshot* SnapshotA = nullptr;
		asCExecutableSnapshot* SnapshotB = nullptr;
		CHECK((asLinkByteCodeImage(*EngineA.Ptr, *Decoded, SnapshotA)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, SnapshotB)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK(SnapshotA != SnapshotB);
		asIScriptContext* ContextA = EngineA.Ptr->CreateContext();
		asIScriptContext* ContextB = EngineB.Ptr->CreateContext();
		CHECK((ContextA->Prepare(FunctionA)) == (0));
		CHECK((ContextB->Prepare(FunctionB)) == (0));
		CHECK((ContextA->Execute()) == (asEXECUTION_FINISHED));
		CHECK((ContextB->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(ContextA->GetReturnDWord())) == (42));
		CHECK((static_cast<int32>(ContextB->GetReturnDWord())) == (42));
		ContextA->Release();
		ContextB->Release();
		SnapshotA->Release();
		SnapshotB->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMCache.NativeAddPortableAcrossFreshEngine", "[VM][VMCache]")
	{
		ResetCacheAdd();
		TArray<uint8> Bytes;
		asSStableKey RunKey;
		asSStableKey AddKey;
		{
			FDetachedDefinitionFixture Fixture;
			asSDefinitionParameter Params[2] = {MakeCacheIntParam("a"), MakeCacheIntParam("b")};
			Params[0].Type = Fixture.Set->Primitive(ttInt);
			Params[1].Type = Fixture.Set->Primitive(ttInt);
			asCScriptFunction* Add = Fixture.DefineFunction(TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(Params, 2));
			asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
			CHECK(Fixture.FinalizeAndFreeze());
			RunKey = Run->GetStableKey();
			AddKey = Add->GetStableKey();
			FNativeEngineOwner EngineA;
			CHECK((RegisterCompiledDefinitions(*EngineA.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
			CHECK((EngineA.Ptr->BindNativeFunction(Add->GetStableKey(), asFUNCTION(GenericCacheAdd), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Image = MakeNativeAddImage(Run, Add);
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*EngineA.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			asIScriptContext* Context = EngineA.Ptr->CreateContext();
			CHECK((Context->Prepare(Run)) == (0));
			CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
			CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
			Context->Release();
			Snapshot->Release();
			CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		}
		ResetCacheAdd();
		FDetachedDefinitionFixture FixtureB;
		asSDefinitionParameter ParamsB[2] = {MakeCacheIntParam("a"), MakeCacheIntParam("b")};
		ParamsB[0].Type = FixtureB.Set->Primitive(ttInt);
		ParamsB[1].Type = FixtureB.Set->Primitive(ttInt);
		asCScriptFunction* AddB = FixtureB.DefineFunction(TEXT("Add"), TEXT(""), asFUNC_SYSTEM, FixtureB.Set->Primitive(ttInt), MakeArrayView(ParamsB, 2));
		asCScriptFunction* RunB = FixtureB.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {});
		CHECK(FixtureB.FinalizeAndFreeze());
		CHECK(RunB->GetStableKey() == RunKey);
		CHECK(AddB->GetStableKey() == AddKey);
		FNativeEngineOwner EngineB;
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(FixtureB.TakeSet())) == (asERegistrationResult::Succeeded));
		CHECK((EngineB.Ptr->BindNativeFunction(AddB->GetStableKey(), asFUNCTION(GenericCacheAdd), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* SnapshotB = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, SnapshotB)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* ContextB = EngineB.Ptr->CreateContext();
		CHECK((ContextB->Prepare(RunB)) == (0));
		CHECK((ContextB->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(ContextB->GetReturnDWord())) == (42));
		CHECK((GCacheAddCalls) == (1));
		ContextB->Release();
		SnapshotB->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMCache.MissingDestinationFunctionRejectsWithoutMutation", "[VM][VMCache]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = MakeReturn42(Function);
		FNativeEngineOwner Engine;
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::MissingDeclaration));
		CHECK((Snapshot) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCache.MissingNativeBindingOnDestinationRejects", "[VM][VMCache]")
	{
		GCacheAddCalls = 0;
		FDetachedDefinitionFixture Fixture;
		asSDefinitionParameter Params[2] = {MakeCacheIntParam("a"), MakeCacheIntParam("b")};
		Params[0].Type = Fixture.Set->Primitive(ttInt);
		Params[1].Type = Fixture.Set->Primitive(ttInt);
		asCScriptFunction* Add = Fixture.DefineFunction(TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(Params, 2));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = MakeNativeAddImage(Run, Add);
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::MissingBinding));
		CHECK((Snapshot) == nullptr);
		CHECK((GCacheAddCalls) == (0));
	}

	TEST_CASE("AngelscriptCore.VM.VMCache.DestinationSchemaChangeRejectsLink", "[VM][VMCache]")
	{
		FDetachedDefinitionFixture FixtureA;
		asCObjectType* PointA = DefinePoint(FixtureA, ttInt);
		asCScriptFunction* RunA = FixtureA.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureA.Set->Primitive(ttInt), {});
		CHECK(FixtureA.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = MakeReturn42(RunA, PointA);
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		FDetachedDefinitionFixture FixtureB;
		DefinePoint(FixtureB, ttInt64);
		asCScriptFunction* RunB = FixtureB.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {});
		CHECK(FixtureB.FinalizeAndFreeze());
		FNativeEngineOwner EngineB;
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(FixtureB.TakeSet())) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Snapshot)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Snapshot) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCache.IndirectReferencedTypeMismatchRejects", "[VM][VMCache]")
	{
		FDetachedDefinitionFixture FixtureA;
		asCObjectType* ItemA = FixtureA.DefineType(TEXT("Item"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		FixtureA.DefineProperty(*ItemA, "value", FixtureA.Set->Primitive(ttInt));
		asCObjectType* OwnerA = FixtureA.DefineType(TEXT("Owner"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCDataType Handle = asCDataType::CreateType(ItemA, false);
		CHECK(Handle.MakeHandle(true, true) >= 0);
		FixtureA.DefineProperty(*OwnerA, "item", Handle);
		asCScriptFunction* RunA = FixtureA.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureA.Set->Primitive(ttInt), {});
		CHECK(FixtureA.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = MakeReturn42(RunA, OwnerA);
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		FDetachedDefinitionFixture FixtureB;
		asCObjectType* ItemB = FixtureB.DefineType(TEXT("Item"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		FixtureB.DefineProperty(*ItemB, "value", FixtureB.Set->Primitive(ttInt64));
		asCObjectType* OwnerB = FixtureB.DefineType(TEXT("Owner"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCDataType HandleB = asCDataType::CreateType(ItemB, false);
		CHECK(HandleB.MakeHandle(true, true) >= 0);
		FixtureB.DefineProperty(*OwnerB, "item", HandleB);
		asCScriptFunction* RunB = FixtureB.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {});
		CHECK(FixtureB.FinalizeAndFreeze());
		FNativeEngineOwner EngineB;
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(FixtureB.TakeSet())) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Snapshot)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Snapshot) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCache.TamperedBytesRejectDecode", "[VM][VMCache]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = MakeReturn42(Function);
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		CHECK(Bytes.Num() > 8);
		Bytes[0] = 1;
		TUniquePtr<asCByteCodeImage> Decoded;
		const asEByteCodeImageStatus Status = asCByteCodeImageCodec::Decode(Bytes, Decoded);
		CHECK(Status != asEByteCodeImageStatus::Succeeded);
		CHECK((Decoded.Get()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCache.DestinationLayoutChangeRejectsLink", "[VM][VMCache]")
	{
		FDetachedDefinitionFixture FixtureA;
		asCObjectType* PointA = DefinePoint(FixtureA, ttInt);
		FixtureA.DefineProperty(*PointA, "y", FixtureA.Set->Primitive(ttInt));
		asCScriptFunction* RunA = FixtureA.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureA.Set->Primitive(ttInt), {});
		CHECK(FixtureA.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = MakeReturn42(RunA, PointA);
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		FDetachedDefinitionFixture FixtureB;
		asCObjectType* PointB = DefinePoint(FixtureB, ttInt);
		FixtureB.DefineProperty(*PointB, "z", FixtureB.Set->Primitive(ttInt));
		asCScriptFunction* RunB = FixtureB.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {});
		CHECK(FixtureB.FinalizeAndFreeze());
		FNativeEngineOwner EngineB;
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(FixtureB.TakeSet())) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Snapshot)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Snapshot) == nullptr);
	}
}
