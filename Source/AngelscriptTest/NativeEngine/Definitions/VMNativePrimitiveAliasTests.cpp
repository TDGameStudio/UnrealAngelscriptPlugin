#include "CQTest.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "frontend/AST/as_type_context.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(VMNativePrimitiveAliases, "Angelscript.UnitTest.NativeEngine.Definitions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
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
			Descriptor.StableScope = TEXT("vm-native-primitive-alias");
			Descriptor.Name = Name;
			Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
			AS_NAMESPACE_QUALIFIER asSStableKey Key;
			return Context->GetIdentityRegistry().InternNominalType(Descriptor, Key) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded
				&& Set->CreateObjectType(Key, TCHAR_TO_UTF8(Name), "", asOBJ_VALUE | asOBJ_APP_CLASS, Type) == asEDefinitionResult::Succeeded
				&& Set->SetNativeLayout(*Type, Size, Alignment) == asEDefinitionResult::Succeeded;
		}

		asEDefinitionResult Direct(const char* Name, eTokenType Token, int Offset, asCObjectProperty*& Out, bool AllowOverlap = false)
		{
			asSNativePropertyAddress Address;
			Address.Mode = asENativeAddressMode::Direct;
			Address.Offset = Offset;
			Address.AllowPrimitiveOverlap = AllowOverlap;
			return Set->DefineNativeProperty(*Type, Name, Set->Primitive(Token), Address, Out);
		}
	};

public:
    TEST_METHOD(PackedFirstAdmitsFourExplicitPrimitiveByteViews)
    {
        FNativeType Fixture;
        ASSERT_THAT(IsTrue(Fixture.CreateNative(TEXT("PackedFirst"),4,4)));
        asCObjectProperty* Packed=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Direct("Packed",ttUInt,0,Packed)));
        const char* Names[]={"B0","B1","B2","B3"};
        for(int Offset=0;Offset<4;++Offset)
        {
            asCObjectProperty* Byte=nullptr;
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Direct(Names[Offset],ttUInt8,Offset,Byte,true)));
            ASSERT_THAT(IsNotNull(Byte));
            ASSERT_THAT(AreEqual(Offset,Byte->byteOffset));
        }
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Set->FinalizeLayouts()));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Set->Freeze()));
        ASSERT_THAT(AreEqual(4,Fixture.Type->size));
        ASSERT_THAT(AreEqual(asUINT(5),Fixture.Type->localProperties.GetLength()));
    }
    TEST_METHOD(ByteViewsFirstAdmitAnExplicitPackedPrimitiveView)
    {
        FNativeType Fixture;
        ASSERT_THAT(IsTrue(Fixture.CreateNative(TEXT("BytesFirst"),4,4)));
        const char* Names[]={"B0","B1","B2","B3"};
        for(int Offset=0;Offset<4;++Offset)
        {
            asCObjectProperty* Byte=nullptr;
            ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Direct(Names[Offset],ttUInt8,Offset,Byte)));
        }
        asCObjectProperty* Packed=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Direct("Packed",ttUInt,0,Packed,true)));
        ASSERT_THAT(AreEqual(0,Packed->byteOffset));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Set->FinalizeLayouts()));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Set->Freeze()));
        ASSERT_THAT(AreEqual(4,Fixture.Type->size));
    }
    TEST_METHOD(OrdinaryOverlapExtentAlignmentAndNamesRemainChecked)
    {
        FNativeType Fixture;
        ASSERT_THAT(IsTrue(Fixture.CreateNative(TEXT("Checked"),8,8)));
        asCObjectProperty* Packed=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Direct("Packed",ttUInt,0,Packed)));
        asCObjectProperty* Rejected=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,Fixture.Direct("Ordinary",ttUInt8,0,Rejected)));
        ASSERT_THAT(IsNull(Rejected));
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,Fixture.Direct("Overflow",ttUInt8,8,Rejected,true)));
        ASSERT_THAT(IsNull(Rejected));
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,Fixture.Direct("Misaligned",ttUInt,1,Rejected,true)));
        ASSERT_THAT(IsNull(Rejected));
        ASSERT_THAT(AreEqual(asEDefinitionResult::DuplicateName,Fixture.Direct("Packed",ttUInt,0,Rejected,true)));
        ASSERT_THAT(IsNull(Rejected));
        ASSERT_THAT(AreEqual(asUINT(1),Fixture.Type->localProperties.GetLength()));
    }
    TEST_METHOD(NonPrimitiveAliasOptInIsRejectedBeforeLayoutMutation)
    {
        FNativeType Fixture;
        ASSERT_THAT(IsTrue(Fixture.CreateNative(TEXT("ObjectAlias"),8,8)));
        asSNativePropertyAddress Address;Address.AllowPrimitiveOverlap=true;
        asCObjectProperty* Rejected=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,Fixture.Set->DefineNativeProperty(*Fixture.Type,"Object",asCDataType::CreateType(Fixture.Type,false),Address,Rejected)));
        ASSERT_THAT(IsNull(Rejected));
        ASSERT_THAT(AreEqual(asUINT(0),Fixture.Type->localProperties.GetLength()));
    }
    TEST_METHOD(ReferenceAliasOptInIsRejectedBeforeLayoutMutation)
    {
        FNativeType Fixture;
        ASSERT_THAT(IsTrue(Fixture.CreateNative(TEXT("ReferenceAlias"),8,8)));
        asSNativePropertyAddress Address;Address.AllowPrimitiveOverlap=true;
        asCDataType Reference=Fixture.Set->Primitive(ttInt);Reference.MakeReference(true);
        asCObjectProperty* Rejected=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidLayout,Fixture.Set->DefineNativeProperty(*Fixture.Type,"Reference",Reference,Address,Rejected)));
        ASSERT_THAT(IsNull(Rejected));
        ASSERT_THAT(AreEqual(asUINT(0),Fixture.Type->localProperties.GetLength()));
    }
    TEST_METHOD(FrozenDefinitionsRejectExplicitAliases)
    {
        FNativeType Fixture;
        ASSERT_THAT(IsTrue(Fixture.CreateNative(TEXT("FrozenAlias"),4,4)));
        asCObjectProperty* Packed=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Direct("Packed",ttUInt,0,Packed)));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Set->FinalizeLayouts()));
        ASSERT_THAT(AreEqual(asEDefinitionResult::Succeeded,Fixture.Set->Freeze()));
        asCObjectProperty* Rejected=nullptr;
        ASSERT_THAT(AreEqual(asEDefinitionResult::InvalidState,Fixture.Direct("Late",ttUInt8,0,Rejected,true)));
        ASSERT_THAT(IsNull(Rejected));
        ASSERT_THAT(AreEqual(asUINT(1),Fixture.Type->localProperties.GetLength()));
    }
};
#endif
