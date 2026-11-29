#include "TestHarness.h"
#include "as_metadata_fingerprint.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "frontend/AST/as_type_context.h"


struct alignas(8) FNativeRecord
{
	uint8 Tag;
	int32 Value;
	double Weight;
};

struct FNativeInner
{
	int32 Value;
};

struct FNativeOuterInline
{
	FNativeInner Inner;
};

struct FNativeOuterIndirect
{
	FNativeInner* Inner;
};

namespace VMNativeLayoutTestHelpers
{
struct FNativeType
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TUniquePtr<asCDefinitions> Set = asCDefinitions::Create();
	asCObjectType* Type = nullptr;

	bool CreateNative(const TCHAR* Name, asUINT Size, asUINT Alignment)
	{
		if (Set->SetIdentityContext(Context) != asEDefinitionResult::Succeeded) return false;
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("vm-native-layout");
		Descriptor.Name = Name;
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		return Context->GetIdentityRegistry().InternNominalType(Descriptor, Key) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded
			&& Set->CreateObjectType(Key, TCHAR_TO_UTF8(Name), "", asOBJ_VALUE | asOBJ_APP_CLASS, Type) == asEDefinitionResult::Succeeded
			&& Set->SetNativeLayout(*Type, Size, Alignment) == asEDefinitionResult::Succeeded;
	}

	asEDefinitionResult Direct(const char* Name, eTokenType Token, int Offset, asCObjectProperty*& Out)
	{
		asSNativePropertyAddress Address;
		Address.Mode = asENativeAddressMode::Direct;
		Address.Offset = Offset;
		return Set->DefineNativeProperty(*Type, Name, Set->Primitive(Token), Address, Out);
	}
};



TEST_CASE("AngelscriptCore.Definitions.VMNativeLayout.NativeRecordPreservesHostOffsetsAndPadding", "[Definitions][VMNativeLayout]")
{
	FNativeType Fixture;
	CHECK(Fixture.CreateNative(TEXT("NativeRecord"), sizeof(FNativeRecord), alignof(FNativeRecord)));
	asCObjectProperty* Tag = nullptr;
	asCObjectProperty* Value = nullptr;
	asCObjectProperty* Weight = nullptr;
	CHECK(Fixture.Direct("Tag", ttUInt8, static_cast<int>(offsetof(FNativeRecord, Tag)), Tag) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Direct("Value", ttInt, static_cast<int>(offsetof(FNativeRecord, Value)), Value) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Direct("Weight", ttFloat64, static_cast<int>(offsetof(FNativeRecord, Weight)), Weight) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->Freeze() == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Type->size == static_cast<int>(sizeof(FNativeRecord)));
	CHECK(Fixture.Type->alignment == static_cast<int>(alignof(FNativeRecord)));
	CHECK(Tag->byteOffset == static_cast<int>(offsetof(FNativeRecord, Tag)));
	CHECK(Value->byteOffset == static_cast<int>(offsetof(FNativeRecord, Value)));
	CHECK(Weight->byteOffset == static_cast<int>(offsetof(FNativeRecord, Weight)));

	FNativeRecord Record;
	FMemory::Memset(&Record, 0xAA, sizeof(Record));
	Record.Tag = 7;
	Record.Value = 42;
	Record.Weight = 1.5;
	uint8* Base = reinterpret_cast<uint8*>(&Record);
	CHECK(*reinterpret_cast<uint8*>(Base + Tag->byteOffset) == static_cast<uint8>(7));
	CHECK(*reinterpret_cast<int32*>(Base + Value->byteOffset) == 42);
	CHECK(Record.Weight == *reinterpret_cast<double*>(Base + Weight->byteOffset));
	for (int32 Index = 1; Index < static_cast<int32>(offsetof(FNativeRecord, Value)); ++Index)
	{
		CHECK(Base[Index] == static_cast<uint8>(0xAA));
	}
}

TEST_CASE("AngelscriptCore.Definitions.VMNativeLayout.CompositeInlineAndIndirectHaveDistinctLayoutWitnesses", "[Definitions][VMNativeLayout]")
{
	FNativeType InlineType;
	CHECK(InlineType.CreateNative(TEXT("OuterInline"), sizeof(FNativeOuterInline), alignof(FNativeOuterInline)));
	asCObjectType* InnerType = nullptr;
	AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor InnerDesc;
	InnerDesc.StableScope = TEXT("vm-native-layout");
	InnerDesc.Name = TEXT("Inner");
	InnerDesc.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
	AS_NAMESPACE_QUALIFIER asSStableKey InnerKey;
	CHECK(InlineType.Context->GetIdentityRegistry().InternNominalType(InnerDesc, InnerKey) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	CHECK(InlineType.Set->CreateObjectType(InnerKey, "Inner", "", asOBJ_VALUE | asOBJ_APP_CLASS, InnerType) == asEDefinitionResult::Succeeded);
	CHECK(InlineType.Set->SetNativeLayout(*InnerType, sizeof(FNativeInner), alignof(FNativeInner)) == asEDefinitionResult::Succeeded);
	asCObjectProperty* InnerValue = nullptr;
	asSNativePropertyAddress InnerAddress;
	InnerAddress.Mode = asENativeAddressMode::Direct;
	InnerAddress.Offset = static_cast<int>(offsetof(FNativeInner, Value));
	CHECK(InlineType.Set->DefineNativeProperty(*InnerType, "Value", InlineType.Set->Primitive(ttInt), InnerAddress, InnerValue) == asEDefinitionResult::Succeeded);
	asCObjectProperty* InlineMember = nullptr;
	asSNativePropertyAddress InlineAddress;
	InlineAddress.Mode = asENativeAddressMode::CompositeInline;
	InlineAddress.Offset = static_cast<int>(offsetof(FNativeOuterInline, Inner));
	InlineAddress.MemberOffset = static_cast<int>(offsetof(FNativeInner, Value));
	InlineAddress.CompositeStorageType = InnerType;
	CHECK(InlineType.Set->DefineNativeProperty(*InlineType.Type, "Value", InlineType.Set->Primitive(ttInt), InlineAddress, InlineMember) == asEDefinitionResult::Succeeded);
	CHECK(InlineType.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(InlineType.Set->Freeze() == asEDefinitionResult::Succeeded);

	FNativeType IndirectType;
	CHECK(IndirectType.CreateNative(TEXT("OuterIndirect"), sizeof(FNativeOuterIndirect), alignof(FNativeOuterIndirect)));
	asCObjectType* IndirectInner = nullptr;
	AS_NAMESPACE_QUALIFIER asSStableKey IndirectInnerKey;
	CHECK(IndirectType.Context->GetIdentityRegistry().InternNominalType(InnerDesc, IndirectInnerKey) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	CHECK(IndirectType.Set->CreateObjectType(IndirectInnerKey, "Inner", "", asOBJ_VALUE | asOBJ_APP_CLASS, IndirectInner) == asEDefinitionResult::Succeeded);
	CHECK(IndirectType.Set->SetNativeLayout(*IndirectInner, sizeof(FNativeInner), alignof(FNativeInner)) == asEDefinitionResult::Succeeded);
	asCObjectProperty* IndirectInnerValue = nullptr;
	CHECK(IndirectType.Set->DefineNativeProperty(*IndirectInner, "Value", IndirectType.Set->Primitive(ttInt), InnerAddress, IndirectInnerValue) == asEDefinitionResult::Succeeded);
	asCObjectProperty* IndirectMember = nullptr;
	asSNativePropertyAddress IndirectAddress;
	IndirectAddress.Mode = asENativeAddressMode::CompositeIndirect;
	IndirectAddress.Offset = static_cast<int>(offsetof(FNativeOuterIndirect, Inner));
	IndirectAddress.MemberOffset = static_cast<int>(offsetof(FNativeInner, Value));
	IndirectAddress.CompositeStorageType = IndirectInner;
	CHECK(IndirectType.Set->DefineNativeProperty(*IndirectType.Type, "Value", IndirectType.Set->Primitive(ttInt), IndirectAddress, IndirectMember) == asEDefinitionResult::Succeeded);
	CHECK(IndirectType.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(IndirectType.Set->Freeze() == asEDefinitionResult::Succeeded);

	AS_NAMESPACE_QUALIFIER asSLayoutHash InlineHash;
	AS_NAMESPACE_QUALIFIER asSLayoutHash IndirectHash;
	TConstArrayView<uint8> InlineWitness;
	TConstArrayView<uint8> IndirectWitness;
	CHECK(InlineType.Type->TryGetLayoutHash(InlineHash, &InlineWitness) == AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded);
	CHECK(IndirectType.Type->TryGetLayoutHash(IndirectHash, &IndirectWitness) == AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded);
	CHECK(CompareLayoutFingerprints(InlineHash, InlineWitness, IndirectHash, IndirectWitness) == AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Different);
	CHECK(InlineMember->nativeAddressMode == asENativeAddressMode::CompositeInline);
	CHECK(IndirectMember->nativeAddressMode == asENativeAddressMode::CompositeIndirect);
}

TEST_CASE("AngelscriptCore.Definitions.VMNativeLayout.NativeAdmissionRejectsOverflowOverlapPackedAndFrozenMutation", "[Definitions][VMNativeLayout]")
{
	FNativeType Fixture;
	CHECK(Fixture.CreateNative(TEXT("NativeRecord"), sizeof(FNativeRecord), alignof(FNativeRecord)));
	asCObjectProperty* Rejected = nullptr;
	CHECK(Fixture.Direct("Overflow", ttInt, static_cast<int>(sizeof(FNativeRecord)), Rejected) == asEDefinitionResult::InvalidLayout);
	CHECK(Rejected == nullptr);
	asCObjectProperty* Tag = nullptr;
	CHECK(Fixture.Direct("Tag", ttUInt8, static_cast<int>(offsetof(FNativeRecord, Tag)), Tag) == asEDefinitionResult::Succeeded);
	asCObjectProperty* Overlap = nullptr;
	CHECK(Fixture.Direct("Overlap", ttInt, static_cast<int>(offsetof(FNativeRecord, Tag)), Overlap) == asEDefinitionResult::InvalidLayout);
	CHECK(Overlap == nullptr);
	asCObjectProperty* Packed = nullptr;
	CHECK(Fixture.Direct("Packed", ttInt, 1, Packed) == asEDefinitionResult::InvalidLayout);
	asCObjectProperty* Duplicate = nullptr;
	CHECK(Fixture.Direct("Tag", ttUInt8, static_cast<int>(offsetof(FNativeRecord, Tag)), Duplicate) == asEDefinitionResult::DuplicateName);
	CHECK(Fixture.Type->localProperties.GetLength() == asUINT(1));
	asCObjectProperty* Value = nullptr;
	asCObjectProperty* Weight = nullptr;
	CHECK(Fixture.Direct("Value", ttInt, static_cast<int>(offsetof(FNativeRecord, Value)), Value) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Direct("Weight", ttFloat64, static_cast<int>(offsetof(FNativeRecord, Weight)), Weight) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->Freeze() == asEDefinitionResult::Succeeded);
	asCObjectProperty* Late = nullptr;
	CHECK(Fixture.Direct("Late", ttInt, static_cast<int>(offsetof(FNativeRecord, Value)), Late) == asEDefinitionResult::InvalidState);
	CHECK(Fixture.Type->localProperties.GetLength() == asUINT(3));
}

TEST_CASE("AngelscriptCore.Definitions.VMNativeLayout.SameKeyDifferentOffsetChangesLayoutHash", "[Definitions][VMNativeLayout]")
{
	auto Build = [](int ValueOffset, asCObjectType*& OutType, AS_NAMESPACE_QUALIFIER asSLayoutHash& OutHash, TArray<uint8>& OutWitness) -> bool
	{
		FNativeType Fixture;
		if (!Fixture.CreateNative(TEXT("NativeRecord"), sizeof(FNativeRecord), alignof(FNativeRecord))) return false;
		asCObjectProperty* Tag = nullptr;
		asCObjectProperty* Value = nullptr;
		if (Fixture.Direct("Tag", ttUInt8, static_cast<int>(offsetof(FNativeRecord, Tag)), Tag) != asEDefinitionResult::Succeeded) return false;
		if (Fixture.Direct("Value", ttInt, ValueOffset, Value) != asEDefinitionResult::Succeeded) return false;
		if (Fixture.Set->FinalizeLayouts() != asEDefinitionResult::Succeeded) return false;
		if (Fixture.Set->Freeze() != asEDefinitionResult::Succeeded) return false;
		TConstArrayView<uint8> Witness;
		if (Fixture.Type->TryGetLayoutHash(OutHash, &Witness) != AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded) return false;
		OutWitness.Append(Witness.GetData(), Witness.Num());
		OutType = Fixture.Type;
		auto Lease = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set));
		Fixture.Type->AddRef();
		return bool(Lease);
	};

	asCObjectType* First = nullptr;
	asCObjectType* Second = nullptr;
	AS_NAMESPACE_QUALIFIER asSLayoutHash FirstHash;
	AS_NAMESPACE_QUALIFIER asSLayoutHash SecondHash;
	TArray<uint8> FirstWitness;
	TArray<uint8> SecondWitness;
	CHECK(Build(static_cast<int>(offsetof(FNativeRecord, Value)), First, FirstHash, FirstWitness));
	CHECK(Build(static_cast<int>(offsetof(FNativeRecord, Weight)), Second, SecondHash, SecondWitness));
	CHECK(First->GetStableKey() == Second->GetStableKey());
	CHECK(CompareLayoutFingerprints(FirstHash, FirstWitness, SecondHash, SecondWitness) == AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Different);
	First->Release();
	Second->Release();
}
}

