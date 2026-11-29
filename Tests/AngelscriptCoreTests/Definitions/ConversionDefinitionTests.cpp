#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "as_builder.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_type_context.h"
#include "Misc/ScopeExit.h"


namespace ConversionDefinitionsTestHelpers
{
struct FFixture
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TUniquePtr<asCDefinitions> Set = asCDefinitions::Create();
	asCObjectType* Owner = nullptr;
	asCScriptFunction* ToInt = nullptr;
	asCScriptFunction* ToFloat = nullptr;
	AS_NAMESPACE_QUALIFIER asSStableKey IntType;
	AS_NAMESPACE_QUALIFIER asSStableKey FloatType;
	bool Initialize()
	{
if (Set->SetIdentityContext(Context) != asEDefinitionResult::Succeeded) return false;
		Context->InternPrimitiveTypeUse(asEPrimitiveType::Int32, IntType);
		Context->InternPrimitiveTypeUse(asEPrimitiveType::Float64, FloatType);
		asSNominalTypeDescriptor Nominal;
		Nominal.StableScope = TEXT("conversion-definitions");
		Nominal.Name = TEXT("Source");
		Nominal.Kind = asETypeDeclKind::Class;
		asSStableKey OwnerKey;
		return Context->GetIdentityRegistry().InternNominalType(Nominal, OwnerKey) == asETypeIdentityStatus::Succeeded
			&& Set->CreateObjectType(OwnerKey, "Source", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Owner) == asEDefinitionResult::Succeeded
			&& AddConversion("opImplConv", IntType, ttInt, ToInt)
			&& AddConversion("opImplConv", FloatType, ttFloat64, ToFloat);
	}
	bool AddConversion(const char* Name, const AS_NAMESPACE_QUALIFIER asSStableKey& Destination, eTokenType Token, asCScriptFunction*& Out)
	{
asSFunctionIdentityDescriptor Descriptor;
		Descriptor.StableScope = TEXT("conversion-definitions");
		Descriptor.Name = UTF8_TO_TCHAR(Name);
		Descriptor.Kind = asEFunctionIdentityKind::Conversion;
		Descriptor.Owner = Owner->GetStableKey();
		Descriptor.ReturnType = Destination;
		Descriptor.ConversionDestination = Destination;
		asSStableKey Key;
		return Context->GetIdentityRegistry().InternFunction(Descriptor, Key) == asETypeIdentityStatus::Succeeded
			&& Set->CreateFunction(Key, Name, "", asFUNC_SCRIPT, Out) == asEDefinitionResult::Succeeded
			&& Set->DefineFunction(*Out, Set->Primitive(Token), {}, Owner) == asEDefinitionResult::Succeeded
			&& Set->SetFunctionDeclarationFacts(*Out, asEFunctionIdentityKind::Conversion, Owner) == asEDefinitionResult::Succeeded;
	}
	bool Freeze()
	{
		return Set->FinalizeLayouts() == asEDefinitionResult::Succeeded
			&& Set->Freeze() == asEDefinitionResult::Succeeded
			&& Set->ValidateFrozenDefinitions();
	}
};
struct FBuilderInput
{
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	explicit FBuilderInput(const FString& Source)
	{
		Sources = AngelscriptNativeEngineTest::MakeSourceList(TEXT("Main.as"), Source);
		Options.StableScope = TEXT("conversion-definitions.builder");
	}
};


TEST_CASE("AngelscriptCore.Definitions.ConversionDefinitions.DestinationDistinctConversionsPublishAuthenticatedFunctions", "[Definitions][ConversionDefinitions]")
{
FFixture Fixture;
	CHECK(Fixture.Initialize());
	CHECK_FALSE(Fixture.ToInt->GetStableKey() == Fixture.ToFloat->GetStableKey());
	CHECK(Fixture.Freeze());
	asSFunctionIdentityDescriptor IntIdentity;
	asSFunctionIdentityDescriptor FloatIdentity;
	auto& Registry = Fixture.Context->GetIdentityRegistry();
	CHECK(Registry.ResolveFunction(Fixture.ToInt->GetStableKey(), IntIdentity) == asETypeIdentityStatus::Succeeded);
	CHECK(Registry.ResolveFunction(Fixture.ToFloat->GetStableKey(), FloatIdentity) == asETypeIdentityStatus::Succeeded);
	CHECK(IntIdentity.Kind == asEFunctionIdentityKind::Conversion);
	CHECK(FloatIdentity.Kind == asEFunctionIdentityKind::Conversion);
	CHECK(IntIdentity.ConversionDestination == Fixture.IntType);
	CHECK(FloatIdentity.ConversionDestination == Fixture.FloatType);
	CHECK(IntIdentity.ReturnType == IntIdentity.ConversionDestination);
	CHECK(FloatIdentity.ReturnType == FloatIdentity.ConversionDestination);
	CHECK(Fixture.ToInt->GetEngine() == nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.ConversionDefinitions.TamperedConversionReturnOrKindCannotFreezeOrRegister", "[Definitions][ConversionDefinitions]")
{
	FFixture Fixture;
	CHECK(Fixture.Initialize());
	CHECK(Fixture.Freeze());
	const asCDataType Original = Fixture.ToInt->returnType;
	Fixture.ToInt->returnType = Fixture.Set->Primitive(ttBool);
	CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
	Fixture.ToInt->returnType = Original;
	CHECK(Fixture.Set->ValidateFrozenDefinitions());
	Fixture.ToInt->traits.SetTrait(asTRAIT_CONSTRUCTOR, true);
	CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	Fixture.ToInt->traits.SetTrait(asTRAIT_CONSTRUCTOR, false);
	CHECK(Fixture.Set->ValidateFrozenDefinitions());
	CHECK(Engine->RegisterExternalDefinitions(MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(Engine->FindFunction(Fixture.ToInt->GetStableKey()) == Fixture.ToInt);
}

TEST_CASE("AngelscriptCore.Definitions.ConversionDefinitions.ExposedConversionObjectTypeMustMatchDeclarationOwner", "[Definitions][ConversionDefinitions]")
{
	FFixture Fixture;
	CHECK(Fixture.Initialize());
	CHECK(Fixture.Freeze());
	asCObjectType* Original = Fixture.ToInt->objectType;
	Fixture.ToInt->objectType = nullptr;
	CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
	Fixture.ToInt->objectType = Original;
	CHECK(Fixture.Set->ValidateFrozenDefinitions());
	CHECK(Engine->RegisterExternalDefinitions(MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
}

TEST_CASE("AngelscriptCore.Definitions.ConversionDefinitions.ConversionDeclarationFactsRejectVoidAndParameterizedShapes", "[Definitions][ConversionDefinitions]")
{
FFixture Fixture;
	CHECK(Fixture.Initialize());
	asCScriptFunction* Parameterized = nullptr;
	asSFunctionIdentityDescriptor Descriptor;
	Descriptor.StableScope = TEXT("conversion-definitions");
	Descriptor.Name = TEXT("opConv");
	Descriptor.Kind = asEFunctionIdentityKind::Method;
	Descriptor.Owner = Fixture.Owner->GetStableKey();
	Descriptor.ReturnType = Fixture.IntType;
	asSStableParameter Parameter;
	Parameter.Type = Fixture.IntType;
	Descriptor.Parameters.Add(Parameter);
	asSStableKey Key;
	CHECK(Fixture.Context->GetIdentityRegistry().InternFunction(Descriptor, Key) == asETypeIdentityStatus::Succeeded);
	CHECK(Fixture.Set->CreateFunction(Key, "opConv", "", asFUNC_SCRIPT, Parameterized) == asEDefinitionResult::Succeeded);
	asSDefinitionParameter Argument;
	Argument.Name = "Extra";
	Argument.Type = Fixture.Set->Primitive(ttInt);
	CHECK(Fixture.Set->DefineFunction(*Parameterized, Fixture.Set->Primitive(ttInt), {Argument}, Fixture.Owner) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->SetFunctionDeclarationFacts(*Parameterized, asEFunctionIdentityKind::Conversion, Fixture.Owner) == asEDefinitionResult::InvalidSignature);
}

TEST_CASE("AngelscriptCore.Definitions.ConversionDefinitions.BuilderPublishesDestinationDistinctConversionsAndRejectsVoidShape", "[Definitions][ConversionDefinitions]")
{
	FBuilderInput Valid(TEXT("class Source { int opImplConv() const; float64 opImplConv() const; }"));
	asCBuilder Builder(Valid.Sources, Valid.Options);
	CHECK(Builder.RunThrough());
	TUniquePtr<asCDefinitions> Set = Builder.TakeDefinitions();
	CHECK(bool(Set));
	CHECK(Set->ValidateFrozenDefinitions());
	TArray<const asCScriptFunction*> Conversions;
	for (const asCScriptFunction* Function : Set->GetFunctions())
		if (Function->name == "opImplConv") Conversions.Add(Function);
	CHECK(Conversions.Num() == 2);
	CHECK_FALSE(Conversions[0]->GetStableKey() == Conversions[1]->GetStableKey());
	auto Context = Set->GetIdentityContext();
	CHECK(Context.IsValid());
	for (const asCScriptFunction* Function : Conversions)
	{
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Identity;
		CHECK(Context->GetIdentityRegistry().ResolveFunction(Function->GetStableKey(), Identity) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
		CHECK(Identity.Kind == AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Conversion);
		CHECK(Identity.ConversionDestination == Identity.ReturnType);
	}

	FBuilderInput Invalid(TEXT("class Source { void opConv(); int Later(); }"));
	asCBuilder Rejected(Invalid.Sources, Invalid.Options);
	CHECK_FALSE(Rejected.RunThrough());
	CHECK_FALSE(bool(Rejected.GetDefinitions()));
}
}

