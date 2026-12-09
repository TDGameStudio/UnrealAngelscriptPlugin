#pragma once
#include "AngelscriptBinds.h"
#include "Binds/Bind_Delegates.h"
#include "UObject/UnrealType.h"

// Explicit owners supply each reflected signature. No process-wide reflection scan.
namespace AngelscriptNativeMulticastDelegateBinds
{
	template<typename Delegate, typename Owner>
	struct TEvent
	{
		static void Declare(FAngelscriptBinds& Binds, const TCHAR* Name, const TCHAR* PropertyName, const TCHAR* NativeHeader)
		{
			static_assert(TIsDerivedFrom<Delegate, FMulticastScriptDelegate>::Value);
			const auto* Property = FindFProperty<FMulticastDelegateProperty>(Owner::StaticClass(), PropertyName);
			check(Property && Property->SignatureFunction);
			UDelegateFunction* NativeSignature = CastChecked<UDelegateFunction>(Property->SignatureFunction);
			Binds.RegisterTypeForTarget(MakeShared<FMulticastScriptDelegateType>(Name, NativeSignature, FString(NativeHeader)));
			Binds.ValueClassForTarget<Delegate>(FString(Name), {});
		}
		static void Construct(Delegate* Self) { new(Self) Delegate(); }
		static void CopyConstruct(Delegate* Self, const Delegate& Other) { new(Self) Delegate(Other); }
		static void Destruct(Delegate* Self) { Self->~Delegate(); }
		static Delegate& Assign(Delegate* Self, const Delegate& Other) { *Self = Other; return *Self; }
		static bool IsBound(const Delegate* Self) { return Self->IsBound(); }
		static void Clear(Delegate* Self) { Self->Clear(); }
		static void AddUFunction(Delegate* Self, asCScriptFunction* ScriptFunction, UObject* Target, const FName& Function)
		{
			UDelegateFunction* Signature = static_cast<UDelegateFunction*>(ScriptFunction->userData);
			FAngelscriptMulticastDelegateOperations::AddUFunction_Signature(Self, Target, Function, Signature);
		}
		static void Unbind(Delegate* Self, UObject* Target, const FName& Function)
		{
			FAngelscriptMulticastDelegateOperations::Unbind(Self, Target, Function);
		}
		static void UnbindObject(Delegate* Self, UObject* Target)
		{
			FAngelscriptMulticastDelegateOperations::UnbindObject(Self, Target);
		}
		static void Bind(FAngelscriptBinds& Binds, const TCHAR* Name)
		{
			const TSharedRef<FAngelscriptType>* RegisteredType = Binds.IsSharedDefinitions()
				? Binds.GetTargetBindState().HostTypeAdapters.Find(FString(Name))
				: Binds.GetTargetTypeDatabase().TypesByAngelscriptName.Find(FString(Name));
			check(RegisteredType != nullptr);
			UDelegateFunction* Signature = static_cast<UDelegateFunction*>((*RegisteredType)->GetData());
			check(Signature != nullptr);

			auto Event = Binds.ExistingClassForTarget(FString(Name));
			Event.Constructor("void f()", &Construct);
			Event.Constructor(FString::Printf(TEXT("void f(const %s& Other)"), Name), &CopyConstruct);
			Event.Destructor("void f()", &Destruct);
			Event.Method(FString::Printf(TEXT("%s& opAssign(const %s& Other)"), Name, Name), &Assign);
			Event.Method("bool IsBound() const", &IsBound);
			Event.Method("void Clear()", &Clear);
			Event.Method("void AddUFunction(const UObject Object,const FName& FunctionName)", &AddUFunction, Signature)
				.PassScriptFunctionAsFirstParam();
			Event.Method("void Unbind(UObject Object,const FName& FunctionName)", &Unbind);
			Event.Method("void UnbindObject(UObject Object)", &UnbindObject);
		}
	};
}
