#include "TestHarness.h"
#include "as_metadata_fingerprint.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "frontend/Basic/as_canonical_encoding.h"
#include "frontend/AST/as_type_context.h"
#include "Async/ParallelFor.h"
#include "Hash/Blake3.h"


namespace VMFingerprintsTestHelpers
{
struct FCollidingDigest final : AS_NAMESPACE_QUALIFIER asIFingerprintDigestProvider
{
	AS_NAMESPACE_QUALIFIER asSFingerprintDigest ComputeDigest(TConstArrayView<uint8>) const override
	{
		uint8 Bytes[32];
		FMemory::Memset(Bytes, 0x11, 32);
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest Digest;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest::TryCreate(MakeArrayView(Bytes), Digest);
		return Digest;
	}
};

struct FEngineOwner
{
	asCScriptEngine* Ptr = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	~FEngineOwner() { if (Ptr) Ptr->ShutDownAndRelease(); }
	void Reset() { if (Ptr) Ptr->ShutDownAndRelease(); Ptr = nullptr; }
};

struct FPointSet
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TUniquePtr<asCDefinitions> Set = asCDefinitions::Create();
	asCObjectType* Type = nullptr;
	asCObjectProperty* X = nullptr;
	asCObjectProperty* Y = nullptr;
	asCScriptFunction* Method = nullptr;
	AS_NAMESPACE_QUALIFIER asSStableKey Int32Use;
	AS_NAMESPACE_QUALIFIER asSStableKey Int64Use;

	bool InternPrimitive(AS_NAMESPACE_QUALIFIER asEPrimitiveType Primitive, AS_NAMESPACE_QUALIFIER asSStableKey& Out)
	{
		return Context->InternPrimitiveTypeUse(Primitive, Out) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded;
	}

	bool CreateType(const TCHAR* Name, const TCHAR* Scope, asQWORD Flags, asCObjectType*& Out)
	{
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = Scope;
		Descriptor.Name = Name;
		Descriptor.Kind = (Flags & asOBJ_VALUE)
			? AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct
			: AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		return Context->GetIdentityRegistry().InternNominalType(Descriptor, Key) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded
			&& Set->CreateObjectType(Key, TCHAR_TO_UTF8(Name), "", Flags, Out) == asEDefinitionResult::Succeeded;
	}

	bool AddIntField(asCObjectType& Owner, const char* Name, eTokenType Token, asCObjectProperty*& Out)
	{
		return Set->AddProperty(Owner, Name, Set->Primitive(Token), Out) == asEDefinitionResult::Succeeded;
	}

	bool AddMethod(asCObjectType& Owner, const char* Name, eTokenType ReturnToken, asCScriptFunction*& Out)
	{
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Descriptor;
		Descriptor.StableScope = TEXT("vm-fingerprints");
		Descriptor.Name = UTF8_TO_TCHAR(Name);
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
		Descriptor.Owner = Owner.GetStableKey();
		if (ReturnToken == ttInt64)
		{
			if (!InternPrimitive(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int64, Descriptor.ReturnType)) return false;
		}
		else if (!InternPrimitive(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, Descriptor.ReturnType))
		{
			return false;
		}
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		return Context->GetIdentityRegistry().InternFunction(Descriptor, Key) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded
			&& Set->CreateFunction(Key, Name, "", asFUNC_SCRIPT, Out) == asEDefinitionResult::Succeeded
			&& Set->DefineFunction(*Out, Set->Primitive(ReturnToken), {}, &Owner) == asEDefinitionResult::Succeeded
			&& Set->SetFunctionDeclarationFacts(*Out, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method, &Owner) == asEDefinitionResult::Succeeded;
	}

	bool BuildPoint(bool bUnrelatedFirst = false, eTokenType XType = ttInt, const char* YName = "y", bool bReverseFields = false)
	{
		if (Set->SetIdentityContext(Context) != asEDefinitionResult::Succeeded) return false;
		if (!InternPrimitive(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, Int32Use)) return false;
		if (!InternPrimitive(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int64, Int64Use)) return false;
		if (bUnrelatedFirst)
		{
			asCObjectType* Unrelated = nullptr;
			if (!CreateType(TEXT("Unrelated"), TEXT("vm-fingerprints.unrelated"), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Unrelated))
			{
				return false;
			}
		}
		if (!CreateType(TEXT("Point"), TEXT("vm-fingerprints"), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Type)) return false;
		if (bReverseFields)
		{
			if (!AddIntField(*Type, YName, ttInt, Y) || !AddIntField(*Type, "x", XType, X)) return false;
		}
		else
		{
			if (!AddIntField(*Type, "x", XType, X) || !AddIntField(*Type, YName, ttInt, Y)) return false;
		}
		return Set->FinalizeLayouts() == asEDefinitionResult::Succeeded
			&& Set->Freeze() == asEDefinitionResult::Succeeded
			&& Set->ValidateFrozenDefinitions();
	}
};

static void WriteKey(AS_NAMESPACE_QUALIFIER asCCanonicalEncoding& Encoding, const AS_NAMESPACE_QUALIFIER asSStableKey& Key)
{
	Encoding.WriteBytes(Key.GetBytes());
}

static TArray<uint8> IndependentPointSchema(const AS_NAMESPACE_QUALIFIER asSStableKey& Int32Use)
{
	AS_NAMESPACE_QUALIFIER asCCanonicalEncoding Encoding(AS_NAMESPACE_QUALIFIER asECanonicalIdentityDomain::Schema);
	Encoding.WriteUInt8(static_cast<uint8>(AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct));
	Encoding.WriteUInt32(5);
	WriteKey(Encoding, {});
	WriteKey(Encoding, {});
	Encoding.WriteUInt32(0);
	Encoding.WriteUInt32(0);
	Encoding.WriteUInt32(0);
	Encoding.WriteUInt32(2);
	Encoding.WriteString(TEXT("x"));
	WriteKey(Encoding, Int32Use);
	Encoding.WriteUInt8(0);
	Encoding.WriteUInt8(0);
	Encoding.WriteString(TEXT(""));
	Encoding.WriteString(TEXT("y"));
	WriteKey(Encoding, Int32Use);
	Encoding.WriteUInt8(0);
	Encoding.WriteUInt8(0);
	Encoding.WriteString(TEXT(""));
	Encoding.WriteUInt32(0);
	WriteKey(Encoding, {});
	Encoding.WriteUInt32(0);
	Encoding.WriteUInt32(0);
	Encoding.WriteUInt8(0);
	Encoding.WriteUInt32(0);
	TArray<uint8> Bytes;
	Bytes.Append(Encoding.GetBytes().GetData(), Encoding.GetBytes().Num());
	return Bytes;
}

static TArray<uint8> IndependentPointLayout()
{
	AS_NAMESPACE_QUALIFIER asCCanonicalEncoding Encoding(AS_NAMESPACE_QUALIFIER asECanonicalIdentityDomain::Layout);
	// Version 2 distinguishes native dynamic callable cells from compact VM values.
	Encoding.WriteUInt16(2);
	Encoding.WriteUInt8(static_cast<uint8>(sizeof(void*)));
	Encoding.WriteUInt8(1);
	Encoding.WriteUInt8(1);
	Encoding.WriteUInt8(1);
	Encoding.WriteUInt32(8);
	Encoding.WriteUInt32(4);
	WriteKey(Encoding, {});
	Encoding.WriteUInt32(0);
	Encoding.WriteUInt32(2);
	Encoding.WriteString(TEXT("x"));
	Encoding.WriteUInt32(0);
	Encoding.WriteUInt32(4);
	Encoding.WriteUInt32(4);
	Encoding.WriteUInt8(0);
	Encoding.WriteUInt8(0);
	Encoding.WriteUInt32(0);
	Encoding.WriteString(TEXT("y"));
	Encoding.WriteUInt32(4);
	Encoding.WriteUInt32(4);
	Encoding.WriteUInt32(4);
	Encoding.WriteUInt8(0);
	Encoding.WriteUInt8(0);
	Encoding.WriteUInt32(0);
	TArray<uint8> Bytes;
	Bytes.Append(Encoding.GetBytes().GetData(), Encoding.GetBytes().Num());
	return Bytes;
}

static AS_NAMESPACE_QUALIFIER asSFingerprintDigest IndependentDigest(TConstArrayView<uint8> Bytes)
{
	const FBlake3Hash Hash = FBlake3::HashBuffer(Bytes.GetData(), static_cast<uint64>(Bytes.Num()));
	AS_NAMESPACE_QUALIFIER asSFingerprintDigest Digest;
	AS_NAMESPACE_QUALIFIER asSFingerprintDigest::TryCreate(
		MakeArrayView(Hash.GetBytes(), AS_NAMESPACE_QUALIFIER asSFingerprintDigest::ByteCount), Digest);
	return Digest;
}

static bool SameBytes(TConstArrayView<uint8> Left, TConstArrayView<uint8> Right)
{
	return Left.Num() == Right.Num()
		&& (Left.Num() == 0 || FMemory::Memcmp(Left.GetData(), Right.GetData(), Left.Num()) == 0);
}



TEST_CASE("AngelscriptCore.Identity.VMFingerprints.IndependentPointsAgreeOnKeyWitnessAndHash", "[Identity][VMFingerprints]")
{
	FPointSet First;
	FPointSet Second;
	CHECK(First.BuildPoint(true));
	CHECK(Second.BuildPoint(false));
	CHECK(First.Type->GetStableKey() == Second.Type->GetStableKey());
	AS_NAMESPACE_QUALIFIER asSSchemaHash FirstSchema;
	AS_NAMESPACE_QUALIFIER asSSchemaHash SecondSchema;
	AS_NAMESPACE_QUALIFIER asSLayoutHash FirstLayout;
	AS_NAMESPACE_QUALIFIER asSLayoutHash SecondLayout;
	TConstArrayView<uint8> FirstSchemaWitness;
	TConstArrayView<uint8> SecondSchemaWitness;
	TConstArrayView<uint8> FirstLayoutWitness;
	TConstArrayView<uint8> SecondLayoutWitness;
	CHECK(First.Type->TryGetSchemaHash(FirstSchema, &FirstSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Second.Type->TryGetSchemaHash(SecondSchema, &SecondSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(First.Type->TryGetLayoutHash(FirstLayout, &FirstLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Second.Type->TryGetLayoutHash(SecondLayout, &SecondLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(CompareSchemaFingerprints(FirstSchema, FirstSchemaWitness, SecondSchema, SecondSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Equal));
	CHECK(CompareLayoutFingerprints(FirstLayout, FirstLayoutWitness, SecondLayout, SecondLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Equal));
}

TEST_CASE("AngelscriptCore.Identity.VMFingerprints.GoldenCanonicalBytesFixFieldOrderAndDomains", "[Identity][VMFingerprints]")
{
	FPointSet Point;
	CHECK(Point.BuildPoint());
	AS_NAMESPACE_QUALIFIER asSSchemaHash Schema;
	AS_NAMESPACE_QUALIFIER asSLayoutHash Layout;
	TConstArrayView<uint8> SchemaWitness;
	TConstArrayView<uint8> LayoutWitness;
	CHECK(Point.Type->TryGetSchemaHash(Schema, &SchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Point.Type->TryGetLayoutHash(Layout, &LayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	const TArray<uint8> ExpectedSchema = IndependentPointSchema(Point.Int32Use);
	const TArray<uint8> ExpectedLayout = IndependentPointLayout();
	CHECK(SameBytes(SchemaWitness, ExpectedSchema));
	CHECK(SameBytes(LayoutWitness, ExpectedLayout));
	CHECK(Schema.Digest == IndependentDigest(ExpectedSchema));
	CHECK(Layout.Digest == IndependentDigest(ExpectedLayout));
	CHECK(SchemaWitness[7] == static_cast<uint8>(AS_NAMESPACE_QUALIFIER asECanonicalIdentityDomain::Schema));
	CHECK(LayoutWitness[7] == static_cast<uint8>(AS_NAMESPACE_QUALIFIER asECanonicalIdentityDomain::Layout));
}

TEST_CASE("AngelscriptCore.Identity.VMFingerprints.OneFactChangesAffectDeclaredDomains", "[Identity][VMFingerprints]")
{
	FPointSet Baseline;
	CHECK(Baseline.BuildPoint());
	AS_NAMESPACE_QUALIFIER asSSchemaHash BaselineSchema;
	AS_NAMESPACE_QUALIFIER asSLayoutHash BaselineLayout;
	TConstArrayView<uint8> BaselineSchemaWitness;
	TConstArrayView<uint8> BaselineLayoutWitness;
	CHECK(Baseline.Type->TryGetSchemaHash(BaselineSchema, &BaselineSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Baseline.Type->TryGetLayoutHash(BaselineLayout, &BaselineLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));

	FPointSet WiderX;
	CHECK(WiderX.BuildPoint(false, ttInt64));
	AS_NAMESPACE_QUALIFIER asSSchemaHash WiderSchema;
	AS_NAMESPACE_QUALIFIER asSLayoutHash WiderLayout;
	TConstArrayView<uint8> WiderSchemaWitness;
	TConstArrayView<uint8> WiderLayoutWitness;
	CHECK(WiderX.Type->TryGetSchemaHash(WiderSchema, &WiderSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(WiderX.Type->TryGetLayoutHash(WiderLayout, &WiderLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(WiderX.Type->GetStableKey() == Baseline.Type->GetStableKey());
	CHECK(CompareSchemaFingerprints(BaselineSchema, BaselineSchemaWitness, WiderSchema, WiderSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Different));
	CHECK(CompareLayoutFingerprints(BaselineLayout, BaselineLayoutWitness, WiderLayout, WiderLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Different));

	FPointSet Renamed;
	CHECK(Renamed.BuildPoint(false, ttInt, "z"));
	AS_NAMESPACE_QUALIFIER asSSchemaHash RenamedSchema;
	AS_NAMESPACE_QUALIFIER asSLayoutHash RenamedLayout;
	TConstArrayView<uint8> RenamedSchemaWitness;
	TConstArrayView<uint8> RenamedLayoutWitness;
	CHECK(Renamed.Type->TryGetSchemaHash(RenamedSchema, &RenamedSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Renamed.Type->TryGetLayoutHash(RenamedLayout, &RenamedLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Renamed.Type->GetStableKey() == Baseline.Type->GetStableKey());
	CHECK(CompareSchemaFingerprints(BaselineSchema, BaselineSchemaWitness, RenamedSchema, RenamedSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Different));

	FPointSet Reversed;
	CHECK(Reversed.BuildPoint(false, ttInt, "y", true));
	AS_NAMESPACE_QUALIFIER asSSchemaHash ReversedSchema;
	TConstArrayView<uint8> ReversedSchemaWitness;
	CHECK(Reversed.Type->TryGetSchemaHash(ReversedSchema, &ReversedSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(CompareSchemaFingerprints(BaselineSchema, BaselineSchemaWitness, ReversedSchema, ReversedSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Different));
}

TEST_CASE("AngelscriptCore.Identity.VMFingerprints.MethodReturnChangesSchemaButNotIdentity", "[Identity][VMFingerprints]")
{
	FPointSet IntReturn;
	CHECK(IntReturn.Set->SetIdentityContext(IntReturn.Context) == asEDefinitionResult::Succeeded);
	CHECK(IntReturn.CreateType(TEXT("Point"), TEXT("vm-fingerprints"), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, IntReturn.Type));
	CHECK(IntReturn.AddIntField(*IntReturn.Type, "x", ttInt, IntReturn.X));
	CHECK(IntReturn.AddIntField(*IntReturn.Type, "y", ttInt, IntReturn.Y));
	CHECK(IntReturn.AddMethod(*IntReturn.Type, "Read", ttInt, IntReturn.Method));
	CHECK(IntReturn.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(IntReturn.Set->Freeze() == asEDefinitionResult::Succeeded);

	FPointSet Int64Return;
	CHECK(Int64Return.Set->SetIdentityContext(Int64Return.Context) == asEDefinitionResult::Succeeded);
	CHECK(Int64Return.CreateType(TEXT("Point"), TEXT("vm-fingerprints"), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Int64Return.Type));
	CHECK(Int64Return.AddIntField(*Int64Return.Type, "x", ttInt, Int64Return.X));
	CHECK(Int64Return.AddIntField(*Int64Return.Type, "y", ttInt, Int64Return.Y));
	CHECK(Int64Return.AddMethod(*Int64Return.Type, "Read", ttInt64, Int64Return.Method));
	CHECK(Int64Return.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Int64Return.Set->Freeze() == asEDefinitionResult::Succeeded);

	CHECK(IntReturn.Type->GetStableKey() == Int64Return.Type->GetStableKey());
	CHECK(IntReturn.Method->GetStableKey() == Int64Return.Method->GetStableKey());
	AS_NAMESPACE_QUALIFIER asSSchemaHash Left;
	AS_NAMESPACE_QUALIFIER asSSchemaHash Right;
	AS_NAMESPACE_QUALIFIER asSLayoutHash LeftLayout;
	AS_NAMESPACE_QUALIFIER asSLayoutHash RightLayout;
	TConstArrayView<uint8> LeftWitness;
	TConstArrayView<uint8> RightWitness;
	TConstArrayView<uint8> LeftLayoutWitness;
	TConstArrayView<uint8> RightLayoutWitness;
	CHECK(IntReturn.Type->TryGetSchemaHash(Left, &LeftWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Int64Return.Type->TryGetSchemaHash(Right, &RightWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(IntReturn.Type->TryGetLayoutHash(LeftLayout, &LeftLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Int64Return.Type->TryGetLayoutHash(RightLayout, &RightLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(CompareSchemaFingerprints(Left, LeftWitness, Right, RightWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Different));
	CHECK(CompareLayoutFingerprints(LeftLayout, LeftLayoutWitness, RightLayout, RightLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Equal));
}

TEST_CASE("AngelscriptCore.Identity.VMFingerprints.FunctionBodyAndSourceLocationDoNotChangeTypeFingerprints", "[Identity][VMFingerprints]")
{
	FPointSet Point;
	CHECK(Point.BuildPoint());
	AS_NAMESPACE_QUALIFIER asSSchemaHash BeforeSchema;
	AS_NAMESPACE_QUALIFIER asSLayoutHash BeforeLayout;
	TConstArrayView<uint8> BeforeSchemaWitness;
	TConstArrayView<uint8> BeforeLayoutWitness;
	CHECK(Point.Type->TryGetSchemaHash(BeforeSchema, &BeforeSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Point.Type->TryGetLayoutHash(BeforeLayout, &BeforeLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	TArray<uint8> SchemaCopy(BeforeSchemaWitness.GetData(), BeforeSchemaWitness.Num());
	TArray<uint8> LayoutCopy(BeforeLayoutWitness.GetData(), BeforeLayoutWitness.Num());
	Point.Type->scriptSectionIdx = 9;
	Point.Type->declaredAt = 123;
	AS_NAMESPACE_QUALIFIER asSSchemaHash AfterSchema;
	AS_NAMESPACE_QUALIFIER asSLayoutHash AfterLayout;
	TConstArrayView<uint8> AfterSchemaWitness;
	TConstArrayView<uint8> AfterLayoutWitness;
	CHECK(Point.Type->TryGetSchemaHash(AfterSchema, &AfterSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Point.Type->TryGetLayoutHash(AfterLayout, &AfterLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(CompareSchemaFingerprints(BeforeSchema, SchemaCopy, AfterSchema, AfterSchemaWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Equal));
	CHECK(CompareLayoutFingerprints(BeforeLayout, LayoutCopy, AfterLayout, AfterLayoutWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Equal));
}

TEST_CASE("AngelscriptCore.Identity.VMFingerprints.InjectedEqualDigestsWithDifferentWitnessesAreCollisions", "[Identity][VMFingerprints]")
{
	FCollidingDigest Provider;
	FPointSet Left;
	FPointSet Right;
	Left.Set->SetFingerprintDigestProvider(&Provider);
	Right.Set->SetFingerprintDigestProvider(&Provider);
	CHECK(Left.BuildPoint());
	CHECK(Right.Set->SetIdentityContext(Right.Context) == asEDefinitionResult::Succeeded);
	CHECK(Right.CreateType(TEXT("Other"), TEXT("vm-fingerprints.other"), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Right.Type));
	CHECK(Right.AddIntField(*Right.Type, "value", ttInt, Right.X));
	CHECK(Right.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Right.Set->Freeze() == asEDefinitionResult::Succeeded);
	AS_NAMESPACE_QUALIFIER asSSchemaHash LeftHash;
	AS_NAMESPACE_QUALIFIER asSSchemaHash RightHash;
	TConstArrayView<uint8> LeftWitness;
	TConstArrayView<uint8> RightWitness;
	CHECK(Left.Type->TryGetSchemaHash(LeftHash, &LeftWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Right.Type->TryGetSchemaHash(RightHash, &RightWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(LeftHash == RightHash);
	CHECK_FALSE(SameBytes(LeftWitness, RightWitness));
	CHECK(CompareSchemaFingerprints(LeftHash, LeftWitness, RightHash, RightWitness) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Collision));
}

TEST_CASE("AngelscriptCore.Identity.VMFingerprints.UnauthenticatedShellFreezeRejectsFingerprintQuery", "[Identity][VMFingerprints]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Type = nullptr;
	uint8 Bytes[32] = {};
	Bytes[0] = 1;
	AS_NAMESPACE_QUALIFIER asSStableKey Key;
	CHECK(AS_NAMESPACE_QUALIFIER asSStableKey::TryCreate(MakeArrayView(Bytes), Key));
	CHECK(Set->CreateObjectType(Key, "Shell", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Type) == asEDefinitionResult::Succeeded);
	CHECK(Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Set->Freeze() == asEDefinitionResult::Succeeded);
	AS_NAMESPACE_QUALIFIER asSSchemaHash Schema;
	TConstArrayView<uint8> Witness;
	CHECK(Type->TryGetSchemaHash(Schema, &Witness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::UnauthenticatedDefinition));
	CHECK(Schema.Digest.IsZero());
	CHECK(Witness.Num() == 0);
}

TEST_CASE("AngelscriptCore.Identity.VMFingerprints.BuildingAndIncompleteStatesRejectFingerprints", "[Identity][VMFingerprints]")
{
	FPointSet Building;
	CHECK(Building.Set->SetIdentityContext(Building.Context) == asEDefinitionResult::Succeeded);
	CHECK(Building.CreateType(TEXT("Point"), TEXT("vm-fingerprints"), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Building.Type));
	AS_NAMESPACE_QUALIFIER asSSchemaHash Schema;
	CHECK(Building.Type->TryGetSchemaHash(Schema) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::NotReady));
	CHECK(Building.AddIntField(*Building.Type, "x", ttInt, Building.X));
	CHECK(Building.AddIntField(*Building.Type, "y", ttInt, Building.Y));
	CHECK(Building.Type->TryGetSchemaHash(Schema) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::NotReady));
}

TEST_CASE("AngelscriptCore.Identity.VMFingerprints.HandleCycleTerminatesAndValueCyclePublishesNoHash", "[Identity][VMFingerprints]")
{
	FPointSet Cycle;
	CHECK(Cycle.Set->SetIdentityContext(Cycle.Context) == asEDefinitionResult::Succeeded);
	asCObjectType* A = nullptr;
	asCObjectType* B = nullptr;
	CHECK(Cycle.CreateType(TEXT("A"), TEXT("vm-fingerprints.cycle"), asOBJ_REF | asOBJ_SCRIPT_OBJECT, A));
	CHECK(Cycle.CreateType(TEXT("B"), TEXT("vm-fingerprints.cycle"), asOBJ_REF | asOBJ_SCRIPT_OBJECT, B));
	asCObjectProperty* AB = nullptr;
	asCObjectProperty* BA = nullptr;
	CHECK(Cycle.Set->AddProperty(*A, "Other", asCDataType::CreateObjectHandle(B, false), AB) == asEDefinitionResult::Succeeded);
	CHECK(Cycle.Set->AddProperty(*B, "Other", asCDataType::CreateObjectHandle(A, false), BA) == asEDefinitionResult::Succeeded);
	CHECK(Cycle.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Cycle.Set->Freeze() == asEDefinitionResult::Succeeded);
	AS_NAMESPACE_QUALIFIER asSSchemaHash SchemaA;
	AS_NAMESPACE_QUALIFIER asSSchemaHash SchemaB;
	CHECK(A->TryGetSchemaHash(SchemaA) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(B->TryGetSchemaHash(SchemaB) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));

	FPointSet ValueCycle;
	CHECK(ValueCycle.Set->SetIdentityContext(ValueCycle.Context) == asEDefinitionResult::Succeeded);
	asCObjectType* Left = nullptr;
	asCObjectType* Right = nullptr;
	asCObjectProperty* First = nullptr;
	asCObjectProperty* Second = nullptr;
	CHECK(ValueCycle.CreateType(TEXT("Left"), TEXT("vm-fingerprints.value-cycle"), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Left));
	CHECK(ValueCycle.CreateType(TEXT("Right"), TEXT("vm-fingerprints.value-cycle"), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Right));
	CHECK(ValueCycle.Set->AddProperty(*Left, "Value", asCDataType::CreateType(Right, false), First) == asEDefinitionResult::Succeeded);
	CHECK(ValueCycle.Set->AddProperty(*Right, "Value", asCDataType::CreateType(Left, false), Second) == asEDefinitionResult::Succeeded);
	CHECK(ValueCycle.Set->FinalizeLayouts() == (asEDefinitionResult::RecursiveValueType));
	AS_NAMESPACE_QUALIFIER asSSchemaHash Rejected;
	TConstArrayView<uint8> RejectedWitness;
	CHECK(Left->TryGetSchemaHash(Rejected, &RejectedWitness) != (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(Rejected.Digest.IsZero());
	CHECK(RejectedWitness.Num() == 0);
	CHECK(First->byteOffset == -1);
	CHECK(Second->byteOffset == -1);
}

TEST_CASE("AngelscriptCore.Identity.VMFingerprints.ConcurrentReadsAgree", "[Identity][VMFingerprints]")
{
	FPointSet Point;
	CHECK(Point.BuildPoint());
	AS_NAMESPACE_QUALIFIER asSSchemaHash Expected;
	CHECK(Point.Type->TryGetSchemaHash(Expected) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	std::atomic<int32> Failures{0};
	ParallelFor(32, [&](int32)
	{
		AS_NAMESPACE_QUALIFIER asSSchemaHash Hash;
		TConstArrayView<uint8> Witness;
		if (Point.Type->TryGetSchemaHash(Hash, &Witness) != AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded
			|| Hash != Expected
			|| Witness.Num() == 0)
		{
			Failures.fetch_add(1);
		}
	});
	CHECK(Failures.load() == 0);
}

TEST_CASE("AngelscriptCore.Identity.VMFingerprints.RetiredAuthenticDefinitionsRemainInspectable", "[Identity][VMFingerprints]")
{
	FPointSet Point;
	CHECK(Point.BuildPoint());
	FEngineOwner Engine;
	asCDefinitions* Installed = Point.Set.Get();
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Point.Set)) == (asERegistrationResult::Succeeded));
	Point.Type->AddRef();
	AS_NAMESPACE_QUALIFIER asSSchemaHash Schema;
	TConstArrayView<uint8> Witness;
	CHECK(Point.Type->TryGetSchemaHash(Schema, &Witness) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK_FALSE(Schema.Digest.IsZero());
	CHECK(Witness.Num() > 0);
	CHECK(Installed->GetState() == (asEDefinitionState::Attached));
	Engine.Reset();
	CHECK(Point.Set.Get() == nullptr);
	FEngineOwner Other;
	CHECK(Other.Ptr->RegisterExternalDefinitions(MoveTemp(Point.Set)) == (asERegistrationResult::InvalidArgument));
}

TEST_CASE("AngelscriptCore.Identity.VMFingerprints.EnumBaseInterfaceGenericAccessAndListChangeSchema", "[Identity][VMFingerprints]")
{
	auto MakeEnum = [](int Value, asCEnumType*& Out) -> FPointSet
	{
		FPointSet Fixture;
		Fixture.Set->SetIdentityContext(Fixture.Context);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("vm-fingerprints.enum");
		Descriptor.Name = TEXT("Color");
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Enum;
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		Fixture.Context->GetIdentityRegistry().InternNominalType(Descriptor, Key);
		Fixture.Set->CreateEnumType(Key, "Color", "", Out);
		Fixture.Set->AddEnumValue(*Out, "Red", Value);
		Fixture.Set->FinalizeLayouts();
		Fixture.Set->Freeze();
		return Fixture;
	};
	asCEnumType* FirstEnum = nullptr;
	asCEnumType* SecondEnum = nullptr;
	FPointSet EnumA = MakeEnum(1, FirstEnum);
	FPointSet EnumB = MakeEnum(2, SecondEnum);
	AS_NAMESPACE_QUALIFIER asSSchemaHash EnumSchemaA;
	AS_NAMESPACE_QUALIFIER asSSchemaHash EnumSchemaB;
	TConstArrayView<uint8> EnumWitnessA;
	TConstArrayView<uint8> EnumWitnessB;
	CHECK(FirstEnum->TryGetSchemaHash(EnumSchemaA, &EnumWitnessA) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(SecondEnum->TryGetSchemaHash(EnumSchemaB, &EnumWitnessB) == (AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded));
	CHECK(FirstEnum->GetStableKey() == SecondEnum->GetStableKey());
	CHECK(CompareSchemaFingerprints(EnumSchemaA, EnumWitnessA, EnumSchemaB, EnumWitnessB) == (AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Different));
}
}

