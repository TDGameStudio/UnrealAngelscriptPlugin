#include "TestHarness.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "frontend/AST/as_type_context.h"

namespace VMNativePrimitiveAliasesTestHelpers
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



TEST_CASE("AngelscriptCore.Definitions.VMNativePrimitiveAliases.PackedFirstAdmitsFourExplicitPrimitiveByteViews", "[Definitions][VMNativePrimitiveAliases]")
{
    FNativeType Fixture;
    CHECK(Fixture.CreateNative(TEXT("PackedFirst"),4,4));
    asCObjectProperty* Packed=nullptr;
    CHECK(Fixture.Direct("Packed",ttUInt,0,Packed) == asEDefinitionResult::Succeeded);
    const char* Names[]={"B0","B1","B2","B3"};
    for(int Offset=0;Offset<4;++Offset)
    {
        asCObjectProperty* Byte=nullptr;
        CHECK(Fixture.Direct(Names[Offset],ttUInt8,Offset,Byte,true) == asEDefinitionResult::Succeeded);
        REQUIRE(Byte != nullptr);
        CHECK(Byte->byteOffset == Offset);
    }
    CHECK(Fixture.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
    CHECK(Fixture.Set->Freeze() == asEDefinitionResult::Succeeded);
    CHECK(Fixture.Type->size == 4);
    CHECK(Fixture.Type->localProperties.GetLength() == asUINT(5));
}

TEST_CASE("AngelscriptCore.Definitions.VMNativePrimitiveAliases.ByteViewsFirstAdmitAnExplicitPackedPrimitiveView", "[Definitions][VMNativePrimitiveAliases]")
{
    FNativeType Fixture;
    CHECK(Fixture.CreateNative(TEXT("BytesFirst"),4,4));
    const char* Names[]={"B0","B1","B2","B3"};
    for(int Offset=0;Offset<4;++Offset)
    {
        asCObjectProperty* Byte=nullptr;
        CHECK(Fixture.Direct(Names[Offset],ttUInt8,Offset,Byte) == asEDefinitionResult::Succeeded);
    }
    asCObjectProperty* Packed=nullptr;
    CHECK(Fixture.Direct("Packed",ttUInt,0,Packed,true) == asEDefinitionResult::Succeeded);
    CHECK(Packed->byteOffset == 0);
    CHECK(Fixture.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
    CHECK(Fixture.Set->Freeze() == asEDefinitionResult::Succeeded);
    CHECK(Fixture.Type->size == 4);
}

TEST_CASE("AngelscriptCore.Definitions.VMNativePrimitiveAliases.OrdinaryOverlapExtentAlignmentAndNamesRemainChecked", "[Definitions][VMNativePrimitiveAliases]")
{
    FNativeType Fixture;
    CHECK(Fixture.CreateNative(TEXT("Checked"),8,8));
    asCObjectProperty* Packed=nullptr;
    CHECK(Fixture.Direct("Packed",ttUInt,0,Packed) == asEDefinitionResult::Succeeded);
    asCObjectProperty* Rejected=nullptr;
    CHECK(Fixture.Direct("Ordinary",ttUInt8,0,Rejected) == asEDefinitionResult::InvalidLayout);
    CHECK(Rejected == nullptr);
    CHECK(Fixture.Direct("Overflow",ttUInt8,8,Rejected,true) == asEDefinitionResult::InvalidLayout);
    CHECK(Rejected == nullptr);
    CHECK(Fixture.Direct("Misaligned",ttUInt,1,Rejected,true) == asEDefinitionResult::InvalidLayout);
    CHECK(Rejected == nullptr);
    CHECK(Fixture.Direct("Packed",ttUInt,0,Rejected,true) == asEDefinitionResult::DuplicateName);
    CHECK(Rejected == nullptr);
    CHECK(Fixture.Type->localProperties.GetLength() == asUINT(1));
}

TEST_CASE("AngelscriptCore.Definitions.VMNativePrimitiveAliases.NonPrimitiveAliasOptInIsRejectedBeforeLayoutMutation", "[Definitions][VMNativePrimitiveAliases]")
{
    FNativeType Fixture;
    CHECK(Fixture.CreateNative(TEXT("ObjectAlias"),8,8));
    asSNativePropertyAddress Address;Address.AllowPrimitiveOverlap=true;
    asCObjectProperty* Rejected=nullptr;
    CHECK(Fixture.Set->DefineNativeProperty(*Fixture.Type,"Object",asCDataType::CreateType(Fixture.Type,false),Address,Rejected) == asEDefinitionResult::InvalidLayout);
    CHECK(Rejected == nullptr);
    CHECK(Fixture.Type->localProperties.GetLength() == asUINT(0));
}

TEST_CASE("AngelscriptCore.Definitions.VMNativePrimitiveAliases.ReferenceAliasOptInIsRejectedBeforeLayoutMutation", "[Definitions][VMNativePrimitiveAliases]")
{
    FNativeType Fixture;
    CHECK(Fixture.CreateNative(TEXT("ReferenceAlias"),8,8));
    asSNativePropertyAddress Address;Address.AllowPrimitiveOverlap=true;
    asCDataType Reference=Fixture.Set->Primitive(ttInt);Reference.MakeReference(true);
    asCObjectProperty* Rejected=nullptr;
    CHECK(Fixture.Set->DefineNativeProperty(*Fixture.Type,"Reference",Reference,Address,Rejected) == asEDefinitionResult::InvalidLayout);
    CHECK(Rejected == nullptr);
    CHECK(Fixture.Type->localProperties.GetLength() == asUINT(0));
}

TEST_CASE("AngelscriptCore.Definitions.VMNativePrimitiveAliases.FrozenDefinitionsRejectExplicitAliases", "[Definitions][VMNativePrimitiveAliases]")
{
    FNativeType Fixture;
    CHECK(Fixture.CreateNative(TEXT("FrozenAlias"),4,4));
    asCObjectProperty* Packed=nullptr;
    CHECK(Fixture.Direct("Packed",ttUInt,0,Packed) == asEDefinitionResult::Succeeded);
    CHECK(Fixture.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
    CHECK(Fixture.Set->Freeze() == asEDefinitionResult::Succeeded);
    asCObjectProperty* Rejected=nullptr;
    CHECK(Fixture.Direct("Late",ttUInt8,0,Rejected,true) == asEDefinitionResult::InvalidState);
    CHECK(Rejected == nullptr);
    CHECK(Fixture.Type->localProperties.GetLength() == asUINT(1));
}
}

