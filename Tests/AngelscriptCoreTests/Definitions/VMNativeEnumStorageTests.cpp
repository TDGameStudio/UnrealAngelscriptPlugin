#include "TestHarness.h"
#include "VM/NativeVMTestSupport.h"
#include "as_metadata_fingerprint.h"
#include "as_typeinfo.h"


namespace VMNativeEnumStorageFileHelpers
{
    struct FEnumStorageContractFixture : FDetachedDefinitionFixture
    {
        asCObjectType* Record = nullptr;
        asCEnumType* Enum = nullptr;
        asCScriptFunction* Run = nullptr;

        bool Initialize()
        {
            Scope = TEXT("native-enum-storage-contract");
            Record = DefineType(TEXT("Record"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS | asOBJ_POD);
            if (!Record || Set->SetNativeLayout(*Record, 8, 4) != asEDefinitionResult::Succeeded) return false;
            AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
            Descriptor.StableScope = Scope;
            Descriptor.Name = TEXT("Mode");
            Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Enum;
            AS_NAMESPACE_QUALIFIER asSStableKey Key;
            return Context->GetIdentityRegistry().InternNominalType(Descriptor, Key)
                    == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded
                && Set->CreateEnumType(Key, "Mode", "", Enum) == asEDefinitionResult::Succeeded
                && Set->AddEnumValue(*Enum, "First", 1) == asEDefinitionResult::Succeeded
                && Set->AddEnumValue(*Enum, "Second", 7) == asEDefinitionResult::Succeeded;
        }

        asCDataType EnumType() const { return asCDataType::CreateType(Enum, false); }

        asEDefinitionResult Define(const char* Name, const asCDataType& Type, int Offset,
            asBYTE Width, asCObjectProperty*& Out)
        {
            asSNativePropertyAddress Address;
            Address.Mode = asENativeAddressMode::Direct;
            Address.Offset = Offset;
            Address.StorageByteSize = Width;
            return Set->DefineNativeProperty(*Record, Name, Type, Address, Out);
        }

        bool Complete(asBYTE Width)
        {
            if (!Initialize()) return false;
            asCObjectProperty* Property = nullptr;
            if (Define("Value", EnumType(), 0, Width, Property) != asEDefinitionResult::Succeeded) return false;
            Run = DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Set->Primitive(ttInt), {});
            return Run && FinalizeAndFreeze();
        }
    };

    TUniquePtr<asCByteCodeImage> EnumStorageContractImage(FEnumStorageContractFixture& Fixture)
    {
        asCByteCodeImageBuilder Builder;
        asUINT Slot = 0;
        if (Builder.AddTypeRequirement(*Fixture.Record, Slot) != asEByteCodeImageStatus::Succeeded
            || Builder.AddFunctionRequirement(*Fixture.Run, Slot) != asEByteCodeImageStatus::Succeeded
            || Builder.BeginFunction(Fixture.Run->GetStableKey(), Fixture.Run->GetStableKey(), 4, 0)
                != asEByteCodeImageStatus::Succeeded) return nullptr;
        asSByteCodeOperand Push = ByteImm32(42), Ret = ByteImm16(0);
        if (Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1)) != asEByteCodeImageStatus::Succeeded
            || Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded
            || Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
        TUniquePtr<asCByteCodeImage> Image;
        if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
        return Image;
    }
}

TEST_CASE("AngelscriptCore.Definitions.VMNativeEnumStorage.PhysicalWidthAdmissionPreservesNeighborsAndRejectsInvalidLayouts", "[Definitions][VMNativeEnumStorage]")
{
	using namespace VMNativeEnumStorageFileHelpers;

    FEnumStorageContractFixture Fixture;
    CHECK(Fixture.Initialize());
    CHECK(Fixture.EnumType().GetSizeInMemoryBytes() == 4);
    asCObjectProperty* Property = nullptr;
    for (asBYTE Width : {asBYTE(3), asBYTE(8)})
    {
        CHECK(Fixture.Define("InvalidWidth", Fixture.EnumType(), 0, Width, Property) == asEDefinitionResult::InvalidLayout);
        CHECK(Property == nullptr);
    }
    CHECK(Fixture.Define("PrimitiveOverride", Fixture.Set->Primitive(ttInt), 0, 1, Property) == asEDefinitionResult::InvalidLayout);
    CHECK(Property == nullptr);
    CHECK(Fixture.Define("UnalignedWide", Fixture.EnumType(), 1, 2, Property) == asEDefinitionResult::InvalidLayout);
    CHECK(Fixture.Define("Overflow", Fixture.EnumType(), 8, 1, Property) == asEDefinitionResult::InvalidLayout);
    CHECK(Fixture.Define("Negative", Fixture.EnumType(), -1, 1, Property) == asEDefinitionResult::InvalidLayout);

    asCObjectProperty* Byte = nullptr;
    CHECK(Fixture.Define("Byte", Fixture.EnumType(), 1, 1, Byte) == asEDefinitionResult::Succeeded);
    REQUIRE(Byte != nullptr);
    CHECK(Byte->nativeStorageByteSize == asBYTE(1));
    CHECK(Byte->type.GetSizeInMemoryBytes() == 4);
    CHECK(Fixture.Define("Overlap", Fixture.Set->Primitive(ttUInt8), 1, 0, Property) == asEDefinitionResult::InvalidLayout);
    CHECK(Fixture.Define("Before", Fixture.Set->Primitive(ttUInt8), 0, 0, Property) == asEDefinitionResult::Succeeded);
    CHECK(Fixture.Define("After", Fixture.Set->Primitive(ttUInt8), 2, 0, Property) == asEDefinitionResult::Succeeded);
    CHECK(Fixture.FinalizeAndFreeze());
    CHECK(Fixture.Define("Late", Fixture.EnumType(), 3, 1, Property) == asEDefinitionResult::InvalidState);
    CHECK(Property == nullptr);
    asCObjectProperty Copy(*Byte);
    CHECK(Copy.nativeStorageByteSize == asBYTE(1));
    INFO("Native enum contract: invalidWidthsRejected=1 nonEnumRejected=1 boundsAlignmentOverlap=1 adjacentFieldsAccepted=1 frozenMutationRejected=1 copiedStorageWidth=1");
}

TEST_CASE("AngelscriptCore.Definitions.VMNativeEnumStorage.PhysicalWidthChangesLayoutWhilePublicSchemaStaysCanonical", "[Definitions][VMNativeEnumStorage]")
{
	using namespace VMNativeEnumStorageFileHelpers;

    FEnumStorageContractFixture Narrow, Wide, Default;
    CHECK(Narrow.Complete(1));
    CHECK(Wide.Complete(4));
    CHECK(Default.Complete(0));
    CHECK(Narrow.Record->GetStableKey() == Wide.Record->GetStableKey());
    AS_NAMESPACE_QUALIFIER asSSchemaHash NarrowSchema, WideSchema;
    AS_NAMESPACE_QUALIFIER asSLayoutHash NarrowLayout, WideLayout, DefaultLayout;
    TConstArrayView<uint8> NarrowSchemaBytes, WideSchemaBytes, NarrowBytes, WideBytes, DefaultBytes;
    CHECK(Narrow.Record->TryGetSchemaHash(NarrowSchema, &NarrowSchemaBytes) == AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded);
    CHECK(Wide.Record->TryGetSchemaHash(WideSchema, &WideSchemaBytes) == AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded);
    CHECK(CompareSchemaFingerprints(NarrowSchema, NarrowSchemaBytes, WideSchema, WideSchemaBytes) == AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Equal);
    CHECK(Narrow.Record->TryGetLayoutHash(NarrowLayout, &NarrowBytes) == AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded);
    CHECK(Wide.Record->TryGetLayoutHash(WideLayout, &WideBytes) == AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded);
    CHECK(Default.Record->TryGetLayoutHash(DefaultLayout, &DefaultBytes) == AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded);
    CHECK(CompareLayoutFingerprints(NarrowLayout, NarrowBytes, WideLayout, WideBytes) == AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Different);
    CHECK(CompareLayoutFingerprints(WideLayout, WideBytes, DefaultLayout, DefaultBytes) == AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Equal);
    INFO("Native enum contract: canonicalSchemaEqual=1 physicalLayoutDifferent=1 explicitFullWidthEqualsDefault=1");
}

TEST_CASE("AngelscriptCore.Definitions.VMNativeEnumStorage.SerializedImageRejectsHostWithDifferentPhysicalEnumWidth", "[Definitions][VMNativeEnumStorage]")
{
	using namespace VMNativeEnumStorageFileHelpers;

    FEnumStorageContractFixture Source, Target;
    CHECK(Source.Complete(1));
    CHECK(Target.Complete(4));
    CHECK(Source.Run->GetStableKey() == Target.Run->GetStableKey());
    TUniquePtr<asCByteCodeImage> Image = EnumStorageContractImage(Source);
    CHECK(Image.IsValid());
    TArray<uint8> Bytes;
    CHECK(asCByteCodeImageCodec::Encode(*Image, Bytes) == asEByteCodeImageStatus::Succeeded);
    TUniquePtr<asCByteCodeImage> Decoded;
    CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
    CHECK(Decoded.IsValid());
    FNativeEngineOwner Engine;
    REQUIRE(Engine.Ptr != nullptr);
    CHECK(Engine.Ptr->RegisterExternalDefinitions(Target.TakeSet()) == asERegistrationResult::Succeeded);
    asCExecutableSnapshot* Snapshot = nullptr;
    const auto Linked = asLinkByteCodeImage(*Engine.Ptr, *Decoded, Snapshot);
    if (Snapshot) Snapshot->Release();
    CHECK(Linked == asEByteCodeLinkStatus::SchemaMismatch);
    CHECK(Snapshot == nullptr);
    CHECK(Engine.Ptr->FindPublishedExecutable(Target.Run->GetStableKey()) == nullptr);
    INFO("Native enum contract: serializedLayoutWitness=1 incompatibleWidthRejected=1 noExecutablePublished=1");
}

