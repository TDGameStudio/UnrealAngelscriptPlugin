#include "Binds/Bind_TArray_Native.h"
#include "Binds/Bind_TArray_Structs.h"
#include "Binds/Bind_NativeContainerFunctions.h"
#include "AngelscriptEngine.h"
#include "Containers/ScriptArray.h"
#include "Containers/Set.h"
#include "Misc/ScopeExit.h"
#include "as_context.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_namespace.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_thread.h"
#include "as_vm_object.h"
#include "frontend/Sema/as_call_assessment.h"
#include "frontend/AST/as_type_context.h"
#include "frontend/AST/as_ast_context.h"
#include "frontend/AST/as_ast_cast.h"

namespace UE::Angelscript::Private
{
namespace NativeArrayBinding
{
	thread_local TSet<const FScriptArray*> SortingArrays;
	thread_local TSet<const FScriptArray*> EqualityArrays;
	thread_local TSet<const FScriptArray*> ElementLifetimeArrays;
	thread_local TMap<const FScriptArray*, int32> IteratingArrays;
	void RetainIterator(const FArrayIterator& Iterator)
	{
#if WITH_EDITOR
		if (Iterator.Array) ++IteratingArrays.FindOrAdd(Iterator.Array);
#endif
	}
	void ReleaseIterator(const FArrayIterator& Iterator)
	{
#if WITH_EDITOR
		if (Iterator.Array)
		{
			int32* Count = IteratingArrays.Find(Iterator.Array);
			check(Count && *Count > 0);
			if (--*Count == 0) IteratingArrays.Remove(Iterator.Array);
		}
#endif
	}
	struct FNativeArrayOperations
	{
		asCDataType Element;
		asCObjectType* Object = nullptr;
		int32 Size = 0;
		uint32 Alignment = 1;
		bool bHandle = false;
		const asSNativeReferenceStorage* NativeReference = nullptr;
		asCScriptFunction* EqualsFunction = nullptr;

		void* At(FScriptArray& Array, int32 Index) const { return static_cast<uint8*>(Array.GetData()) + SIZE_T(Index) * Size; }
		bool Failed(asCScriptEngine& Engine) const
		{
			if (auto* Tld = asCThreadManager::GetLocalData(); Tld && Tld->activeExecution && Tld->activeExecution->jitEngine == &Engine)
			{
				return Tld->activeExecution->bExceptionThrown;
			}
			asIScriptContext* Context = asGetActiveContext();
			return Context && Context->GetEngine() == &Engine && Context->GetState() == asEXECUTION_EXCEPTION;
		}
		bool Fail(asCScriptEngine& Engine, const char* Message) const
		{
			if (auto* Tld = asCThreadManager::GetLocalData(); Tld && Tld->activeExecution && Tld->activeExecution->jitEngine == &Engine)
			{
				FAngelscriptEngine::Throw(Message);
				return false;
			}
			if (asIScriptContext* Context = asGetActiveContext(); Context && Context->GetEngine() == &Engine) Context->SetException(Message);
			return false;
		}
		asCScriptFunction* Constructor(asUINT Arity) const
		{
			if (!Object) return nullptr;
			for (asUINT Index = 0; Index < Object->metadataBehaviours.GetLength(); ++Index)
			{
				const auto& Behaviour = Object->metadataBehaviours[Index];
				if (Behaviour.kind == asBEHAVE_CONSTRUCT && Behaviour.function && Behaviour.function->funcType == asFUNC_SYSTEM
					&& Behaviour.function->GetParamCount() == Arity
					&& (!Arity || Behaviour.function->parameterTypes[0].GetTypeInfo() == Object)) return Behaviour.function;
			}
			return nullptr;
		}
		asCScriptFunction* EqualityFunction() const
		{
			if (EqualsFunction) return EqualsFunction;
			if (!Object) return nullptr;
			// Native templates can precede completion of their element method capture.
			// Read the published metadata without writing the shared operations cache.
			for (asUINT Index = 0; Index < Object->metadataMethods.GetLength(); ++Index)
			{
				asCScriptFunction* Method = Object->metadataMethods[Index];
				if (Method && Method->IsReadOnly() && Method->name == "opEquals" && Method->GetParamCount() == 1
					&& Method->parameterTypes[0].GetTypeInfo() == Object && Method->returnType.GetTokenType() == ttBool) return Method;
			}
			return nullptr;
		}
		void* ReadHandle(void* Address) const
		{
			return NativeReference ? NativeReference->Read(Address, Object) : *static_cast<void**>(Address);
		}
		bool Equal(asCScriptEngine& Engine, void* ElementAddress, void* Value) const
		{
			// Array storage can use a native interface pair; the input is a VM handle cell.
			if (bHandle) return ReadHandle(ElementAddress) == *static_cast<void**>(Value);
			if (Object)
			{
				// Match the retained query contract: a non-comparable value has no match.
				asCScriptFunction* Equals = EqualityFunction();
				if (!Equals) return false;
				asIScriptContext* Outer = asGetActiveContext();
				asIScriptContext* Context = Engine.CreateContext();
				if (!Context) return Fail(Engine, "Could not create array equality context.");
				int Result = Context->Prepare(Equals);
				if (Result >= 0) Result = Context->SetObject(ElementAddress);
				if (Result >= 0) Result = Context->SetArgAddress(0, Value);
				if (Result >= 0) Result = Context->Execute();
				const bool bEqual = Result == asEXECUTION_FINISHED && Context->GetReturnByte() != 0;
				const FString Error = Result == asEXECUTION_FINISHED ? FString() : FString::Printf(TEXT("Array equality failed: %s"),
					Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("could not prepare or execute"));
				Context->Release();
				if (!Error.IsEmpty() && Outer && Outer->GetEngine() == &Engine) Outer->SetException(TCHAR_TO_UTF8(*Error));
				return bEqual;
			}
			if (Element.GetTokenType() == ttFloat32) return *static_cast<const float*>(ElementAddress) == *static_cast<const float*>(Value);
			if (Element.GetTokenType() == ttFloat64) return *static_cast<const double*>(ElementAddress) == *static_cast<const double*>(Value);
			return FMemory::Memcmp(ElementAddress, Value, Size) == 0;
		}
		int32 FindIndex(asCScriptEngine& Engine, FScriptArray& Array, void* Value) const
		{
			for (int32 Index = 0; Index < Array.Num(); ++Index)
			{
				if (Equal(Engine, At(Array, Index), Value)) return Index;
				if (Failed(Engine)) return INDEX_NONE;
			}
			return INDEX_NONE;
		}

		bool CanMutate(asCScriptEngine& Engine, const FScriptArray& Array) const
		{
			if (SortingArrays.Contains(&Array)) return Fail(Engine, "Cannot modify an array while sorting it.");
			if (ElementLifetimeArrays.Contains(&Array)) return Fail(Engine, "Cannot modify an array during element lifetime callbacks.");
			if (EqualityArrays.Contains(&Array)) return Fail(Engine, "Cannot modify an array during equality comparison.");
#if WITH_EDITOR
			if (IteratingArrays.Contains(&Array)) return Fail(Engine, "Cannot modify an array during iteration.");
#endif
			return true;
		}
		void SwapElements(asCScriptEngine& Engine, FScriptArray& Array, int32 First, int32 Second) const
		{
			if (!CanMutate(Engine, Array)) return;
			if (!Array.IsValidIndex(First) || !Array.IsValidIndex(Second))
			{ Fail(Engine, "Array index out of bounds."); return; }
			// Move complete native slots without changing storage or ownership.
			if (First != Second) Array.SwapMemory(First, Second, Size);
		}
		void Reserve(asCScriptEngine& Engine, FScriptArray& Array, int32 Requested) const
		{
			if (!CanMutate(Engine, Array) || Requested <= Array.Max()) return;
			const int32 ExistingNum = Array.Num(), Delta = Requested - ExistingNum;
			// Grow raw slack without constructing values. Retire only the temporary
			// tail count; existing values and their ownership remain untouched.
			Array.Add(Delta, Size, Alignment);
			Array.Remove(ExistingNum, Delta, Size, Alignment, EAllowShrinking::No);
		}

		bool DefaultElement(asCScriptEngine& Engine, void* Destination) const
		{
			if (bHandle || !Object) { FMemory::Memzero(Destination, Size); return true; }
			if (asCScriptFunction* Default = Constructor(0))
			{
				if (auto Interface = Engine.AcquireSystemInterface(Default))
				{
					Engine.CallObjectMethod(Destination, Interface.get(), Default);
					return !Failed(Engine);
				}
			}
			if (Object->flags & asOBJ_POD) { FMemory::Memzero(Destination, Size); return true; }
			return Fail(Engine, "Array element has no native default constructor.");
		}
		bool SetNum(asCScriptEngine& Engine, FScriptArray& Array, int32 NewNum) const
		{
			if (!CanMutate(Engine, Array)) return false;
			if (NewNum < 0) return Fail(Engine, "Invalid negative Num.");
			const int32 PreviousNum = Array.Num();
			if (NewNum == PreviousNum) return true;
			ElementLifetimeArrays.Add(&Array);
			ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Array); };
			if (NewNum < PreviousNum)
			{
				for (int32 Index = NewNum; Index < PreviousNum; ++Index) DestroyElement(Engine, At(Array, Index));
				Array.SetNumUninitialized(NewNum, Size, Alignment);
				return !Failed(Engine);
			}
			// Construct only the candidate tail. A constructor exception must not
			// change the original count, allocation, values or reference ownership.
			FScriptArray Tail;
			const int32 Added = NewNum - PreviousNum;
			Tail.Add(Added, Size, Alignment);
			int32 Constructed = 0;
			ON_SCOPE_EXIT { for (int32 Index = Constructed; Index > 0; --Index) DestroyElement(Engine, At(Tail, Index - 1)); };
			for (; Constructed < Added; ++Constructed)
				if (!DefaultElement(Engine, At(Tail, Constructed))) return false;
			Array.Add(Added, Size, Alignment);
			FMemory::Memcpy(At(Array, PreviousNum), Tail.GetData(), SIZE_T(Added) * Size);
			Constructed = 0; // Relocation transfers each newly constructed value once.
			return true;
		}
		void Reset(asCScriptEngine& Engine, FScriptArray& Array, int32 ReservedSize) const
		{
			if (!CanMutate(Engine, Array)) return;
			ElementLifetimeArrays.Add(&Array);
			ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Array); };
			for (int32 Index = 0; Index < Array.Num(); ++Index) DestroyElement(Engine, At(Array, Index));
			// FScriptArray::Reset preserves existing slack, also for negative input.
			Array.Reset(ReservedSize, Size, Alignment);
		}
		template<typename T> static int32 CompareNumber(const void* Left, const void* Right)
		{
			const T A = *static_cast<const T*>(Left), B = *static_cast<const T*>(Right);
			return A < B ? -1 : A > B ? 1 : 0;
		}
		template<typename T> static int32 CompareFloat(const void* Left, const void* Right)
		{
			const T A = *static_cast<const T*>(Left), B = *static_cast<const T*>(Right);
			// Keep NaNs together after numbers in ascending order. Treating every
			// NaN as equal to every number would not define a consistent order.
			const bool Na = FMath::IsNaN(A), Nb = FMath::IsNaN(B);
			if (Na || Nb) return Na == Nb ? 0 : Na ? 1 : -1;
			return A < B ? -1 : A > B ? 1 : 0;
		}
		using FScalarCompare = int32 (*)(const void*, const void*);
		FScalarCompare ScalarComparison() const
		{
			if (Object) return nullptr;
            if (Element.IsEnumType()) return &CompareNumber<int32>;
			switch (Element.GetTokenType())
			{
			case ttBool: return &CompareNumber<bool>;
			case ttInt8: return &CompareNumber<int8>;
			case ttInt16: return &CompareNumber<int16>;
			case ttInt: return &CompareNumber<int32>;
			case ttInt64: return &CompareNumber<int64>;
			case ttUInt8: return &CompareNumber<uint8>;
			case ttUInt16: return &CompareNumber<uint16>;
			case ttUInt: return &CompareNumber<uint32>;
			case ttUInt64: return &CompareNumber<uint64>;
			case ttFloat32: return &CompareFloat<float>;
			case ttFloat64: return &CompareFloat<double>;
			default: return nullptr;
			}
		}
		asCScriptFunction* ComparisonMethod() const
		{
			if (!Object) return nullptr;
			// Script class methods may be completed after template registration.
			// Resolve on use against this instance's retained definition graph.
			for (asUINT Index = 0; Index < Object->metadataMethods.GetLength(); ++Index)
			{
				auto* Method = Object->metadataMethods[Index];
				if (!Method || Method->name != "opCmp" || !Method->IsReadOnly() || Method->GetParamCount() != 1
					|| Method->returnType.GetTokenType() != ttInt || Method->returnType.IsReference()) continue;
				const auto& Parameter = Method->parameterTypes[0];
				if (Parameter.GetTypeInfo() != Object) continue;
				if (Parameter.IsReference() && (!Parameter.IsReadOnly() || Method->inOutFlags[0] != asTM_INREF)) continue;
				if (!bHandle && !Parameter.IsReference()) continue;
				return Method;
			}
			return nullptr;
		}
		bool Sort(asCScriptEngine& Engine, FScriptArray& Array, bool Descending) const
		{
			if (!CanMutate(Engine, Array)) return false;
			const auto Scalar = ScalarComparison();
			auto* Method = Scalar ? nullptr : ComparisonMethod();
			if (!Scalar && !Method) return Fail(Engine, "Array element type not sortable. Implement int opCmp(...) const.");
			const int32 Count = Array.Num();
			if (Count < 2) return true;
			SortingArrays.Add(&Array);
			ON_SCOPE_EXIT { SortingArrays.Remove(&Array); };
			asIScriptContext* Context = Method ? Engine.CreateContext() : nullptr;
			if (Method && !Context) return Fail(Engine, "Could not create array comparison context.");
			ON_SCOPE_EXIT { if (Context) Context->Release(); };
			const auto Compare = [&](int32 Left, int32 Right, int32& Order)
			{
				void* A = At(Array, Left); void* B = At(Array, Right);
				if (Scalar) { Order = Scalar(A, B); return true; }
				void* Other = bHandle ? ReadHandle(B) : B;
				if (bHandle)
				{
					A = ReadHandle(A);
					if (!A || !Other) { Order = A == Other ? 0 : A ? 1 : -1; return true; }
				}
				// VM bytecode borrows its incoming handle and retains a separate
				// parameter local. Native/raw handles instead use Context incoming-
				// slot cleanup on exceptions, so only those need an input hold.
				const bool RetainInput = bHandle && !Method->parameterTypes[0].IsReference() && !asVmHeaderFromPayload(Other);
				int Result = Context->Prepare(Method);
				if (Result >= 0) Result = Context->SetObject(A);
				if (Result >= 0)
				{
					if (!bHandle) Result = Context->SetArgAddress(0, B);
					else if (Method->parameterTypes[0].IsReference()) Result = Context->SetArgAddress(0, &Other);
					else
					{
						if (RetainInput) Engine.AddRefScriptObject(Other, Object);
						Result = Context->SetArgObject(0, Other);
						if (Result < 0 && RetainInput) Engine.ReleaseScriptObject(Other, Object);
					}
				}
				if (Result >= 0) Result = Context->Execute();
				// A successful return leaves the native/raw input hold to its caller.
				if (Result == asEXECUTION_FINISHED && RetainInput)
					Engine.ReleaseScriptObject(Other, Object);
				if (Result != asEXECUTION_FINISHED)
				{
					const FString Error = FString::Printf(TEXT("Array comparison failed: %s"), Context->GetExceptionString()
						? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("could not prepare or execute"));
					return Fail(Engine, TCHAR_TO_UTF8(*Error));
				}
				Order = static_cast<int32>(Context->GetReturnDWord());
				return true;
			};
			// Compare indices while the original storage stays intact. An exception
			// discards only this candidate permutation, without moving any values.
			TArray<int32> Indices, Scratch;
			Indices.SetNumUninitialized(Count); Scratch.SetNumUninitialized(Count);
			for (int32 Index = 0; Index < Count; ++Index) Indices[Index] = Index;
			for (int64 Width = 1; Width < Count; Width *= 2)
			{
				for (int64 Begin = 0; Begin < Count; Begin += Width * 2)
				{
					const int64 Middle = FMath::Min<int64>(Begin + Width, Count), End = FMath::Min<int64>(Begin + Width * 2, Count);
					int64 Left = Begin, Right = Middle, Destination = Begin;
					while (Left < Middle && Right < End)
					{
						int32 Order = 0;
						if (!Compare(Indices[Left], Indices[Right], Order)) return false;
						const bool TakeLeft = Descending ? Order >= 0 : Order <= 0;
						Scratch[Destination++] = TakeLeft ? Indices[Left++] : Indices[Right++];
					}
					while (Left < Middle) Scratch[Destination++] = Indices[Left++];
					while (Right < End) Scratch[Destination++] = Indices[Right++];
				}
				Swap(Indices, Scratch);
			}
			void* Temporary = FMemory::Malloc(Size, Alignment);
			if (!Temporary) return Fail(Engine, "Could not allocate an array sorting value.");
			ON_SCOPE_EXIT { FMemory::Free(Temporary); };
			// Native array elements are relocatable. Transfer each complete slot
			// through its cycle, without copying/destroying strings or references.
			for (int32 Begin = 0; Begin < Count; ++Begin)
			{
				if (Indices[Begin] == Begin) continue;
				FMemory::Memcpy(Temporary, At(Array, Begin), Size);
				int32 Destination = Begin;
				while (Indices[Destination] != Begin)
				{
					const int32 Source = Indices[Destination];
					FMemory::Memcpy(At(Array, Destination), At(Array, Source), Size);
					Indices[Destination] = Destination; Destination = Source;
				}
				FMemory::Memcpy(At(Array, Destination), Temporary, Size); Indices[Destination] = Destination;
			}
			return true;
		}

		bool CopyElement(asCScriptEngine& Engine, void* Destination, void* Source, bool bNativeSource = true) const
		{
			if (bHandle)
			{
				void* Value = bNativeSource ? ReadHandle(Source) : *static_cast<void**>(Source);
				if (NativeReference)
				{
					FMemory::Memzero(Destination, Size);
					NativeReference->Write(Destination, Value, Object);
				}
				else *static_cast<void**>(Destination) = Value;
				Engine.AddRefScriptObject(Value, Object);
				return true;
			}
			if (!Object || (Object->flags & asOBJ_POD)) { FMemory::Memcpy(Destination, Source, Size); return true; }
			if (asCScriptFunction* Copy = Constructor(1))
			{
				if (auto Interface = Engine.AcquireSystemInterface(Copy))
				{
					Engine.CallObjectMethod(Destination, Source, Interface.get(), Copy);
					return !Failed(Engine);
				}
			}
			return Fail(Engine, "Array element has no native copy constructor.");
		}
		void DestroyElement(asCScriptEngine& Engine, void* Address) const
		{
			if (bHandle) Engine.ReleaseScriptObject(ReadHandle(Address), Object);
			else if (Object) asVmInvokeDestruct(Address, Object, &Engine);
		}
		void DestroyElements(asCScriptEngine& Engine, FScriptArray& Array) const
		{
			for (int32 Index = Array.Num(); Index > 0; --Index) DestroyElement(Engine, At(Array, Index - 1));
		}
		bool Assign(asCScriptEngine& Engine, FScriptArray& Destination, FScriptArray& Source) const
		{
			if (!CanMutate(Engine, Destination)) return false;
			if (&Destination == &Source) return true;
			FScriptArray Copy;
			int32 Constructed = 0;
			ON_SCOPE_EXIT { for (int32 Index = Constructed; Index > 0; --Index) DestroyElement(Engine, At(Copy, Index - 1)); };
			Copy.Add(Source.Num(), Size, Alignment);
			for (int32 Index = 0; Index < Source.Num(); ++Index)
			{
				if (!CopyElement(Engine, At(Copy, Index), At(Source, Index))) return false;
				++Constructed;
			}
			DestroyElements(Engine, Destination);
			Destination.MoveAssign(Copy, Size, Alignment);
			Constructed = 0;
			return true;
		}
		bool MoveAssignFrom(asCScriptEngine& Engine, FScriptArray& Destination, FScriptArray& Source) const
		{
			if (!CanMutate(Engine, Destination) || !CanMutate(Engine, Source)) return false;
			if (&Destination == &Source) return Fail(Engine, "Cannot move assign an array into itself.");
			ElementLifetimeArrays.Add(&Destination); ElementLifetimeArrays.Add(&Source);
			ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Source); ElementLifetimeArrays.Remove(&Destination); };
			DestroyElements(Engine, Destination);
			Destination.MoveAssign(Source, Size, Alignment);
			return !Failed(Engine);
		}
		bool Insert(asCScriptEngine& Engine, FScriptArray& Array, void* Source, int32 Index) const
		{
			if (!CanMutate(Engine, Array)) return false;
			if (Index < 0 || Index > Array.Num()) return Fail(Engine, "Array index out of bounds. Need to insert between 0 and ArraySize.");
			const UPTRINT Begin = reinterpret_cast<UPTRINT>(Array.GetData());
			const UPTRINT Address = reinterpret_cast<UPTRINT>(Source);
			if (Address >= Begin && Address < Begin + SIZE_T(Array.Num()) * Size)
				return Fail(Engine, "Cannot Insert an element from the same array by reference. Copy it to a temporary first.");
			// Copy before moving storage. Transfer the completed native value into its new slot.
			void* Preserved = FMemory::Malloc(Size, Alignment);
			if (!Preserved) return Fail(Engine, "Could not allocate an array insertion value.");
			ON_SCOPE_EXIT { FMemory::Free(Preserved); };
			if (!CopyElement(Engine, Preserved, Source, false)) return false;
			Array.Insert(Index, 1, Size, Alignment);
			FMemory::Memcpy(At(Array, Index), Preserved, Size);
			return true;
		}
		void RemoveAt(asCScriptEngine& Engine, FScriptArray& Array, int32 Index) const
		{
			if (!CanMutate(Engine, Array)) return;
			if (!Array.IsValidIndex(Index)) { Fail(Engine, "Array index out of bounds."); return; }
			DestroyElement(Engine, At(Array, Index));
			Array.Remove(Index, 1, Size, Alignment);
		}


		bool CanCompareForEquality() const { return bHandle || !Object || EqualityFunction(); }
		bool AddUnique(asCScriptEngine& Engine, FScriptArray& Array, void* Value) const
		{
			if (!CanMutate(Engine, Array)) return false;
			if (!CanCompareForEquality()) return Fail(Engine, "Cannot AddUnique, array element type cannot be compared for equality.");
			{
				EqualityArrays.Add(&Array);
				ON_SCOPE_EXIT { EqualityArrays.Remove(&Array); };
				if (FindIndex(Engine, Array, Value) != INDEX_NONE) return false;
				if (Failed(Engine)) return false;
			}
			if (Array.Num() == MAX_int32) return Fail(Engine, "Array AddUnique exceeds the maximum element count.");
			ElementLifetimeArrays.Add(&Array);
			ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Array); };
			// Complete the native slot before changing count/allocation. The incoming
			// value can borrow array storage (including an interface object cell).
			void* Candidate = FMemory::Malloc(Size, Alignment);
			if (!Candidate) return Fail(Engine, "Could not allocate an array unique value.");
			ON_SCOPE_EXIT { FMemory::Free(Candidate); };
			if (!CopyElement(Engine, Candidate, Value, false)) return false;
			const int32 Index = Array.Add(1, Size, Alignment);
			FMemory::Memcpy(At(Array, Index), Candidate, Size); // Transfer completed ownership once.
			return true;
		}
		int32 Remove(asCScriptEngine& Engine, FScriptArray& Array, void* Value) const
		{
			if (!CanMutate(Engine, Array)) return 0;
			if (!CanCompareForEquality())
			{ Fail(Engine, "Cannot Remove, array element type cannot be compared for equality."); return 0; }
			TArray<int32> Matches;
			{
				EqualityArrays.Add(&Array);
				ON_SCOPE_EXIT { EqualityArrays.Remove(&Array); };
				// Retain the original backwards comparison order. Gather every match
				// before erasing: exceptions and aliased search values leave storage valid.
				for (int32 Index = Array.Num(); Index > 0; --Index)
				{
					if (Equal(Engine, At(Array, Index - 1), Value)) Matches.Add(Index - 1);
					if (Failed(Engine)) return 0;
				}
			}
			ElementLifetimeArrays.Add(&Array);
			ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Array); };
			for (const int32 Index : Matches)
			{
				DestroyElement(Engine, At(Array, Index));
				Array.Remove(Index, 1, Size, Alignment);
			}
			return Matches.Num();
		}
		int32 RemoveSingle(asCScriptEngine& Engine, FScriptArray& Array, void* Value) const
		{
			if (!CanMutate(Engine, Array)) return 0;
			if (!CanCompareForEquality())
			{ Fail(Engine, "Cannot RemoveSingle, array element type cannot be compared for equality"); return 0; }
			int32 Found = INDEX_NONE;
			{
				EqualityArrays.Add(&Array); ON_SCOPE_EXIT { EqualityArrays.Remove(&Array); };
				Found = FindIndex(Engine, Array, Value);
				if (Failed(Engine) || Found == INDEX_NONE) return 0;
			}
			ElementLifetimeArrays.Add(&Array); ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Array); };
			DestroyElement(Engine, At(Array, Found)); Array.Remove(Found, 1, Size, Alignment);
			return 1;
		}
		bool Append(asCScriptEngine& Engine, FScriptArray& Destination, FScriptArray& Source) const
		{
			if (!CanMutate(Engine, Destination)) return false;
			const int32 SourceNum = Source.Num();
			if (SourceNum == 0) return true;
			if (SourceNum > MAX_int32 - Destination.Num()) return Fail(Engine, "Array append exceeds the maximum element count.");
			if (ElementLifetimeArrays.Contains(&Source)) return Fail(Engine, "Cannot copy an array during element lifetime callbacks.");
			ElementLifetimeArrays.Add(&Destination);
			if (&Source != &Destination) ElementLifetimeArrays.Add(&Source);
			ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Destination); if (&Source != &Destination) ElementLifetimeArrays.Remove(&Source); };
			// Copy the original source before growing the destination. This also handles
			// self-append and keeps both arrays unchanged if a native copy fails.
			FScriptArray Tail;
			Tail.Add(SourceNum, Size, Alignment);
			int32 Constructed = 0;
			ON_SCOPE_EXIT { for (int32 Index = Constructed; Index > 0; --Index) DestroyElement(Engine, At(Tail, Index - 1)); };
			for (; Constructed < SourceNum; ++Constructed)
				if (!CopyElement(Engine, At(Tail, Constructed), At(Source, Constructed))) return false;
			const int32 PreviousNum = Destination.Num();
			Destination.Add(SourceNum, Size, Alignment);
			FMemory::Memcpy(At(Destination, PreviousNum), Tail.GetData(), SIZE_T(SourceNum) * Size);
			Constructed = 0; // Completed native slots and their ownership transfer once.
			return true;
		}
		bool Add(asCScriptEngine& Engine, FScriptArray& Array, void* Source) const
		{
			if (!CanMutate(Engine, Array)) return false;
			// A source element can point into this array; preserve it before growth relocates storage.
			void* Preserved = nullptr;
			bool bNativeSource = false;
			const UPTRINT Begin = reinterpret_cast<UPTRINT>(Array.GetData());
			const UPTRINT Address = reinterpret_cast<UPTRINT>(Source);
			if (Address >= Begin && Address < Begin + SIZE_T(Array.Num()) * Size)
			{
				Preserved = FMemory::Malloc(Size, Alignment);
				if (!Preserved || !CopyElement(Engine, Preserved, Source)) { FMemory::Free(Preserved); return false; }
				Source = Preserved;
				bNativeSource = true;
			}
			ON_SCOPE_EXIT { if (Preserved) { DestroyElement(Engine, Preserved); FMemory::Free(Preserved); } };
			const int32 Index = Array.Add(1, Size, Alignment);
			if (CopyElement(Engine, At(Array, Index), Source, bNativeSource)) return true;
			Array.Remove(Index, 1, Size, Alignment);
			return false;
		}
		bool OpEquals(asCScriptEngine& Engine, FScriptArray& Left, FScriptArray& Right) const
		{
			if (!CanCompareForEquality()) return Fail(Engine, "Cannot compare element type for equality.");
			if (Left.Num() != Right.Num()) return false;
			if (&Left == &Right) return true;
			EqualityArrays.Add(&Left);
			EqualityArrays.Add(&Right);
			ON_SCOPE_EXIT { EqualityArrays.Remove(&Right); EqualityArrays.Remove(&Left); };
			for (int32 Index = 0; Index < Left.Num(); ++Index)
			{
				if (!Equal(Engine, At(Left, Index), At(Right, Index))) return false;
				if (Failed(Engine)) return false;
			}
			return true;
		}
		bool CopyRange(asCScriptEngine& Engine, FScriptArray& Dest, FScriptArray& Source, int32 SourceIndex, int32 Count, int32 TargetIndex) const
		{
			if (!CanMutate(Engine, Dest)) return false;
			if (&Source == &Dest) return Fail(Engine, "Cannot copy an array into itself.");
			if (Count < 0) return Fail(Engine, "Count should not be negative.");
			if (SourceIndex < 0 || SourceIndex > Source.Num() || Count > Source.Num() - SourceIndex)
				return Fail(Engine, "Source array out of bounds.");
			if (TargetIndex < 0 || TargetIndex > Dest.Num() || Count > Dest.Num() - TargetIndex)
				return Fail(Engine, "Target array out of bounds.");
			if (Count == 0) return true;
			if (ElementLifetimeArrays.Contains(&Source)) return Fail(Engine, "Cannot copy an array during element lifetime callbacks.");
			ElementLifetimeArrays.Add(&Dest);
			ElementLifetimeArrays.Add(&Source);
			ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Source); ElementLifetimeArrays.Remove(&Dest); };
			void* Temp = FMemory::Malloc(Size, Alignment);
			if (!Temp) return Fail(Engine, "Could not allocate temporary array copy slot.");
			ON_SCOPE_EXIT { FMemory::Free(Temp); };
			for (int32 Index = 0; Index < Count; ++Index)
			{
				if (!CopyElement(Engine, Temp, At(Source, SourceIndex + Index))) return false;
				DestroyElement(Engine, At(Dest, TargetIndex + Index));
				FMemory::Memcpy(At(Dest, TargetIndex + Index), Temp, Size);
				if (Failed(Engine)) return false;
			}
			return true;
		}
		bool SetNumZeroed(asCScriptEngine& Engine, FScriptArray& Array, int32 NewNum) const
		{
			if (!CanMutate(Engine, Array)) return false;
			if (NewNum < 0) return Fail(Engine, "Invalid negative Num.");
			if (!bHandle && Object && !(Object->flags & asOBJ_POD))
				return Fail(Engine, "SetNumZeroed is not valid for arrays of non-primitive types.");
			const int32 PreviousNum = Array.Num();
			if (NewNum == PreviousNum) return true;
			ElementLifetimeArrays.Add(&Array);
			ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Array); };
			if (NewNum < PreviousNum && bHandle)
			{
				for (int32 Index = NewNum; Index < PreviousNum; ++Index) DestroyElement(Engine, At(Array, Index));
			}
			Array.SetNumUninitialized(NewNum, Size, Alignment);
			if (NewNum > PreviousNum)
			{
				FMemory::Memzero(At(Array, PreviousNum), SIZE_T(NewNum - PreviousNum) * Size);
			}
			return !Failed(Engine);
		}
		int32 RemoveSingleSwap(asCScriptEngine& Engine, FScriptArray& Array, void* Value) const
		{
			if (!CanMutate(Engine, Array)) return 0;
			if (!CanCompareForEquality())
			{ Fail(Engine, "Cannot RemoveSingleSwap, array element type cannot be compared for equality."); return 0; }
			int32 Found = INDEX_NONE;
			{
				EqualityArrays.Add(&Array); ON_SCOPE_EXIT { EqualityArrays.Remove(&Array); };
				Found = FindIndex(Engine, Array, Value);
				if (Failed(Engine) || Found == INDEX_NONE) return 0;
			}
			ElementLifetimeArrays.Add(&Array); ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Array); };
			DestroyElement(Engine, At(Array, Found));
			const int32 SwapWith = Array.Num() - 1;
			if (SwapWith != Found) FMemory::Memcpy(At(Array, Found), At(Array, SwapWith), Size);
			Array.Remove(SwapWith, 1, Size, Alignment);
			return 1;
		}
		int32 RemoveSwap(asCScriptEngine& Engine, FScriptArray& Array, void* Value) const
		{
			if (!CanMutate(Engine, Array)) return 0;
			if (!CanCompareForEquality())
			{ Fail(Engine, "Cannot RemoveSwap, array element type cannot be compared for equality."); return 0; }
			int32 NumRemoved = 0;
			for (int32 Index = 0; Index < Array.Num(); ++Index)
			{
				bool bMatches = false;
				{
					EqualityArrays.Add(&Array); ON_SCOPE_EXIT { EqualityArrays.Remove(&Array); };
					bMatches = Equal(Engine, At(Array, Index), Value);
					if (Failed(Engine)) return NumRemoved;
				}
				if (bMatches)
				{
					ElementLifetimeArrays.Add(&Array); ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Array); };
					DestroyElement(Engine, At(Array, Index));
					const int32 SwapWith = Array.Num() - 1;
					if (SwapWith != Index) FMemory::Memcpy(At(Array, Index), At(Array, SwapWith), Size);
					Array.Remove(SwapWith, 1, Size, Alignment);
					++NumRemoved;
					--Index;
				}
			}
			return NumRemoved;
		}
		void RemoveAtSwap(asCScriptEngine& Engine, FScriptArray& Array, int32 Index) const
		{
			if (!CanMutate(Engine, Array)) return;
			if (!Array.IsValidIndex(Index)) { Fail(Engine, "Array index out of bounds."); return; }
			ElementLifetimeArrays.Add(&Array); ON_SCOPE_EXIT { ElementLifetimeArrays.Remove(&Array); };
			DestroyElement(Engine, At(Array, Index));
			const int32 SwapWith = Array.Num() - 1;
			if (SwapWith != Index) FMemory::Memcpy(At(Array, Index), At(Array, SwapWith), Size);
			Array.Remove(SwapWith, 1, Size, Alignment);
		}
		void Shuffle(asCScriptEngine& Engine, FScriptArray& Array) const
		{
			if (!CanMutate(Engine, Array)) return;
			const int32 LastIndex = Array.Num() - 1;
			for (int32 Index = 0; Index <= LastIndex; ++Index)
			{
				const int32 SwapIndex = FMath::RandRange(Index, LastIndex);
				if (Index != SwapIndex) Array.SwapMemory(Index, SwapIndex, Size);
			}
		}
		void Shrink(asCScriptEngine& Engine, FScriptArray& Array) const
		{
			if (!CanMutate(Engine, Array)) return;
			Array.Shrink(Size, Alignment);
		}
	};
	FNativeArrayOperations& Ops(asIScriptGeneric* Call) { return *static_cast<FNativeArrayOperations*>(Call->GetAuxiliary()); }
	asCScriptEngine& Engine(asIScriptGeneric* Call) { return *static_cast<asCScriptEngine*>(Call->GetEngine()); }
	FScriptArray& Self(asIScriptGeneric* Call) { return *static_cast<FScriptArray*>(Call->GetObject()); }
	void Construct(asIScriptGeneric* Call) { new (Call->GetObject()) FScriptArray(); }
	void CopyConstruct(asIScriptGeneric* Call)
	{
		new (Call->GetObject()) FScriptArray();
		if (!Ops(Call).Assign(Engine(Call), Self(Call), *static_cast<FScriptArray*>(Call->GetArgAddress(0)))) Self(Call).~FScriptArray();
	}
	void Destruct(asIScriptGeneric* Call) { Ops(Call).DestroyElements(Engine(Call), Self(Call)); Self(Call).~FScriptArray(); }
	void Assign(asIScriptGeneric* Call)
	{
		if (Ops(Call).Assign(Engine(Call), Self(Call), *static_cast<FScriptArray*>(Call->GetArgAddress(0)))) Call->SetReturnAddress(Call->GetObject());
	}
	void MoveAssignFrom(asIScriptGeneric* Call) { Ops(Call).MoveAssignFrom(Engine(Call), Self(Call), *static_cast<FScriptArray*>(Call->GetArgAddress(0))); }
	void RemoveSingle(asIScriptGeneric* Call) { Call->SetReturnDWord(Ops(Call).RemoveSingle(Engine(Call), Self(Call), Call->GetArgAddress(0))); }
	void IsEmpty(asIScriptGeneric* Call) { Call->SetReturnByte(Self(Call).Num() == 0); }
	void Add(asIScriptGeneric* Call) { Ops(Call).Add(Engine(Call), Self(Call), Call->GetArgAddress(0)); }

	void AddUnique(asIScriptGeneric* Call) { Call->SetReturnByte(Ops(Call).AddUnique(Engine(Call), Self(Call), Call->GetArgAddress(0))); }
	void Remove(asIScriptGeneric* Call) { Call->SetReturnDWord(Ops(Call).Remove(Engine(Call), Self(Call), Call->GetArgAddress(0))); }
	void Append(asIScriptGeneric* Call) { Ops(Call).Append(Engine(Call), Self(Call), *static_cast<FScriptArray*>(Call->GetArgAddress(0))); }
	void Insert(asIScriptGeneric* Call) { Ops(Call).Insert(Engine(Call), Self(Call), Call->GetArgAddress(0), static_cast<int32>(Call->GetArgDWord(1))); }
	void RemoveAt(asIScriptGeneric* Call) { Ops(Call).RemoveAt(Engine(Call), Self(Call), static_cast<int32>(Call->GetArgDWord(0))); }
	void SwapElements(asIScriptGeneric* Call) { Ops(Call).SwapElements(Engine(Call), Self(Call), static_cast<int32>(Call->GetArgDWord(0)), static_cast<int32>(Call->GetArgDWord(1))); }
	FArrayIterator& IteratorSelf(asIScriptGeneric* Call) { return *static_cast<FArrayIterator*>(Call->GetObject()); }
	void ConstructIterator(asIScriptGeneric* Call)
	{
		FArrayIterator* Result = new (Call->GetObject()) FArrayIterator();
		Result->Array = nullptr;
		Result->Stride = 0;
		Result->Index = 0;
		Result->bCanProceed = false;
	}
	void CreateIterator(asIScriptGeneric* Call)
	{
		auto* Result = new (Call->GetAddressOfReturnLocation()) FArrayIterator();
		Result->Array = &Self(Call); Result->Stride = Ops(Call).Size; Result->Index = 0; Result->bCanProceed = Result->Array->Num() > 0;
		RetainIterator(*Result);
	}
	void CopyIterator(asIScriptGeneric* Call)
	{
		auto* Result = new (Call->GetObject()) FArrayIterator(*static_cast<const FArrayIterator*>(Call->GetArgAddress(0)));
		RetainIterator(*Result);
	}
	void AssignIterator(asIScriptGeneric* Call)
	{
		auto& Result = IteratorSelf(Call); const auto& Other = *static_cast<const FArrayIterator*>(Call->GetArgAddress(0));
		if (&Result != &Other) { ReleaseIterator(Result); Result = Other; RetainIterator(Result); }
		Call->SetReturnAddress(&Result);
	}
	void DestroyIterator(asIScriptGeneric* Call) { ReleaseIterator(IteratorSelf(Call)); IteratorSelf(Call).~FArrayIterator(); }
	void ProceedIterator(asIScriptGeneric* Call)
	{
		auto& Iterator = IteratorSelf(Call);
		if (!Iterator.Array || Iterator.Index >= uint32(Iterator.Array->Num()))
		{
			if (auto* Tld = asCThreadManager::GetLocalData(); Tld && Tld->activeExecution && Tld->activeExecution->jitEngine == Call->GetEngine())
			{
				FAngelscriptEngine::Throw("Iterator out of bounds.");
			}
			else if (asIScriptContext* Context = asGetActiveContext(); Context && Context->GetEngine() == Call->GetEngine())
			{
				Context->SetException("Iterator out of bounds.");
			}
			return;
		}
		void* Address = static_cast<uint8*>(Iterator.Array->GetData()) + SIZE_T(Iterator.Stride) * Iterator.Index++;
		Iterator.bCanProceed = Iterator.Index < uint32(Iterator.Array->Num()); Call->SetReturnAddress(Address);
	}
	void Sort(asIScriptGeneric* Call) { Ops(Call).Sort(Engine(Call), Self(Call), Call->GetArgByte(0) != 0); }
	void Reserve(asIScriptGeneric* Call) { Ops(Call).Reserve(Engine(Call), Self(Call), static_cast<int32>(Call->GetArgDWord(0))); }
	void SetNum(asIScriptGeneric* Call) { Ops(Call).SetNum(Engine(Call), Self(Call), static_cast<int32>(Call->GetArgDWord(0))); }
	void SetNumZeroed(asIScriptGeneric* Call) { Ops(Call).SetNumZeroed(Engine(Call), Self(Call), static_cast<int32>(Call->GetArgDWord(0))); }
	void OpEquals(asIScriptGeneric* Call) { Call->SetReturnByte(Ops(Call).OpEquals(Engine(Call), Self(Call), *static_cast<FScriptArray*>(Call->GetArgAddress(0)))); }
	void CopyRange(asIScriptGeneric* Call)
	{
		Ops(Call).CopyRange(Engine(Call), Self(Call), *static_cast<FScriptArray*>(Call->GetArgAddress(0)),
			static_cast<int32>(Call->GetArgDWord(1)), static_cast<int32>(Call->GetArgDWord(2)), static_cast<int32>(Call->GetArgDWord(3)));
	}
	void RemoveSingleSwap(asIScriptGeneric* Call) { Call->SetReturnDWord(Ops(Call).RemoveSingleSwap(Engine(Call), Self(Call), Call->GetArgAddress(0))); }
	void RemoveSwap(asIScriptGeneric* Call) { Call->SetReturnDWord(Ops(Call).RemoveSwap(Engine(Call), Self(Call), Call->GetArgAddress(0))); }
	void RemoveAtSwap(asIScriptGeneric* Call) { Ops(Call).RemoveAtSwap(Engine(Call), Self(Call), static_cast<int32>(Call->GetArgDWord(0))); }
	void Shuffle(asIScriptGeneric* Call) { Ops(Call).Shuffle(Engine(Call), Self(Call)); }
	void Shrink(asIScriptGeneric* Call) { Ops(Call).Shrink(Engine(Call), Self(Call)); }
	void Max(asIScriptGeneric* Call) { Call->SetReturnDWord(Self(Call).Max()); }
	void GetSlack(asIScriptGeneric* Call) { Call->SetReturnDWord(Self(Call).GetSlack()); }
	void GetAllocatedSize(asIScriptGeneric* Call) { Call->SetReturnQWord(static_cast<asQWORD>(Self(Call).GetAllocatedSize(Ops(Call).Size))); }
	void Reset(asIScriptGeneric* Call) { Ops(Call).Reset(Engine(Call), Self(Call), static_cast<int32>(Call->GetArgDWord(0))); }
	void Empty(asIScriptGeneric* Call)
	{
		if (!Ops(Call).CanMutate(Engine(Call), Self(Call))) return;
		const int32 ReservedSize = static_cast<int32>(Call->GetArgDWord(0));
		if (ReservedSize < 0) { Ops(Call).Fail(Engine(Call), "Array reserve size cannot be negative."); return; }
		Ops(Call).DestroyElements(Engine(Call), Self(Call));
		Self(Call).Empty(ReservedSize, Ops(Call).Size, Ops(Call).Alignment);
	}
	void EnumReferences(asIScriptGeneric* Call)
	{
		for (int32 Index = 0; Index < Self(Call).Num(); ++Index)
		{
			void* Address = Ops(Call).At(Self(Call), Index);
			if (Ops(Call).bHandle)
			{
				void* Reference = Ops(Call).ReadHandle(Address);
				if (Reference && !(Ops(Call).Object->flags & asOBJ_NOCOUNT)) Engine(Call).GCEnumCallback(Reference);
			}
			else if (Ops(Call).Object && (Ops(Call).Object->flags & asOBJ_GC)) Engine(Call).ForwardGCEnumReferences(Address, Ops(Call).Object);
		}
	}
	void ReleaseReferences(asIScriptGeneric* Call)
	{
		Ops(Call).DestroyElements(Engine(Call), Self(Call));
		Self(Call).Empty(0, Ops(Call).Size, Ops(Call).Alignment);
	}
	void Num(asIScriptGeneric* Call) { Call->SetReturnDWord(Self(Call).Num()); }
	void IsValidIndex(asIScriptGeneric* Call) { Call->SetReturnByte(Self(Call).IsValidIndex(static_cast<int32>(Call->GetArgDWord(0)))); }
	void FindIndex(asIScriptGeneric* Call) { Call->SetReturnDWord(Ops(Call).FindIndex(Engine(Call), Self(Call), Call->GetArgAddress(0))); }
	void Contains(asIScriptGeneric* Call) { Call->SetReturnByte(Ops(Call).FindIndex(Engine(Call), Self(Call), Call->GetArgAddress(0)) != INDEX_NONE); }
	void Index(asIScriptGeneric* Call)
	{
		const int32 Offset = static_cast<int32>(Call->GetArgDWord(0));
		if (Offset < 0 || Offset >= Self(Call).Num()) { Ops(Call).Fail(Engine(Call), "Array index out of bounds."); return; }
		Call->SetReturnAddress(Ops(Call).At(Self(Call), Offset));
	}

	int32 LastIndex(asIScriptGeneric* Call)
	{
		const int32 FromEnd = static_cast<int32>(Call->GetArgDWord(0));
		if (FromEnd < 0 || FromEnd >= Self(Call).Num())
		{ Ops(Call).Fail(Engine(Call), "Array index out of bounds."); return INDEX_NONE; }
		return Self(Call).Num() - 1 - FromEnd;
	}
	void Last(asIScriptGeneric* Call)
	{
		const int32 Offset = LastIndex(Call); if (Offset == INDEX_NONE) return;
		Call->SetReturnAddress(Ops(Call).At(Self(Call), Offset));
	}
	void LastHandleValue(asIScriptGeneric* Call)
	{
		const int32 Offset = LastIndex(Call); if (Offset == INDEX_NONE) return;
		void* Handle = Ops(Call).ReadHandle(Ops(Call).At(Self(Call), Offset));
		if (Handle) Engine(Call).AddRefScriptObject(Handle, Ops(Call).Object);
		Call->SetReturnAddress(Handle);
	}
	void IndexHandleValue(asIScriptGeneric* Call)
	{
		const int32 Offset = static_cast<int32>(Call->GetArgDWord(0));
		if (Offset < 0 || Offset >= Self(Call).Num()) { Ops(Call).Fail(Engine(Call), "Array index out of bounds."); return; }
		void* Handle = Ops(Call).ReadHandle(Ops(Call).At(Self(Call), Offset));
		if (Handle) Engine(Call).AddRefScriptObject(Handle, Ops(Call).Object);
		// Transfer the retained handle; the array slot remains inaccessible for writes.
		Call->SetReturnAddress(Handle);
	}


}
	// The signature is constructed from the registered sibling template identity.
	asCQualType DescribeIteratorType(asCASTContext& Context, const asCGenericType& Array, bool bConst)
	{
		const auto* Template = dyn_cast<asCNominalType>(Array.GetTemplateType());
		if (!Template) return {};
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry(); asSNominalTypeDescriptor Descriptor;
		if (Registry.ResolveNominalType(Template->GetDeclarationIdentity(), Descriptor) != asETypeIdentityStatus::Succeeded) return {};
		Descriptor.Name = bConst ? TEXT("TArrayConstIterator") : TEXT("TArrayIterator"); asSStableKey Declaration, BareKey, InstanceKey;
		if (Registry.InternNominalType(Descriptor, Declaration) != asETypeIdentityStatus::Succeeded) return {};
		asSStableTypeUseDescriptor Use; Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Declaration;
		if (Registry.InternTypeUse(Use, BareKey) != asETypeIdentityStatus::Succeeded) return {};
		for (const auto& Argument : Array.GetArguments()) { asSStableKey Key; if (Argument.GetStableIdentity(Registry, Key) != asETypeIdentityStatus::Succeeded) return {}; Use.Arguments.Add(Key); }
		if (Registry.InternTypeUse(Use, InstanceKey) != asETypeIdentityStatus::Succeeded) return {};
		TArray<asCQualType> Arguments; Arguments.Append(Array.GetArguments());
		auto* Generic = Context.GetGenericType(Context.GetNominalType(Declaration, BareKey), MoveTemp(Arguments), InstanceKey);
		asCQualType Result; asCQualType::TryCreate(Generic, asETypeQualifiers::None, Result); return Result;
	}

	asCObjectType* GetIteratorType(asCDefinitions& Definitions, asCObjectType& Array, bool bConst)
	{
		auto* Root = Array.GetTemplateDefinition()->GetDefinitions();
		auto* Template = CastToObjectType(Root->FindType(bConst ? "TArrayConstIterator" : "TArrayIterator"));
		if (!Template) return nullptr;
		const auto Arguments = MakeArrayView(Array.templateSubTypes.AddressOf(), int32(Array.templateSubTypes.GetLength()));
		TArray<asCDefinitions*> Pending{&Definitions}; TSet<asCDefinitions*> Visited;
		while (!Pending.IsEmpty())
		{
			auto* Set = Pending.Pop(EAllowShrinking::No); if (Visited.Contains(Set)) continue; Visited.Add(Set);
			if (auto* Existing = Set->FindTemplateInstance(Template, Arguments)) return Existing;
			Pending.Append(Set->GetDependencies());
		}
		auto Context = ConstCastSharedPtr<asCTypeContext>(Definitions.GetIdentityContext()); if (!Context) return nullptr;
		auto& Registry = Context->GetIdentityRegistry(); asSStableTypeUseDescriptor Use; Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Template->GetStableKey();
		asCASTContext Types{asCSourceManager(), Context.ToSharedRef()};
		for (const auto& Argument : Arguments) { asSStableKey Key; if (asCallAssessment::QualTypeFromHost(Types, Argument).GetStableIdentity(Registry, Key) != asETypeIdentityStatus::Succeeded) return nullptr; Use.Arguments.Add(Key); }
		asSStableKey Key; if (Registry.InternTypeUse(Use, Key) != asETypeIdentityStatus::Succeeded) return nullptr;
		asCObjectType* Result = nullptr;
		if (Root == &Definitions)
			return Definitions.CreateHostTemplateInstance(*Template, Key, Arguments, Result) == asEDefinitionResult::Succeeded ? Result : nullptr;
		bool bMutableArgument = false; for (const auto& Argument : Arguments) if (auto* Type = Argument.GetTypeInfo(); Type && !Type->GetDefinitions()->IsFrozen()) bMutableArgument = true;
		if (bMutableArgument)
			return Definitions.CreateTemplateInstance(*Template, Key, Arguments, Result) == asEDefinitionResult::Succeeded ? Result : nullptr;
		asCDefinitionGraphLease Graph;
		if (Root->MaterializeNativeTemplate(*Template, Key, Arguments, Graph, Definitions.GetIdentityContext()) != asEDefinitionResult::Succeeded || !Graph
			|| Definitions.AddDependency(Graph.Get()) != asEDefinitionResult::Succeeded
			|| Definitions.RetainNativeResource(MakeShared<asCDefinitionGraphLease, ESPMode::ThreadSafe>(Graph)) != asEDefinitionResult::Succeeded) return nullptr;
		return CastToObjectType(Graph->FindType(Key));
	}

bool DescribeNativeArrayInstance(asCASTContext& Context, const asCDefinitions&, const asCGenericType& Generic, TArray<asSExternalCallable>& Out)
{
	using namespace NativeArrayBinding;
	const auto* Template = dyn_cast<asCNominalType>(Generic.GetTemplateType());
	if (!Template || Generic.GetArguments().Num() != 1) return false;
	const auto Qualify = [](asCQualType Type, asETypeQualifiers Flags)
	{
		asCQualType Result; asCQualType::TryCreate(Type.GetType(), Type.GetQualifiers() | Flags, Result); return Result;
	};
	asCQualType Array, Void, Int, Int64, Bool;
	asCQualType::TryCreate(const_cast<asCGenericType*>(&Generic), asETypeQualifiers::None, Array);
	asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void), asETypeQualifiers::None, Void);
	asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Int32), asETypeQualifiers::None, Int);
	asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Int64), asETypeQualifiers::None, Int64);
	asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Bool), asETypeQualifiers::None, Bool);
	const auto Ref = asETypeQualifiers::Reference; const auto ConstRef = Ref | asETypeQualifiers::Const;
	const auto Element = Generic.GetArguments()[0];
	// A readonly handle slot still points to the original mutable object.
	const auto ConstIndexReturn = Element.IsHandle() ? Element : Qualify(Element, ConstRef);
	const auto AddDeclaration = [&](const char* Name, asEFunctionIdentityKind Kind, asCQualType Return,
		TArray<asCQualType> Parameters, TArray<FString> Names, TArray<asEParameterPassingMode> Modes, bool bConst = false, TArray<bool> Defaults = {})
	{
		asSExternalCallable Declaration;
		if (!DescribeNativeContainerFunction(Context, Template->GetDeclarationIdentity(), Generic.GetStableIdentity(), Name, Kind,
			Return, MoveTemp(Parameters), MoveTemp(Names), MoveTemp(Modes), bConst, Declaration)) return false;
		Declaration.ParameterHasDefault = MoveTemp(Defaults);
		Out.Add(MoveTemp(Declaration)); return true;
	};
	using Kind = asEFunctionIdentityKind; using Mode = asEParameterPassingMode;
	return AddDeclaration("TArray", Kind::Constructor, Void, {}, {}, {})
		&& AddDeclaration("TArray", Kind::Constructor, Void, {Qualify(Array, ConstRef)}, {TEXT("Other")}, {Mode::In})
		&& AddDeclaration("~TArray", Kind::Destructor, Void, {}, {}, {})
		&& AddDeclaration("opAssign", Kind::Method, Qualify(Array, Ref), {Qualify(Array, ConstRef)}, {TEXT("Other")}, {Mode::In})
		&& AddDeclaration("opEquals", Kind::Method, Bool, {Qualify(Array, ConstRef)}, {TEXT("Other")}, {Mode::In}, true)
		&& AddDeclaration("Add", Kind::Method, Void, {Qualify(Element, ConstRef)}, {TEXT("Value")}, {Mode::In})
		&& AddDeclaration("AddUnique", Kind::Method, Bool, {Qualify(Element, ConstRef)}, {TEXT("Value")}, {Mode::In})
		&& AddDeclaration("Remove", Kind::Method, Int, {Qualify(Element, ConstRef)}, {TEXT("Value")}, {Mode::In})
		&& AddDeclaration("RemoveSwap", Kind::Method, Int, {Qualify(Element, ConstRef)}, {TEXT("Value")}, {Mode::In})
		&& AddDeclaration("Append", Kind::Method, Void, {Qualify(Array, ConstRef)}, {TEXT("Other")}, {Mode::In})
		&& AddDeclaration("Copy", Kind::Method, Void, {Qualify(Array, ConstRef), Int, Int, Int}, {TEXT("SourceArray"), TEXT("SourceIndex"), TEXT("Count"), TEXT("TargetIndex")}, {Mode::In, Mode::Value, Mode::Value, Mode::Value}, false, {false, false, false, true})
		&& AddDeclaration("Insert", Kind::Method, Void, {Qualify(Element, ConstRef), Int}, {TEXT("Value"), TEXT("Index")}, {Mode::In, Mode::Value}, false, {false, true})
		&& AddDeclaration("RemoveAt", Kind::Method, Void, {Int}, {TEXT("Index")}, {Mode::Value})
		&& AddDeclaration("RemoveAtSwap", Kind::Method, Void, {Int}, {TEXT("Index")}, {Mode::Value})
		&& AddDeclaration("Swap", Kind::Method, Void, {Int, Int}, {TEXT("FirstIndexToSwap"), TEXT("SecondIndexToSwap")}, {Mode::Value, Mode::Value})
		&& AddDeclaration("Shuffle", Kind::Method, Void, {}, {}, {})
		&& AddDeclaration("Sort", Kind::Method, Void, {Bool}, {TEXT("bDescendingOrder")}, {Mode::Value}, false, {true})
		&& AddDeclaration("Reserve", Kind::Method, Void, {Int}, {TEXT("ReservedSize")}, {Mode::Value}, false, {true})
		&& AddDeclaration("Shrink", Kind::Method, Void, {}, {}, {})
		&& AddDeclaration("SetNum", Kind::Method, Void, {Int}, {TEXT("NewNum")}, {Mode::Value}, false, {true})
		&& AddDeclaration("SetNumZeroed", Kind::Method, Void, {Int}, {TEXT("NewNum")}, {Mode::Value}, false, {true})
		&& AddDeclaration("Reset", Kind::Method, Void, {Int}, {TEXT("ReservedSize")}, {Mode::Value}, false, {true})
		&& AddDeclaration("Empty", Kind::Method, Void, {Int}, {TEXT("ReservedSize")}, {Mode::Value}, false, {true})
		&& AddDeclaration("Iterator", Kind::Method, DescribeIteratorType(Context, Generic, false), {}, {}, {})
		&& AddDeclaration("Iterator", Kind::Method, DescribeIteratorType(Context, Generic, true), {}, {}, {}, true)
		&& AddDeclaration("MoveAssignFrom", Kind::Method, Void, {Qualify(Array, Ref)}, {TEXT("OtherArray")}, {Mode::InOut})
		&& AddDeclaration("RemoveSingle", Kind::Method, Int, {Qualify(Element, ConstRef)}, {TEXT("Value")}, {Mode::In})
		&& AddDeclaration("RemoveSingleSwap", Kind::Method, Int, {Qualify(Element, ConstRef)}, {TEXT("Value")}, {Mode::In})
		&& AddDeclaration("IsEmpty", Kind::Method, Bool, {}, {}, {}, true)
		&& AddDeclaration("Last", Kind::Method, Qualify(Element, Ref), {Int}, {TEXT("IndexFromEnd")}, {Mode::Value}, false, {true})
		&& AddDeclaration("Last", Kind::Method, ConstIndexReturn, {Int}, {TEXT("IndexFromEnd")}, {Mode::Value}, true, {true})
		&& AddDeclaration("Num", Kind::Method, Int, {}, {}, {}, true)
		&& AddDeclaration("Max", Kind::Method, Int, {}, {}, {}, true)
		&& AddDeclaration("GetSlack", Kind::Method, Int, {}, {}, {}, true)
		&& AddDeclaration("GetAllocatedSize", Kind::Method, Int64, {}, {}, {}, true)
		&& AddDeclaration("IsValidIndex", Kind::Method, Bool, {Int}, {TEXT("Index")}, {Mode::Value}, true)
		&& AddDeclaration("FindIndex", Kind::Method, Int, {Qualify(Element, ConstRef)}, {TEXT("Value")}, {Mode::In}, true)
		&& AddDeclaration("Contains", Kind::Method, Bool, {Qualify(Element, ConstRef)}, {TEXT("Value")}, {Mode::In}, true)
		&& AddDeclaration("opIndex", Kind::Method, Qualify(Element, Ref), {Int}, {TEXT("Index")}, {Mode::Value})
		&& AddDeclaration("opIndex", Kind::Method, ConstIndexReturn, {Int}, {TEXT("Index")}, {Mode::Value}, true);
}

bool BindNativeArrayInstance(asCDefinitions& Definitions, asCObjectType& Instance)
{
	using namespace NativeArrayBinding;
	if (Instance.templateSubTypes.GetLength() != 1 || !Instance.GetTemplateDefinition()) return false;
	auto Operations = MakeShared<FNativeArrayOperations, ESPMode::ThreadSafe>();
	Operations->Element = Instance.templateSubTypes[0];
	Operations->Object = CastToObjectType(Operations->Element.GetTypeInfo());
	Operations->bHandle = Operations->Element.IsObjectHandle() || (Operations->Object && (Operations->Object->flags & asOBJ_REF));
	if (Operations->Object && Operations->bHandle && Operations->Object->GetNativeReferenceStorage().Size)
		Operations->NativeReference = &Operations->Object->GetNativeReferenceStorage();
	asUINT NativeSize = 0, NativeAlignment = 0;
	if (Operations->NativeReference)
	{
		Operations->Size = Operations->NativeReference->Size;
		Operations->Alignment = Operations->NativeReference->Alignment;
	}
	else if (Operations->Object && !Operations->bHandle && Operations->Object->GetDefinitions()->TryGetNativeLayout(*Operations->Object, NativeSize, NativeAlignment))
	{
		Operations->Size = static_cast<int32>(NativeSize);
		Operations->Alignment = NativeAlignment;
	}
	else
	{
		Operations->Size = Operations->bHandle ? sizeof(void*) : Operations->Element.GetSizeInMemoryBytes();
		Operations->Alignment = Operations->bHandle ? alignof(void*) : Operations->Object ? Operations->Object->alignment : FMath::Min(Operations->Size, 8);
	}
	if (Operations->Size <= 0 || Operations->Element.IsReference() || Operations->Element.IsReadOnly()
		|| (Operations->Element.GetTypeInfo() && !Operations->Object && !Operations->Element.IsEnumType())
		|| (Operations->Object && !Operations->bHandle && !(Operations->Object->flags & asOBJ_POD) && !Operations->Constructor(1))) return false;
	if (Operations->Object && !Operations->bHandle)
	{
		for (asUINT Index = 0; Index < Operations->Object->metadataMethods.GetLength(); ++Index)
		{
			asCScriptFunction* Method = Operations->Object->metadataMethods[Index];
			if (Method && Method->IsReadOnly() && Method->name == "opEquals" && Method->GetParamCount() == 1
				&& Method->parameterTypes[0].GetTypeInfo() == Operations->Object && Method->returnType.GetTokenType() == ttBool)
			{ Operations->EqualsFunction = Method; break; }
		}
	}
	if (Definitions.RetainNativeResource(Operations) != asEDefinitionResult::Succeeded) return false;
	asCDataType Array = asCDataType::CreateType(&Instance, false);
	asCDataType ArrayReference = Array; ArrayReference.MakeReference(true);
	asSDefinitionParameter Other; Other.Name = "Other"; Other.Type = ArrayReference; Other.Type.MakeReadOnly(true); Other.Flags = asTM_INREF;
	asSDefinitionParameter Value; Value.Name = "Value"; Value.Type = Operations->Element; Value.Type.MakeReadOnly(true); Value.Type.MakeReference(true); Value.Flags = asTM_INREF;
	asSDefinitionParameter Offset; Offset.Name = "Index"; Offset.Type = Definitions.Primitive(ttInt);
	asSDefinitionParameter FromEnd = Offset; FromEnd.Name = "IndexFromEnd"; FromEnd.DefaultArgument = "0";
	asSDefinitionParameter MoveSource = Other; MoveSource.Name = "OtherArray"; MoveSource.Type.MakeReadOnly(false); MoveSource.Flags = asTM_INOUTREF;
	asSDefinitionParameter FirstSwap = Offset; FirstSwap.Name = "FirstIndexToSwap";
	asSDefinitionParameter SecondSwap = Offset; SecondSwap.Name = "SecondIndexToSwap";
	const asSDefinitionParameter SwapParameters[] = {FirstSwap, SecondSwap};
	asSDefinitionParameter NewNum; NewNum.Name = "NewNum"; NewNum.Type = Definitions.Primitive(ttInt); NewNum.DefaultArgument = "0";
	asSDefinitionParameter SourceIndexParam = Offset; SourceIndexParam.Name = "SourceIndex";
	asSDefinitionParameter CountParam = Offset; CountParam.Name = "Count";
	asSDefinitionParameter TargetIndexParam = Offset; TargetIndexParam.Name = "TargetIndex"; TargetIndexParam.DefaultArgument = "0";
	const asSDefinitionParameter CopyParameters[] = {Other, SourceIndexParam, CountParam, TargetIndexParam};
	asSDefinitionParameter InsertionOffset = Offset; InsertionOffset.DefaultArgument = "0";
	const asSDefinitionParameter InsertionParameters[] = {Value, InsertionOffset};
	asSDefinitionParameter Descending; Descending.Name = "bDescendingOrder"; Descending.Type = Definitions.Primitive(ttBool); Descending.DefaultArgument = "false";
	asSDefinitionParameter Reserved; Reserved.Name = "ReservedSize"; Reserved.Type = Definitions.Primitive(ttInt); Reserved.DefaultArgument = "0";
	asCDataType ElementReference = Operations->Element; ElementReference.MakeReference(true);
	asCDataType ConstElementReference = ElementReference; ConstElementReference.MakeReadOnly(true);
	const asCDataType ConstIndexReturn = Operations->Element.IsObjectHandle() ? Operations->Element : ConstElementReference;
	using EKind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind;
	const asCDataType Void = Definitions.Primitive(ttVoid);
	asCObjectType* MutableIterator = GetIteratorType(Definitions, Instance, false);
	asCObjectType* ConstIterator = GetIteratorType(Definitions, Instance, true);
	if (!MutableIterator || !ConstIterator) return false;
	const bool ManagedReferences = Operations->Object && ((Operations->bHandle && !(Operations->Object->flags & asOBJ_NOCOUNT))
		|| (Operations->Object->flags & asOBJ_GC));
	if (ManagedReferences)
	{
		Instance.flags |= asOBJ_GC;
		if (!BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "__gcEnumReferences", EKind::Behaviour, Void, {}, false, &EnumReferences, asBEHAVE_ENUMREFS)
			|| !BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "__gcReleaseReferences", EKind::Behaviour, Void, {}, false, &ReleaseReferences, asBEHAVE_RELEASEREFS)) return false;
	}
	return BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), Instance.GetName(), EKind::Constructor, Void, {}, false, &Construct, asBEHAVE_CONSTRUCT)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), Instance.GetName(), EKind::Constructor, Void, MakeArrayView(&Other, 1), false, &CopyConstruct, asBEHAVE_CONSTRUCT)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "~TArray", EKind::Destructor, Void, {}, false, &Destruct, asBEHAVE_DESTRUCT)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "opAssign", EKind::Method, ArrayReference, MakeArrayView(&Other, 1), false, &Assign)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "opEquals", EKind::Method, Definitions.Primitive(ttBool), MakeArrayView(&Other, 1), true, &OpEquals)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Add", EKind::Method, Void, MakeArrayView(&Value, 1), false, &Add)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "AddUnique", EKind::Method, Definitions.Primitive(ttBool), MakeArrayView(&Value, 1), false, &AddUnique)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Remove", EKind::Method, Definitions.Primitive(ttInt), MakeArrayView(&Value, 1), false, &Remove)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "RemoveSwap", EKind::Method, Definitions.Primitive(ttInt), MakeArrayView(&Value, 1), false, &RemoveSwap)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Append", EKind::Method, Void, MakeArrayView(&Other, 1), false, &Append)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Copy", EKind::Method, Void, MakeArrayView(CopyParameters), false, &CopyRange)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Insert", EKind::Method, Void, MakeArrayView(InsertionParameters), false, &Insert)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "RemoveAt", EKind::Method, Void, MakeArrayView(&Offset, 1), false, &RemoveAt)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "RemoveAtSwap", EKind::Method, Void, MakeArrayView(&Offset, 1), false, &RemoveAtSwap)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Swap", EKind::Method, Void, MakeArrayView(SwapParameters), false, &SwapElements)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Shuffle", EKind::Method, Void, {}, false, &Shuffle)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Sort", EKind::Method, Void, MakeArrayView(&Descending, 1), false, &Sort)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Reserve", EKind::Method, Void, MakeArrayView(&Reserved, 1), false, &Reserve)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Shrink", EKind::Method, Void, {}, false, &Shrink)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "SetNum", EKind::Method, Void, MakeArrayView(&NewNum, 1), false, &SetNum)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "SetNumZeroed", EKind::Method, Void, MakeArrayView(&NewNum, 1), false, &SetNumZeroed)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Reset", EKind::Method, Void, MakeArrayView(&Reserved, 1), false, &Reset)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Empty", EKind::Method, Void, MakeArrayView(&Reserved, 1), false, &Empty)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Iterator", EKind::Method, asCDataType::CreateType(MutableIterator, false), {}, false, &CreateIterator)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Iterator", EKind::Method, asCDataType::CreateType(ConstIterator, false), {}, true, &CreateIterator)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "MoveAssignFrom", EKind::Method, Void, MakeArrayView(&MoveSource, 1), false, &MoveAssignFrom)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "RemoveSingle", EKind::Method, Definitions.Primitive(ttInt), MakeArrayView(&Value, 1), false, &RemoveSingle)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "RemoveSingleSwap", EKind::Method, Definitions.Primitive(ttInt), MakeArrayView(&Value, 1), false, &RemoveSingleSwap)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "IsEmpty", EKind::Method, Definitions.Primitive(ttBool), {}, true, &IsEmpty)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Last", EKind::Method, ElementReference, MakeArrayView(&FromEnd, 1), false, &Last)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Last", EKind::Method, ConstIndexReturn, MakeArrayView(&FromEnd, 1), true, Operations->Element.IsObjectHandle() ? &LastHandleValue : &Last)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Num", EKind::Method, Definitions.Primitive(ttInt), {}, true, &Num)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Max", EKind::Method, Definitions.Primitive(ttInt), {}, true, &Max)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "GetSlack", EKind::Method, Definitions.Primitive(ttInt), {}, true, &GetSlack)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "GetAllocatedSize", EKind::Method, Definitions.Primitive(ttInt64), {}, true, &GetAllocatedSize)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "IsValidIndex", EKind::Method, Definitions.Primitive(ttBool), MakeArrayView(&Offset, 1), true, &IsValidIndex)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "FindIndex", EKind::Method, Definitions.Primitive(ttInt), MakeArrayView(&Value, 1), true, &FindIndex)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "Contains", EKind::Method, Definitions.Primitive(ttBool), MakeArrayView(&Value, 1), true, &Contains)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "opIndex", EKind::Method, ElementReference, MakeArrayView(&Offset, 1), false, &Index)
		&& BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), "opIndex", EKind::Method, ConstIndexReturn, MakeArrayView(&Offset, 1), true,
			Operations->Element.IsObjectHandle() ? &IndexHandleValue : &Index);
}

bool DescribeNativeArrayIteratorInstance(asCASTContext& Context, const asCDefinitions&, const asCGenericType& Generic, TArray<asSExternalCallable>& Out)
{
	const auto* Template = dyn_cast<asCNominalType>(Generic.GetTemplateType()); if (!Template || Generic.GetArguments().Num() != 1) return false;
	auto& Registry = Context.GetTypeContext()->GetIdentityRegistry(); asSNominalTypeDescriptor Descriptor;
	if (Registry.ResolveNominalType(Template->GetDeclarationIdentity(), Descriptor) != asETypeIdentityStatus::Succeeded) return false;
	const auto Qualify = [](asCQualType Type, asETypeQualifiers Flags) { asCQualType Result; asCQualType::TryCreate(Type.GetType(), Type.GetQualifiers() | Flags, Result); return Result; };
	asCQualType Iterator, Void; asCQualType::TryCreate(const_cast<asCGenericType*>(&Generic), asETypeQualifiers::None, Iterator);
	asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void), asETypeQualifiers::None, Void);
	const auto Ref = asETypeQualifiers::Reference, ConstRef = Ref | asETypeQualifiers::Const;
	const auto Add = [&](const FString& Name, asEFunctionIdentityKind Kind, asCQualType Return, TArray<asCQualType> Parameters, TArray<FString> Names, TArray<asEParameterPassingMode> Modes)
	{ asSExternalCallable Value; if (!DescribeNativeContainerFunction(Context, Template->GetDeclarationIdentity(), Generic.GetStableIdentity(), TCHAR_TO_UTF8(*Name), Kind, Return, MoveTemp(Parameters), MoveTemp(Names), MoveTemp(Modes), false, Value)) return false; Out.Add(MoveTemp(Value)); return true; };
	using Kind = asEFunctionIdentityKind; using Mode = asEParameterPassingMode;
	return Add(Descriptor.Name, Kind::Constructor, Void, {}, {}, {})
		&& Add(Descriptor.Name, Kind::Constructor, Void, {Qualify(Iterator, ConstRef)}, {TEXT("Other")}, {Mode::In})
		&& Add(TEXT("~") + Descriptor.Name, Kind::Destructor, Void, {}, {}, {})
		&& Add(TEXT("opAssign"), Kind::Method, Qualify(Iterator, Ref), {Qualify(Iterator, ConstRef)}, {TEXT("Other")}, {Mode::In})
		&& Add(TEXT("Proceed"), Kind::Method, Qualify(Generic.GetArguments()[0], Descriptor.Name == TEXT("TArrayConstIterator") ? ConstRef : Ref), {}, {}, {});
}

bool BindNativeArrayIteratorInstance(asCDefinitions& Definitions, asCObjectType& Instance)
{
	using namespace NativeArrayBinding;
	if (!Instance.GetTemplateDefinition() || Instance.templateSubTypes.GetLength() != 1) return false;
	bool bHasCanProceed = false;
	for (asUINT Index = 0; Index < Instance.properties.GetLength(); ++Index) if (Instance.properties[Index]->name == "CanProceed") bHasCanProceed = true;
	if (!bHasCanProceed)
	{
		asSNativePropertyAddress Address; Address.Mode = asENativeAddressMode::Direct; Address.Offset = STRUCT_OFFSET(FArrayIterator, bCanProceed);
		asCObjectProperty* Property = nullptr;
		if (Definitions.DefineNativeProperty(Instance, "CanProceed", Definitions.Primitive(ttBool), Address, Property) != asEDefinitionResult::Succeeded) return false;
	}
	asCDataType Iterator = asCDataType::CreateType(&Instance, false), Reference = Iterator; Reference.MakeReference(true);
	asSDefinitionParameter Other; Other.Name = "Other"; Other.Type = Reference; Other.Type.MakeReadOnly(true); Other.Flags = asTM_INREF;
	asCDataType Element = Instance.templateSubTypes[0]; Element.MakeReference(true);
	const bool bConst = Instance.name == "TArrayConstIterator"; if (bConst) Element.MakeReadOnly(true);
	using Kind = asEFunctionIdentityKind; const auto Void = Definitions.Primitive(ttVoid);
	return BindNativeContainerFunction(Definitions, Instance, nullptr, Instance.GetName(), Kind::Constructor, Void, {}, false, &ConstructIterator, asBEHAVE_CONSTRUCT)
		&& BindNativeContainerFunction(Definitions, Instance, nullptr, Instance.GetName(), Kind::Constructor, Void, MakeArrayView(&Other, 1), false, &CopyIterator, asBEHAVE_CONSTRUCT)
		&& BindNativeContainerFunction(Definitions, Instance, nullptr, bConst ? "~TArrayConstIterator" : "~TArrayIterator", Kind::Destructor, Void, {}, false, &DestroyIterator, asBEHAVE_DESTRUCT)
		&& BindNativeContainerFunction(Definitions, Instance, nullptr, "opAssign", Kind::Method, Reference, MakeArrayView(&Other, 1), false, &AssignIterator)
		&& BindNativeContainerFunction(Definitions, Instance, nullptr, "Proceed", Kind::Method, Element, {}, false, &ProceedIterator);
}
}
