#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_metadata_fingerprint.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "frontend/Sema/as_type_identity.h"

#include <atomic>
#include <thread>

namespace AngelscriptCoreTests_VM_VMAtomicLinkTests
{
namespace
{
	int32 GAtomicNativeCalls = 0;

	struct FAtomicZeroDigest final : AS_NAMESPACE_QUALIFIER asIFingerprintDigestProvider
	{
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest ComputeDigest(TConstArrayView<uint8>) const override
		{
			return {};
		}
	};

	void AtomicGenericAdd(asIScriptGeneric* Generic)
	{
		const int32 A = static_cast<int32>(Generic->GetArgDWord(0));
		const int32 B = static_cast<int32>(Generic->GetArgDWord(1));
		++GAtomicNativeCalls;
		Generic->SetReturnDWord(static_cast<asDWORD>(A + B));
	}

	asSDefinitionParameter MakeAtomicIntParam(const char* Name)
	{
		asSDefinitionParameter Param;
		Param.Name = Name;
		return Param;
	}

	asSByteCodeRequirement* FindAtomicRequirement(
		asCByteCodeImage& Image,
		asEByteCodeRequirementRole Role,
		const asSStableKey& Key)
	{
		for (asSByteCodeRequirement& Requirement : Image.Requirements)
		{
			if (Requirement.Role == Role && Requirement.Key == Key)
			{
				return &Requirement;
			}
		}
		return nullptr;
	}

	asSByteCodeRequirement* FindAtomicRole(asCByteCodeImage& Image, asEByteCodeRequirementRole Role)
	{
		for (asSByteCodeRequirement& Requirement : Image.Requirements)
		{
			if (Requirement.Role == Role)
			{
				return &Requirement;
			}
		}
		return nullptr;
	}

	TUniquePtr<asCByteCodeImage> MakeAtomicReturn(
		asCScriptFunction* Function,
		int32 Value,
		asCTypeInfo* ExtraType = nullptr)
	{
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		if (ExtraType)
		{
			if (Builder.AddTypeRequirement(*ExtraType, Slot) != asEByteCodeImageStatus::Succeeded)
			{
				return nullptr;
			}
		}
		if (Builder.AddFunctionRequirement(*Function, Slot) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, 0) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Push = ByteImm32(Value);
		if (Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Ret = ByteImm16(0);
		if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.EndFunction() != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		TUniquePtr<asCByteCodeImage> Image;
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		return Image;
	}

	bool ExecutePreparedInt(asCScriptEngine* Engine, asCScriptFunction* Function, int32 Expected)
	{
		asIScriptContext* Context = Engine->CreateContext();
		if (!Context)
		{
			return false;
		}
		const bool bOk = Context->Prepare(Function) == 0
			&& Context->Execute() == asEXECUTION_FINISHED
			&& static_cast<int32>(Context->GetReturnDWord()) == Expected;
		Context->Release();
		return bOk;
	}

	asCGlobalProperty* DefineAtomicGlobal(FDetachedDefinitionFixture& Fixture, const TCHAR* Name)
	{
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Declaration;
		Declaration.StableScope = Fixture.Scope;
		Declaration.Name = Name;
		Declaration.Kind = AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::GlobalVariable;
		asSStableKey Key;
		if (Fixture.Context->GetIdentityRegistry().InternDeclaration(Declaration, Key)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			return nullptr;
		}
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor TypeUse;
		TypeUse.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		TypeUse.Primitive = AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32;
		TypeUse.Qualifiers = AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const;
		asSStableKey TypeKey;
		if (Fixture.Context->GetIdentityRegistry().InternTypeUse(TypeUse, TypeKey)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			return nullptr;
		}
		asCGlobalProperty* Global = nullptr;
		if (Fixture.Set->CreateGlobalProperty(
			Key, TypeKey, TCHAR_TO_UTF8(Name), "", Fixture.Set->Primitive(ttInt, true), Global)
			!= asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		return Global;
	}

	asSStableKey MakeAtomicMissingKey(uint8 Tag)
	{
		uint8 Bytes[32] = {};
		Bytes[0] = Tag;
		asSStableKey Key;
		asSStableKey::TryCreate(MakeArrayView(Bytes, 32), Key);
		return Key;
	}

	TUniquePtr<asCByteCodeImage> MakeAtomicReturnWithMissingSibling(asCScriptFunction* Function, int32 Value)
	{
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		if (Builder.AddFunctionRequirement(*Function, Slot) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, 0) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Push = ByteImm32(Value);
		if (Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Ret = ByteImm16(0);
		if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.EndFunction() != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		const asSStableKey Missing = MakeAtomicMissingKey(0x5A);
		if (Builder.BeginFunction(Missing, Missing, 4, 0) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand PushG = ByteImm32(7);
		if (Builder.Emit(asBC_PshC4, MakeArrayView(&PushG, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.EndFunction() != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		TUniquePtr<asCByteCodeImage> Image;
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		return Image;
	}
}



	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.MissingSiblingLeavesFUnpublishedThenRetrySucceeds", "[VM][VMAtomicLink]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		const auto Counts = Engine.Ptr->GetRegistrationCounts();
		TUniquePtr<asCByteCodeImage> Partial = MakeAtomicReturnWithMissingSibling(Function, 41);
		REQUIRE((Partial.Get()) != nullptr);
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Partial, Failed)) == (asEByteCodeLinkStatus::MissingDeclaration));
		CHECK((Failed) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())) == nullptr);
		CHECK(Engine.Ptr->GetRegistrationCounts() == Counts);
		TUniquePtr<asCByteCodeImage> Good = MakeAtomicReturn(Function, 42);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Good, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		REQUIRE((Snapshot) != nullptr);
		REQUIRE((Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())) != nullptr);
		CHECK(ExecutePreparedInt(Engine.Ptr, Function, 42));
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.UnboundNativeThenRetryAfterBind", "[VM][VMAtomicLink]")
	{
		GAtomicNativeCalls = 0;
		FDetachedDefinitionFixture Fixture;
		asSDefinitionParameter Params[2] = { MakeAtomicIntParam("a"), MakeAtomicIntParam("b") };
		Params[0].Type = Fixture.Set->Primitive(ttInt);
		Params[1].Type = Fixture.Set->Primitive(ttInt);
		asCScriptFunction* Add = Fixture.DefineFunction(
			TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(Params, 2));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT AddSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Add, AddSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand RightOp = ByteImm32(22);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&RightOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand LeftOp = ByteImm32(20);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&LeftOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, AddSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::MissingBinding));
		CHECK((Failed) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Run->GetStableKey())) == nullptr);
		CHECK((GAtomicNativeCalls) == (0));
		CHECK((Engine.Ptr->BindNativeFunction(Add->GetStableKey(), asFUNCTION(AtomicGenericAdd), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK(ExecutePreparedInt(Engine.Ptr, Run, 42));
		CHECK((GAtomicNativeCalls) == (1));
		CHECK((Add->sysFuncIntf) == nullptr);
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.ZeroDigestRequirementRejects", "[VM][VMAtomicLink]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Point = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		Fixture.DefineProperty(*Point, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = MakeAtomicReturn(Function, 42, Point);
		REQUIRE((Image.Get()) != nullptr);
		asSByteCodeRequirement* TypeReq = FindAtomicRequirement(*Image, asEByteCodeRequirementRole::Type, Point->GetStableKey());
		REQUIRE((TypeReq) != nullptr);
		TypeReq->Schema = {};
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Failed) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.FailedFingerprintQueryRejects", "[VM][VMAtomicLink]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Point = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		Fixture.DefineProperty(*Point, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FAtomicZeroDigest Provider;
		FNativeEngineOwner Engine;
		asCDefinitions* Installed = Fixture.Set.Get();
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = MakeAtomicReturn(Function, 42, Point);
		Installed->SetFingerprintDigestProvider(&Provider);
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Failed) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())) == nullptr);
		Installed->SetFingerprintDigestProvider(nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.WitnessCollisionRejectsDigestMatch", "[VM][VMAtomicLink]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Point = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		Fixture.DefineProperty(*Point, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = MakeAtomicReturn(Function, 42, Point);
		asSByteCodeRequirement* TypeReq = FindAtomicRequirement(*Image, asEByteCodeRequirementRole::Type, Point->GetStableKey());
		REQUIRE((TypeReq) != nullptr);
		CHECK(TypeReq->SchemaWitness.Num() > 0);
		TypeReq->SchemaWitness[0] ^= 0x5A;
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Failed) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.ReturnOnlyChangeRejects", "[VM][VMAtomicLink]")
	{
		FDetachedDefinitionFixture IntReturn;
		IntReturn.Scope = TEXT("vm-atomic-return");
		asCScriptFunction* Left = IntReturn.DefineFunction(
			TEXT("Read"), TEXT(""), asFUNC_SCRIPT, IntReturn.Set->Primitive(ttInt), {});
		CHECK(IntReturn.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = MakeAtomicReturn(Left, 42);
		FDetachedDefinitionFixture DoubleReturn;
		DoubleReturn.Scope = TEXT("vm-atomic-return");
		asCScriptFunction* Right = DoubleReturn.DefineFunction(
			TEXT("Read"), TEXT(""), asFUNC_SCRIPT, DoubleReturn.Set->Primitive(ttFloat64), {});
		CHECK(DoubleReturn.FinalizeAndFreeze());
		CHECK(Left->GetStableKey() == Right->GetStableKey());
		FNativeEngineOwner Engine;
		CHECK((Engine.Ptr->RegisterExternalDefinitions(DoubleReturn.TakeSet())) == (asERegistrationResult::Succeeded));
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Failed) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Right->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.OffsetOnlyPropertyChangeRejects", "[VM][VMAtomicLink]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Point = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		asCObjectProperty* Field = Fixture.DefineProperty(*Point, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT PropSlot = 0;
		asUINT FnSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Point, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddPropertyRequirement(*Point, *Field, PropSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Function, FnSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Push = ByteImm32(42);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeRequirement* PropReq = FindAtomicRole(*Image, asEByteCodeRequirementRole::Property);
		REQUIRE((PropReq) != nullptr);
		PropReq->NativeOffset += 4;
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Failed) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.PointeeOnlyChangeRejects", "[VM][VMAtomicLink]")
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
		TUniquePtr<asCByteCodeImage> Image = MakeAtomicReturn(RunA, 42, OwnerA);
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
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Failed) == nullptr);
		CHECK((EngineB.Ptr->FindPublishedExecutable(RunB->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.RetiredAndForeignReject", "[VM][VMAtomicLink]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = MakeAtomicReturn(Function, 42);
		FNativeEngineOwner Foreign;
		asCExecutableSnapshot* Missing = nullptr;
		CHECK((asLinkByteCodeImage(*Foreign.Ptr, *Image, Missing)) == (asEByteCodeLinkStatus::MissingDeclaration));
		CHECK((Missing) == nullptr);
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		Engine.Ptr->RetireExternalDefinitions();
		asCExecutableSnapshot* Retired = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Retired)) == (asEByteCodeLinkStatus::Retired));
		CHECK((Retired) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.FrozenTamperedMetadataRejects", "[VM][VMAtomicLink]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Point = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		Fixture.DefineProperty(*Point, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = MakeAtomicReturn(Function, 42, Point);
		asSSchemaHash Schema;
		TConstArrayView<uint8> Witness;
		CHECK((Point->TryGetSchemaHash(Schema, &Witness)) == (asEFingerprintStatus::Succeeded));
		CHECK(Point->localProperties.GetLength() > 0);
		Point->localProperties[0]->name = "tampered";
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Failed) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())) == nullptr);
		Point->localProperties[0]->name = "x";
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.FailedCandidateRestoresCountsAndSentinels", "[VM][VMAtomicLink]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Point = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		Fixture.DefineProperty(*Point, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCGlobalProperty* Global = DefineAtomicGlobal(Fixture, TEXT("Answer"));
		REQUIRE((Global) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		int32 Sentinel = 0x11223344;
		CHECK((Engine.Ptr->BindGlobalStorage(Global->GetStableKey(), &Sentinel)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT FnSlot = 0;
		asUINT GlobalSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Point, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Function, FnSlot)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeRequirement GlobalReq;
		GlobalReq.Role = asEByteCodeRequirementRole::Global;
		GlobalReq.Key = Global->GetStableKey();
		GlobalReq.Name = TEXT("Answer");
		CHECK((Builder.AddRequirement(GlobalReq, GlobalSlot)) == (asEByteCodeImageStatus::Succeeded));
		const asSStableKey Missing = MakeAtomicMissingKey(0x77);
		CHECK((Builder.BeginFunction(Missing, Missing, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Push = ByteImm32(1);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Bad;
		CHECK((Builder.Finish(Bad)) == (asEByteCodeImageStatus::Succeeded));
		const auto Counts = Engine.Ptr->GetRegistrationCounts();
		const int32 FunctionRefs = Function->externalRefCount.get();
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asEByteCodeLinkStatus::Succeeded) != (asLinkByteCodeImage(*Engine.Ptr, *Bad, Failed)));
		CHECK((Failed) == nullptr);
		CHECK(Engine.Ptr->GetRegistrationCounts() == Counts);
		CHECK((Function->externalRefCount.get()) == (FunctionRefs));
		CHECK((Sentinel) == (0x11223344));
		CHECK(Engine.Ptr->FindBoundGlobalStorage(Global->GetStableKey()) == &Sentinel);
		CHECK((Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.InstalledBodyRemainsCallableAfterFailedCandidate", "[VM][VMAtomicLink]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Good = MakeAtomicReturn(Function, 42);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Good, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Bad = MakeAtomicReturnWithMissingSibling(Function, 1);
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asEByteCodeLinkStatus::Succeeded) != (asLinkByteCodeImage(*Engine.Ptr, *Bad, Failed)));
		CHECK((Failed) == nullptr);
		REQUIRE((Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())) != nullptr);
		CHECK(ExecutePreparedInt(Engine.Ptr, Function, 42));
		CHECK((Function->scriptData == nullptr || Function->scriptData->byteCode.GetLength() == 0));
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMAtomicLink.TwoThreadsOnePublicationWinner", "[VM][VMAtomicLink]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = MakeAtomicReturn(Function, 42);
		std::atomic<int32> Ready{0};
		std::atomic<int32> Successes{0};
		std::atomic<int32> Conflicts{0};
		std::atomic<int32> Other{0};
		std::atomic<asCExecutableSnapshot*> Winner{nullptr};
		auto Worker = [&]()
		{
			Ready.fetch_add(1);
			while (Ready.load() < 2)
			{
			}
			asCExecutableSnapshot* Snapshot = nullptr;
			const asEByteCodeLinkStatus Status = asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot);
			if (Status == asEByteCodeLinkStatus::Succeeded)
			{
				Successes.fetch_add(1);
				asCExecutableSnapshot* Previous = Winner.exchange(Snapshot);
				if (Previous && Previous != Snapshot)
				{
					Previous->Release();
				}
			}
			else if (Status == asEByteCodeLinkStatus::BodyConflict)
			{
				Conflicts.fetch_add(1);
				if (Snapshot)
				{
					Snapshot->Release();
				}
			}
			else
			{
				Other.fetch_add(1);
				if (Snapshot)
				{
					Snapshot->Release();
				}
			}
		};
		std::thread First(Worker);
		std::thread Second(Worker);
		First.join();
		Second.join();
		CHECK((Successes.load()) == (1));
		CHECK((Conflicts.load()) == (1));
		CHECK((Other.load()) == (0));
		REQUIRE((Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())) != nullptr);
		CHECK(ExecutePreparedInt(Engine.Ptr, Function, 42));
		if (asCExecutableSnapshot* Held = Winner.load())
		{
			Held->Release();
		}
	}
}
