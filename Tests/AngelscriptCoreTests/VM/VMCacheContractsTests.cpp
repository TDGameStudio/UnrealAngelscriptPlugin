#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_bytecode_image_codec.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_metadata_fingerprint.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"
#include "frontend/AST/as_type_context.h"
#include "frontend/Sema/as_type_identity.h"

namespace AngelscriptCoreTests_VM_VMCacheContractsTests
{
namespace VMCacheContractsPrivate
{
	int32 GNativeCalls = 0;
	int32 GNativeLastA = 0;
	int32 GNativeLastB = 0;

	void ResetNative()
	{
		GNativeCalls = 0;
		GNativeLastA = 0;
		GNativeLastB = 0;
	}

	void GenericAdd(asIScriptGeneric* Generic)
	{
		const int32 A = static_cast<int32>(Generic->GetArgDWord(0));
		const int32 B = static_cast<int32>(Generic->GetArgDWord(1));
		++GNativeCalls;
		GNativeLastA = A;
		GNativeLastB = B;
		Generic->SetReturnDWord(static_cast<asDWORD>(A + B));
	}

	struct FZeroDigest final : AS_NAMESPACE_QUALIFIER asIFingerprintDigestProvider
	{
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest ComputeDigest(TConstArrayView<uint8>) const override
		{
			return {};
		}
	};

	asSDefinitionParameter MakeIntParam(const char* Name, asDWORD Flags = asTM_NONE)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = Name;
		Parameter.Flags = Flags;
		return Parameter;
	}

	asSStableKey MissingKey(uint8 Tag)
	{
		uint8 Bytes[32] = {};
		Bytes[0] = Tag;
		asSStableKey Key;
		asSStableKey::TryCreate(MakeArrayView(Bytes, 32), Key);
		return Key;
	}

	asCGlobalProperty* DefineGlobal(FDetachedDefinitionFixture& Fixture, const TCHAR* Name)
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

	asEByteCodeImageStatus AddGlobalRequirement(asCByteCodeImageBuilder& Builder, asCGlobalProperty& Global, asUINT& OutSlot)
	{
		asSByteCodeRequirement Requirement;
		Requirement.Role = asEByteCodeRequirementRole::Global;
		Requirement.Key = Global.GetStableKey();
		Requirement.Name = UTF8_TO_TCHAR(Global.name.AddressOf());
		return Builder.AddRequirement(Requirement, OutSlot);
	}

	asSByteCodeRequirement* FindRequirement(asCByteCodeImage& Image, asEByteCodeRequirementRole Role, const asSStableKey& Key)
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

	TUniquePtr<asCByteCodeImage> MakeReturn(
		asCScriptFunction* Function,
		int32 Value,
		asCTypeInfo* ExtraType = nullptr,
		asCScriptFunction* ExtraFunction = nullptr,
		const TCHAR* StringLiteral = nullptr)
	{
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		if (ExtraType && Builder.AddTypeRequirement(*ExtraType, Slot) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (ExtraFunction && Builder.AddFunctionRequirement(*ExtraFunction, Slot) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (StringLiteral && Builder.AddString(StringLiteral, Slot) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.AddFunctionRequirement(*Function, Slot) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, ByteArgumentDwords(*Function)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Push = ByteImm32(Value);
		if (Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Function));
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

	TUniquePtr<asCByteCodeImage> MakeNativeAddImage(asCScriptFunction* Run, asCScriptFunction* Add)
	{
		asCByteCodeImageBuilder Builder;
		asUINT AddSlot = 0;
		asUINT RunSlot = 0;
		if (Builder.AddFunctionRequirement(*Add, AddSlot) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.AddFunctionRequirement(*Run, RunSlot) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Right = ByteImm32(22);
		if (Builder.Emit(asBC_PshC4, MakeArrayView(&Right, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Left = ByteImm32(20);
		if (Builder.Emit(asBC_PshC4, MakeArrayView(&Left, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, AddSlot);
		if (Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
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

	TUniquePtr<asCByteCodeImage> MakeGlobalSetImage(asCScriptFunction* Run, asCGlobalProperty* Global)
	{
		asCByteCodeImageBuilder Builder;
		asUINT RunSlot = 0;
		asUINT GlobalSlot = 0;
		if (Builder.AddFunctionRequirement(*Run, RunSlot) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (AddGlobalRequirement(Builder, *Global, GlobalSlot) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand GlobalOp = ByteSlot(asEByteCodeOperandKind::GlobalSlot, GlobalSlot);
		asSByteCodeOperand SetG[2] = {GlobalOp, ByteImm32(42)};
		if (Builder.Emit(asBC_SetG4, MakeArrayView(SetG, 2)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Load[2] = {ByteLocal(0), GlobalOp};
		if (Builder.Emit(asBC_LdGRdR4, MakeArrayView(Load, 2)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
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

	TUniquePtr<asCByteCodeImage> MakeTwoBodiesLateMissing(asCScriptFunction* First)
	{
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		if (Builder.AddFunctionRequirement(*First, Slot) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.BeginFunction(First->GetStableKey(), First->GetStableKey(), 4, ByteArgumentDwords(*First)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Push = ByteImm32(7);
		if (Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*First));
		if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.EndFunction() != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		const asSStableKey Missing = MissingKey(0xA1);
		if (Builder.BeginFunction(Missing, Missing, 4, 0) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand PushMissing = ByteImm32(1);
		if (Builder.Emit(asBC_PshC4, MakeArrayView(&PushMissing, 1)) != asEByteCodeImageStatus::Succeeded)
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

	bool ExecuteInt(asCScriptEngine* Engine, asCScriptFunction* Function, int32 Expected)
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

	struct alignas(8) FCacheNativeRecord
	{
		uint8 Tag;
		int32 Value;
	};

	asCObjectType* DefineNativeRecord(FDetachedDefinitionFixture& Fixture, int Offset)
	{
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = Fixture.Scope;
		Descriptor.Name = TEXT("CacheNativeRecord");
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
		asSStableKey Key;
		if (Fixture.Context->GetIdentityRegistry().InternNominalType(Descriptor, Key)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			return nullptr;
		}
		asCObjectType* Type = nullptr;
		if (Fixture.Set->CreateObjectType(Key, "CacheNativeRecord", "", asOBJ_VALUE | asOBJ_APP_CLASS, Type)
			!= asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		if (Fixture.Set->SetNativeLayout(*Type, sizeof(FCacheNativeRecord), alignof(FCacheNativeRecord))
			!= asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		asSNativePropertyAddress Address;
		Address.Mode = asENativeAddressMode::Direct;
		Address.Offset = Offset;
		asCObjectProperty* Property = nullptr;
		if (Fixture.Set->DefineNativeProperty(*Type, "Value", Fixture.Set->Primitive(ttInt), Address, Property)
			!= asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		return Type;
	}

	FString GGenericError;

	asCObjectType* DefineGenericIntBox(FDetachedDefinitionFixture& Fixture, TUniquePtr<asCDefinitions>& OutHost)
	{
		GGenericError.Reset();
		if (!Fixture.BindContext())
		{
			GGenericError = TEXT("bind-context");
			return nullptr;
		}
		OutHost = asCDefinitions::Create();
		if (OutHost->SetIdentityContext(Fixture.Context) != asEDefinitionResult::Succeeded)
		{
			GGenericError = TEXT("host-context");
			return nullptr;
		}
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = Fixture.Scope;
		Descriptor.Name = TEXT("CacheBox");
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
		Descriptor.GenericArity = 1;
		asSStableKey TemplateKey;
		if (Fixture.Context->GetIdentityRegistry().InternNominalType(Descriptor, TemplateKey)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			GGenericError = TEXT("intern-template");
			return nullptr;
		}
		asCObjectType* Template = nullptr;
		if (OutHost->CreateObjectType(TemplateKey, "CacheBox", "", asOBJ_VALUE | asOBJ_TEMPLATE, Template)
			!= asEDefinitionResult::Succeeded)
		{
			GGenericError = TEXT("create-template");
			return nullptr;
		}
		if (OutHost->SetTypeDeclarationFacts(*Template, AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct, 1)
			!= asEDefinitionResult::Succeeded)
		{
			GGenericError = TEXT("template-facts");
			return nullptr;
		}
		if (OutHost->SetFixedTemplateLayout(*Template, 16, 8) != asEDefinitionResult::Succeeded)
		{
			GGenericError = TEXT("template-layout");
			return nullptr;
		}
		if (OutHost->FinalizeLayouts() != asEDefinitionResult::Succeeded)
		{
			GGenericError = TEXT("host-finalize");
			return nullptr;
		}
		if (OutHost->Freeze() != asEDefinitionResult::Succeeded)
		{
			GGenericError = TEXT("host-freeze");
			return nullptr;
		}
		if (Fixture.Set->AddDependency(OutHost.Get()) != asEDefinitionResult::Succeeded)
		{
			GGenericError = TEXT("add-dependency");
			return nullptr;
		}
		AS_NAMESPACE_QUALIFIER asSStableKey Argument;
		if (Fixture.Context->InternPrimitiveTypeUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, Argument)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			GGenericError = TEXT("intern-arg");
			return nullptr;
		}
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Use;
		Use.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;
		Use.Declaration = TemplateKey;
		Use.Arguments.Add(Argument);
		asSStableKey InstanceUse;
		if (Fixture.Context->GetIdentityRegistry().InternTypeUse(Use, InstanceUse)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			GGenericError = TEXT("intern-use");
			return nullptr;
		}
		asCObjectType* Instance = nullptr;
		asCDataType ArgumentType = Fixture.Set->Primitive(ttInt);
		const asEDefinitionResult InstanceStatus = Fixture.Set->CreateTemplateInstance(
			*Template, InstanceUse, MakeArrayView(&ArgumentType, 1), Instance);
		if (InstanceStatus != asEDefinitionResult::Succeeded)
		{
			GGenericError = FString::Printf(TEXT("instance-%d"), int32(InstanceStatus));
			return nullptr;
		}
		return Instance;
	}
}



	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.NamespacedStringAndGenericExecuteOnFreshEngineAfterProducerRelease", "[VM][VMCacheContracts]")
	{
		TArray<uint8> Bytes;
		asSStableKey RunKey;
		asSStableKey TypeKey;
		{
			FDetachedDefinitionFixture Fixture;
			Fixture.Scope = TEXT("vm-cache-contracts");
			TUniquePtr<asCDefinitions> Host;
			asCObjectType* Box = VMCacheContractsPrivate::DefineGenericIntBox(Fixture, Host);
			CHECK(Box != nullptr);
			asCScriptFunction* Run = Fixture.DefineFunction(
				TEXT("Run"), TEXT("Game.Cache"), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
			CHECK(Fixture.FinalizeAndFreeze());
			RunKey = Run->GetStableKey();
			TypeKey = Box->GetStableKey();
			FNativeEngineOwner EngineA;
			CHECK((RegisterCompiledDefinitions(*EngineA.Ptr, MoveTemp(Host))) == (asERegistrationResult::Succeeded));
			CHECK((RegisterCompiledDefinitions(*EngineA.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
			TUniquePtr<asCByteCodeImage> Image = VMCacheContractsPrivate::MakeReturn(Run, 42, Box, nullptr, TEXT("cache-token"));
			REQUIRE((Image.Get()) != nullptr);
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*EngineA.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			CHECK(VMCacheContractsPrivate::ExecuteInt(EngineA.Ptr, Run, 42));
			CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
			if (Snapshot) Snapshot->Release();
		}
		FDetachedDefinitionFixture FixtureB;
		FixtureB.Scope = TEXT("vm-cache-contracts");
		TUniquePtr<asCDefinitions> HostB;
		asCObjectType* BoxB = VMCacheContractsPrivate::DefineGenericIntBox(FixtureB, HostB);
		CHECK(BoxB != nullptr);
		asCScriptFunction* RunB = FixtureB.DefineFunction(
			TEXT("Run"), TEXT("Game.Cache"), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {});
		CHECK(FixtureB.FinalizeAndFreeze());
		CHECK(RunB->GetStableKey() == RunKey);
		CHECK(BoxB->GetStableKey() == TypeKey);
		FNativeEngineOwner EngineB;
		CHECK((RegisterCompiledDefinitions(*EngineB.Ptr, MoveTemp(HostB))) == (asERegistrationResult::Succeeded));
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(FixtureB.TakeSet())) == (asERegistrationResult::Succeeded));
		CHECK(EngineB.Ptr->FindFunction(RunKey) == RunB);
		CHECK(EngineB.Ptr->FindType(TypeKey) == BoxB);
		CHECK(RunB->GetId() != 0);
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		CHECK(Decoded->Strings.Contains(TEXT("cache-token")));
		asCExecutableSnapshot* SnapshotB = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, SnapshotB)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK(SnapshotB->FindFunction(RunKey) == RunB);
		CHECK(SnapshotB->Types.FindRef(TypeKey) == BoxB);
		CHECK(VMCacheContractsPrivate::ExecuteInt(EngineB.Ptr, RunB, 42));
		if (SnapshotB) SnapshotB->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.NativeCallbackAndGlobalStorageUseBPointers", "[VM][VMCacheContracts]")
	{
		VMCacheContractsPrivate::ResetNative();
		TArray<uint8> Bytes;
		asSStableKey RunKey;
		asSStableKey AddKey;
		asSStableKey GlobalKey;
		{
			FDetachedDefinitionFixture Fixture;
			Fixture.Scope = TEXT("vm-cache-native");
			asSDefinitionParameter Params[2] = {
				VMCacheContractsPrivate::MakeIntParam("a"),
				VMCacheContractsPrivate::MakeIntParam("b")
			};
			Params[0].Type = Fixture.Set->Primitive(ttInt);
			Params[1].Type = Fixture.Set->Primitive(ttInt);
			asCScriptFunction* Add = Fixture.DefineFunction(
				TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(Params, 2));
			asCScriptFunction* Run = Fixture.DefineFunction(
				TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
			asCGlobalProperty* Global = VMCacheContractsPrivate::DefineGlobal(Fixture, TEXT("Cell"));
			REQUIRE((Global) != nullptr);
			CHECK(Fixture.FinalizeAndFreeze());
			RunKey = Run->GetStableKey();
			AddKey = Add->GetStableKey();
			GlobalKey = Global->GetStableKey();
			FNativeEngineOwner EngineA;
			CHECK((RegisterCompiledDefinitions(*EngineA.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
			CHECK((EngineA.Ptr->BindNativeFunction(Add->GetStableKey(), asFUNCTION(VMCacheContractsPrivate::GenericAdd), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
			int32 StorageA = 7;
			int32 UnrelatedA = 0x11111111;
			CHECK((EngineA.Ptr->BindGlobalStorage(Global->GetStableKey(), &StorageA)) == (asEByteCodeLinkStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Image = VMCacheContractsPrivate::MakeNativeAddImage(Run, Add);
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*EngineA.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			CHECK(VMCacheContractsPrivate::ExecuteInt(EngineA.Ptr, Run, 42));
			CHECK((VMCacheContractsPrivate::GNativeCalls) == (1));
			CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
			if (Snapshot) Snapshot->Release();
			(void)UnrelatedA;
		}
		VMCacheContractsPrivate::ResetNative();
		FDetachedDefinitionFixture FixtureB;
		FixtureB.Scope = TEXT("vm-cache-native");
		asSDefinitionParameter ParamsB[2] = {
			VMCacheContractsPrivate::MakeIntParam("a"),
			VMCacheContractsPrivate::MakeIntParam("b")
		};
		ParamsB[0].Type = FixtureB.Set->Primitive(ttInt);
		ParamsB[1].Type = FixtureB.Set->Primitive(ttInt);
		asCScriptFunction* AddB = FixtureB.DefineFunction(
			TEXT("Add"), TEXT(""), asFUNC_SYSTEM, FixtureB.Set->Primitive(ttInt), MakeArrayView(ParamsB, 2));
		asCScriptFunction* RunB = FixtureB.DefineFunction(
			TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {});
		asCGlobalProperty* GlobalB = VMCacheContractsPrivate::DefineGlobal(FixtureB, TEXT("Cell"));
		asCGlobalProperty* Unrelated = VMCacheContractsPrivate::DefineGlobal(FixtureB, TEXT("Keep"));
		CHECK(FixtureB.FinalizeAndFreeze());
		CHECK(RunB->GetStableKey() == RunKey);
		CHECK(AddB->GetStableKey() == AddKey);
		CHECK(GlobalB->GetStableKey() == GlobalKey);
		FNativeEngineOwner EngineB;
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(FixtureB.TakeSet())) == (asERegistrationResult::Succeeded));
		CHECK((EngineB.Ptr->BindNativeFunction(AddB->GetStableKey(), asFUNCTION(VMCacheContractsPrivate::GenericAdd), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		int32 StorageB = 9;
		int32 UnrelatedB = 0x22222222;
		CHECK((EngineB.Ptr->BindGlobalStorage(GlobalB->GetStableKey(), &StorageB)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((EngineB.Ptr->BindGlobalStorage(Unrelated->GetStableKey(), &UnrelatedB)) == (asEByteCodeLinkStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* SnapshotB = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, SnapshotB)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK(SnapshotB->FindFunction(RunKey) == RunB);
		CHECK(SnapshotB->FindFunction(AddKey) == AddB);
		CHECK(VMCacheContractsPrivate::ExecuteInt(EngineB.Ptr, RunB, 42));
		CHECK((VMCacheContractsPrivate::GNativeCalls) == (1));
		CHECK((VMCacheContractsPrivate::GNativeLastA) == (20));
		CHECK((VMCacheContractsPrivate::GNativeLastB) == (22));
		CHECK((UnrelatedB) == (0x22222222));
		if (SnapshotB) SnapshotB->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.FuncdefAndMethodSignatureResolveOnB", "[VM][VMCacheContracts]")
	{
		TArray<uint8> Bytes;
		asSStableKey RunKey;
		asSStableKey MethodKey;
		{
			FDetachedDefinitionFixture Fixture;
			Fixture.Scope = TEXT("vm-cache-funcdef");
			asCObjectType* Point = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
			Fixture.DefineProperty(*Point, "x", Fixture.Set->Primitive(ttInt));
			asCScriptFunction* Method = Fixture.DefineFunction(
				TEXT("Read"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Point);
			asCScriptFunction* Signature = Fixture.DefineFunction(
				TEXT("Callback"), TEXT(""), asFUNC_CALLABLE_SIGNATURE, Fixture.Set->Primitive(ttInt), {});
			AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor TypeDescriptor;
			TypeDescriptor.StableScope = Fixture.Scope;
			TypeDescriptor.Name = TEXT("CallbackType");
			TypeDescriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::CallableType;
			asSStableKey TypeKey;
			CHECK((Fixture.Context->GetIdentityRegistry().InternNominalType(TypeDescriptor, TypeKey)) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
			asCCallableType* CallableType = nullptr;
			CHECK((Fixture.Set->CreateCallableType(TypeKey, "CallbackType", "", *Signature, CallableType)) == (asEDefinitionResult::Succeeded));
			asCScriptFunction* Run = Fixture.DefineFunction(
				TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
			CHECK(Fixture.FinalizeAndFreeze());
			RunKey = Run->GetStableKey();
			MethodKey = Method->GetStableKey();
			FNativeEngineOwner EngineA;
			CHECK((RegisterCompiledDefinitions(*EngineA.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
			TUniquePtr<asCByteCodeImage> Image = VMCacheContractsPrivate::MakeReturn(Run, 42, Point, Method);
			CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		}
		FDetachedDefinitionFixture FixtureB;
		FixtureB.Scope = TEXT("vm-cache-funcdef");
		asCObjectType* PointB = FixtureB.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		FixtureB.DefineProperty(*PointB, "x", FixtureB.Set->Primitive(ttInt));
		asCScriptFunction* MethodB = FixtureB.DefineFunction(
			TEXT("Read"), TEXT(""), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {}, PointB);
		asCScriptFunction* SignatureB = FixtureB.DefineFunction(
			TEXT("Callback"), TEXT(""), asFUNC_CALLABLE_SIGNATURE, FixtureB.Set->Primitive(ttInt), {});
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor TypeDescriptorB;
		TypeDescriptorB.StableScope = FixtureB.Scope;
		TypeDescriptorB.Name = TEXT("CallbackType");
		TypeDescriptorB.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::CallableType;
		asSStableKey TypeKeyB;
		CHECK((FixtureB.Context->GetIdentityRegistry().InternNominalType(TypeDescriptorB, TypeKeyB)) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		asCCallableType* CallableTypeB = nullptr;
		CHECK((FixtureB.Set->CreateCallableType(TypeKeyB, "CallbackType", "", *SignatureB, CallableTypeB)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* RunB = FixtureB.DefineFunction(
			TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {});
		CHECK(FixtureB.FinalizeAndFreeze());
		FNativeEngineOwner EngineB;
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(FixtureB.TakeSet())) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* SnapshotB = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, SnapshotB)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK(SnapshotB->FindFunction(RunKey) == RunB);
		CHECK(SnapshotB->FindFunction(MethodKey) == MethodB);
		CHECK(VMCacheContractsPrivate::ExecuteInt(EngineB.Ptr, RunB, 42));
		if (SnapshotB) SnapshotB->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.MissingTypeRejectsWithoutInstalling", "[VM][VMCacheContracts]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Point = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		Fixture.DefineProperty(*Point, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = VMCacheContractsPrivate::MakeReturn(Run, 42, Point);
		FNativeEngineOwner Engine;
		asCScriptFunction* OnlyRun = Engine.Ptr->FindFunction(Run->GetStableKey());
		CHECK((OnlyRun) == nullptr);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::MissingDeclaration));
		CHECK((Snapshot) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Run->GetStableKey())) == nullptr);
		CHECK((Engine.Ptr->FindType(Point->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.ChangedReturnSameFunctionKeyRejects", "[VM][VMCacheContracts]")
	{
		FDetachedDefinitionFixture IntReturn;
		IntReturn.Scope = TEXT("vm-cache-return");
		asCScriptFunction* Left = IntReturn.DefineFunction(
			TEXT("Read"), TEXT(""), asFUNC_SCRIPT, IntReturn.Set->Primitive(ttInt), {});
		CHECK(IntReturn.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = VMCacheContractsPrivate::MakeReturn(Left, 42);
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		FDetachedDefinitionFixture DoubleReturn;
		DoubleReturn.Scope = TEXT("vm-cache-return");
		asCScriptFunction* Right = DoubleReturn.DefineFunction(
			TEXT("Read"), TEXT(""), asFUNC_SCRIPT, DoubleReturn.Set->Primitive(ttFloat64), {});
		CHECK(DoubleReturn.FinalizeAndFreeze());
		CHECK(Left->GetStableKey() == Right->GetStableKey());
		FNativeEngineOwner EngineB;
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(DoubleReturn.TakeSet())) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Failed)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Failed) == nullptr);
		CHECK((EngineB.Ptr->FindPublishedExecutable(Right->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.ChangedParameterModeRejects", "[VM][VMCacheContracts]")
	{
		FDetachedDefinitionFixture InRef;
		InRef.Scope = TEXT("vm-cache-mode");
		asSDefinitionParameter InParam = VMCacheContractsPrivate::MakeIntParam("value", asTM_INREF);
		InParam.Type = InRef.Set->Primitive(ttInt);
		InParam.Type.MakeReference(true);
		asCScriptFunction* Left = InRef.DefineFunction(
			TEXT("Write"), TEXT(""), asFUNC_SCRIPT, InRef.Set->Primitive(ttInt), MakeArrayView(&InParam, 1));
		CHECK(InRef.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = VMCacheContractsPrivate::MakeReturn(Left, 42);
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		FDetachedDefinitionFixture OutRef;
		OutRef.Scope = TEXT("vm-cache-mode");
		asSDefinitionParameter OutParam = VMCacheContractsPrivate::MakeIntParam("value", asTM_OUTREF);
		OutParam.Type = OutRef.Set->Primitive(ttInt);
		OutParam.Type.MakeReference(true);
		asCScriptFunction* Right = OutRef.DefineFunction(
			TEXT("Write"), TEXT(""), asFUNC_SCRIPT, OutRef.Set->Primitive(ttInt), MakeArrayView(&OutParam, 1));
		CHECK(OutRef.FinalizeAndFreeze());
		FNativeEngineOwner EngineB;
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(OutRef.TakeSet())) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Failed = nullptr;
		const asEByteCodeLinkStatus Status = asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Failed);
		CHECK((Status == asEByteCodeLinkStatus::SchemaMismatch || Status == asEByteCodeLinkStatus::MissingDeclaration));
		CHECK((Failed) == nullptr);
		CHECK((EngineB.Ptr->FindPublishedExecutable(Right->GetStableKey())) == nullptr);
		CHECK((EngineB.Ptr->FindPublishedExecutable(Left->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.OffsetOnlyNativeLayoutRejects", "[VM][VMCacheContracts]")
	{
		FDetachedDefinitionFixture FixtureA;
		FixtureA.Scope = TEXT("vm-cache-offset");
		asCObjectType* TypeA = VMCacheContractsPrivate::DefineNativeRecord(
			FixtureA, static_cast<int>(offsetof(VMCacheContractsPrivate::FCacheNativeRecord, Value)));
		asCScriptFunction* RunA = FixtureA.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureA.Set->Primitive(ttInt), {});
		CHECK(FixtureA.FinalizeAndFreeze());
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		asUINT PropSlot = 0;
		CHECK((Builder.AddTypeRequirement(*TypeA, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*RunA, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		asCObjectProperty* PropertyA = TypeA->localProperties.GetLength() > 0
			? TypeA->localProperties[0]
			: (TypeA->properties.GetLength() > 0 ? TypeA->properties[0] : nullptr);
		REQUIRE((PropertyA) != nullptr);
		CHECK((Builder.AddPropertyRequirement(*TypeA, *PropertyA, PropSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(RunA->GetStableKey(), RunA->GetStableKey(), 4, ByteArgumentDwords(*RunA))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Push = ByteImm32(42);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*RunA));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		FDetachedDefinitionFixture FixtureB;
		FixtureB.Scope = TEXT("vm-cache-offset");
		asCObjectType* TypeB = VMCacheContractsPrivate::DefineNativeRecord(FixtureB, 0);
		asCScriptFunction* RunB = FixtureB.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {});
		CHECK(FixtureB.FinalizeAndFreeze());
		FNativeEngineOwner EngineB;
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(FixtureB.TakeSet())) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Failed)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Failed) == nullptr);
		CHECK((EngineB.Ptr->FindPublishedExecutable(RunB->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.InjectedEqualDigestDifferentWitnessRejects", "[VM][VMCacheContracts]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Point = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		Fixture.DefineProperty(*Point, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = VMCacheContractsPrivate::MakeReturn(Run, 42, Point);
		asSByteCodeRequirement* TypeReq = VMCacheContractsPrivate::FindRequirement(
			*Image, asEByteCodeRequirementRole::Type, Point->GetStableKey());
		REQUIRE((TypeReq) != nullptr);
		CHECK(TypeReq->SchemaWitness.Num() > 0);
		TypeReq->SchemaWitness[0] ^= 0x5A;
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Failed) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Run->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.FailedFingerprintQueryRejects", "[VM][VMCacheContracts]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Point = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		Fixture.DefineProperty(*Point, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		VMCacheContractsPrivate::FZeroDigest Provider;
		FNativeEngineOwner Engine;
		asCDefinitions* Installed = Fixture.Set.Get();
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = VMCacheContractsPrivate::MakeReturn(Run, 42, Point);
		Installed->SetFingerprintDigestProvider(&Provider);
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Failed) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Run->GetStableKey())) == nullptr);
		Installed->SetFingerprintDigestProvider(nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.ForeignAttachedImageRejectsOnSecondEngine", "[VM][VMCacheContracts]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner EngineA;
		asCDefinitions* Installed = Fixture.Set.Get();
		CHECK((RegisterCompiledDefinitions(*EngineA.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		FNativeEngineOwner EngineB;
		CHECK((RegisterCompiledDefinitions(*EngineB.Ptr, *Installed)) == (asERegistrationResult::ForeignEngine));
		TUniquePtr<asCByteCodeImage> Image = VMCacheContractsPrivate::MakeReturn(Run, 42);
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::MissingDeclaration));
		CHECK((Failed) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.MalformedPointerProfileRejects", "[VM][VMCacheContracts]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = VMCacheContractsPrivate::MakeReturn(Run, 42);
		Image->PointerByteSize = 4;
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::InvalidArgument));
		CHECK((Failed) == nullptr);
		CHECK((Engine.Ptr->FindPublishedExecutable(Run->GetStableKey())) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.LateMissingFunctionLeavesInstalledBodyAndSentinel", "[VM][VMCacheContracts]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCGlobalProperty* Global = VMCacheContractsPrivate::DefineGlobal(Fixture, TEXT("Cell"));
		REQUIRE((Global) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		int32 Sentinel = 0x11223344;
		CHECK((Engine.Ptr->BindGlobalStorage(Global->GetStableKey(), &Sentinel)) == (asEByteCodeLinkStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Good = VMCacheContractsPrivate::MakeReturn(Run, 42);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Good, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK(VMCacheContractsPrivate::ExecuteInt(Engine.Ptr, Run, 42));
		const auto Counts = Engine.Ptr->GetRegistrationCounts();
		TUniquePtr<asCByteCodeImage> Bad = VMCacheContractsPrivate::MakeTwoBodiesLateMissing(Run);
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asEByteCodeLinkStatus::Succeeded) != (asLinkByteCodeImage(*Engine.Ptr, *Bad, Failed)));
		CHECK((Failed) == nullptr);
		CHECK(Engine.Ptr->GetRegistrationCounts() == Counts);
		CHECK((Sentinel) == (0x11223344));
		CHECK(Engine.Ptr->FindBoundGlobalStorage(Global->GetStableKey()) == &Sentinel);
		REQUIRE((Engine.Ptr->FindPublishedExecutable(Run->GetStableKey())) != nullptr);
		CHECK(VMCacheContractsPrivate::ExecuteInt(Engine.Ptr, Run, 42));
		if (Snapshot) Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.DecodeDoesNotCreateDefinitionsOnB", "[VM][VMCacheContracts]")
	{
		TArray<uint8> Bytes;
		asSStableKey RunKey;
		{
			FDetachedDefinitionFixture Fixture;
			asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
			CHECK(Fixture.FinalizeAndFreeze());
			RunKey = Run->GetStableKey();
			TUniquePtr<asCByteCodeImage> Image = VMCacheContractsPrivate::MakeReturn(Run, 42);
			CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		}
		FNativeEngineOwner EngineB;
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EngineB.Ptr->FindFunction(RunKey)) == nullptr);
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*EngineB.Ptr, *Decoded, Failed)) == (asEByteCodeLinkStatus::MissingDeclaration));
		CHECK((Failed) == nullptr);
		CHECK((EngineB.Ptr->FindFunction(RunKey)) == nullptr);
		CHECK((EngineB.Ptr->FindPublishedExecutable(RunKey)) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCacheContracts.VersionOneBytesRejectDecode", "[VM][VMCacheContracts]")
	{
		asCByteCodeImage Empty;
		Empty.PointerByteSize = 8;
		Empty.bFloatIsFloat64 = true;
		TArray<uint8> Encoded;
		CHECK((asCByteCodeImageCodec::Encode(Empty, Encoded)) == (asEByteCodeImageStatus::Succeeded));
		CHECK(Encoded.Num() > 5);
		Encoded[4] = 1;
		Encoded[5] = 0;
		TUniquePtr<asCByteCodeImage> Rejected;
		CHECK((asCByteCodeImageCodec::Decode(Encoded, Rejected)) == (asEByteCodeImageStatus::UnknownVersion));
		CHECK((Rejected.Get()) == nullptr);
	}
}
