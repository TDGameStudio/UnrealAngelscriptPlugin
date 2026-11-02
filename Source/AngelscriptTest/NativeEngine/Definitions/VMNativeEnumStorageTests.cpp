#include "CQTest.h"
#include "../VM/NativeVMTestSupport.h"
#include "as_metadata_fingerprint.h"
#include "as_typeinfo.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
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

TEST_CLASS_WITH_FLAGS(VMNativeEnumStorage, "Angelscript.UnitTest.NativeEngine.Definitions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(PhysicalWidthAdmissionPreservesNeighborsAndRejectsInvalidLayouts)
    {
        FEnumStorageContractFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Initialize()));
        ASSERT_THAT(AreEqual(4, Fixture.EnumType().GetSizeInMemoryBytes()));
        asCObjectProperty* Property = nullptr;
        for (asBYTE Width : {asBYTE(3), asBYTE(8)})
        {
            ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,
                Fixture.Define("InvalidWidth", Fixture.EnumType(), 0, Width, Property)));
            ASSERT_THAT(IsNull(Property));
        }
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,
            Fixture.Define("PrimitiveOverride", Fixture.Set->Primitive(ttInt), 0, 1, Property)));
        ASSERT_THAT(IsNull(Property));
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,
            Fixture.Define("UnalignedWide", Fixture.EnumType(), 1, 2, Property)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,
            Fixture.Define("Overflow", Fixture.EnumType(), 8, 1, Property)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,
            Fixture.Define("Negative", Fixture.EnumType(), -1, 1, Property)));

        asCObjectProperty* Byte = nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,
            Fixture.Define("Byte", Fixture.EnumType(), 1, 1, Byte)));
        ASSERT_THAT(IsNotNull(Byte));
        ASSERT_THAT(AreEqual(asBYTE(1), Byte->nativeStorageByteSize));
        ASSERT_THAT(AreEqual(4, Byte->type.GetSizeInMemoryBytes()));
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,
            Fixture.Define("Overlap", Fixture.Set->Primitive(ttUInt8), 1, 0, Property)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,
            Fixture.Define("Before", Fixture.Set->Primitive(ttUInt8), 0, 0, Property)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,
            Fixture.Define("After", Fixture.Set->Primitive(ttUInt8), 2, 0, Property)));
        ASSERT_THAT(IsTrue(Fixture.FinalizeAndFreeze()));
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidState,
            Fixture.Define("Late", Fixture.EnumType(), 3, 1, Property)));
        ASSERT_THAT(IsNull(Property));
        asCObjectProperty Copy(*Byte);
        ASSERT_THAT(AreEqual(asBYTE(1), Copy.nativeStorageByteSize));
        TestRunner->AddInfo(TEXT("Native enum contract: invalidWidthsRejected=1 nonEnumRejected=1 boundsAlignmentOverlap=1 adjacentFieldsAccepted=1 frozenMutationRejected=1 copiedStorageWidth=1"));
    }

    TEST_METHOD(PhysicalWidthChangesLayoutWhilePublicSchemaStaysCanonical)
    {
        FEnumStorageContractFixture Narrow, Wide, Default;
        ASSERT_THAT(IsTrue(Narrow.Complete(1)));
        ASSERT_THAT(IsTrue(Wide.Complete(4)));
        ASSERT_THAT(IsTrue(Default.Complete(0)));
        ASSERT_THAT(IsTrue(Narrow.Record->GetStableKey() == Wide.Record->GetStableKey()));
        AS_NAMESPACE_QUALIFIER asSSchemaHash NarrowSchema, WideSchema;
        AS_NAMESPACE_QUALIFIER asSLayoutHash NarrowLayout, WideLayout, DefaultLayout;
        TConstArrayView<uint8> NarrowSchemaBytes, WideSchemaBytes, NarrowBytes, WideBytes, DefaultBytes;
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded,
            Narrow.Record->TryGetSchemaHash(NarrowSchema, &NarrowSchemaBytes)));
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded,
            Wide.Record->TryGetSchemaHash(WideSchema, &WideSchemaBytes)));
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Equal,
            CompareSchemaFingerprints(NarrowSchema, NarrowSchemaBytes, WideSchema, WideSchemaBytes)));
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded,
            Narrow.Record->TryGetLayoutHash(NarrowLayout, &NarrowBytes)));
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded,
            Wide.Record->TryGetLayoutHash(WideLayout, &WideBytes)));
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded,
            Default.Record->TryGetLayoutHash(DefaultLayout, &DefaultBytes)));
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Different,
            CompareLayoutFingerprints(NarrowLayout, NarrowBytes, WideLayout, WideBytes)));
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Equal,
            CompareLayoutFingerprints(WideLayout, WideBytes, DefaultLayout, DefaultBytes)));
        TestRunner->AddInfo(TEXT("Native enum contract: canonicalSchemaEqual=1 physicalLayoutDifferent=1 explicitFullWidthEqualsDefault=1"));
    }

    TEST_METHOD(SerializedImageRejectsHostWithDifferentPhysicalEnumWidth)
    {
        FEnumStorageContractFixture Source, Target;
        ASSERT_THAT(IsTrue(Source.Complete(1)));
        ASSERT_THAT(IsTrue(Target.Complete(4)));
        ASSERT_THAT(IsTrue(Source.Run->GetStableKey() == Target.Run->GetStableKey()));
        TUniquePtr<asCByteCodeImage> Image = EnumStorageContractImage(Source);
        ASSERT_THAT(IsTrue(Image.IsValid()));
        TArray<uint8> Bytes;
        ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Encode(*Image, Bytes)));
        TUniquePtr<asCByteCodeImage> Decoded;
        ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Decode(Bytes, Decoded)));
        ASSERT_THAT(IsTrue(Decoded.IsValid()));
        FNativeEngineOwner Engine;
        ASSERT_THAT(IsNotNull(Engine.Ptr));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,
            Engine.Ptr->RegisterExternalDefinitions(Target.TakeSet())));
        asCExecutableSnapshot* Snapshot = nullptr;
        const auto Linked = asLinkByteCodeImage(*Engine.Ptr, *Decoded, Snapshot);
        if (Snapshot) Snapshot->Release();
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::SchemaMismatch, Linked));
        ASSERT_THAT(IsNull(Snapshot));
        ASSERT_THAT(IsNull(Engine.Ptr->FindPublishedExecutable(Target.Run->GetStableKey())));
        TestRunner->AddInfo(TEXT("Native enum contract: serializedLayoutWitness=1 incompatibleWidthRejected=1 noExecutablePublished=1"));
    }
};
#endif
