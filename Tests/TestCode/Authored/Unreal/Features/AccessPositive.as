/**
 * @summary Migrated Features AccessPositive scenarios (10 cases).
 * @topic Unreal, Features, GameTest
 */

/**
 * @begin loop-var-last-value
 * @summary Loop variables are isolated per for-loop. The first loop's last value is 4; a second empty loop does not reuse that counter; a zero-iteration loop leaves its marker unchanged.
 */
namespace AccessTest
{
	// Two for-loops each declaring their own I.
	void Test()
	{
		for (int I = 0; I < 5; ++I)
		{
			int X = I;
		}
		for (int I = 0; I < 3; ++I)
		{
		}
	}

	// Observe the last value taken by the loop-scoped counter.
	UFUNCTION()
	int LoopVarLastValue()
	{
		int Last = -1;
		for (int I = 0; I < 5; ++I)
		{
			int X = I;
			Last = X;
		}
		return Last;
	}

	// Observe that an empty second loop leaves an outer counter untouched.
	UFUNCTION()
	int EmptySecondLoopDefault()
	{
		int Count = 0;
		for (int I = 0; I < 3; ++I)
		{
		}
		return Count;
	}

	// Observe that a zero-iteration loop never writes the marker.
	UFUNCTION()
	int ZeroIterationBoundary()
	{
		int Marker = 7;
		for (int I = 0; I < 0; ++I)
		{
			Marker = 0;
		}
		return Marker;
	}
}
/** @end */

/**
 * @begin outer-unchanged-after-inner-shadow
 * @summary Nested scope name shadowing: an inner local of the same name does not overwrite the outer after the block ends. An empty inner block is a no-op and leaves the outer value untouched.
 */
namespace AccessTest
{
	// An inner local shadows the outer name for the duration of the block.
	void Test()
	{
		int X = 1;
		{
			int X = 2;
		}
	}

	// Observe that the inner shadow does not overwrite the outer after the block.
	UFUNCTION()
	int OuterUnchangedAfterInnerShadow()
	{
		int X = 1;
		{
			int X = 2;
			if (X != 2)
			{
				return 0;
			}
		}
		return X;
	}

	// Observe that an empty inner block leaves the outer value untouched.
	UFUNCTION()
	int EmptyInnerScopeDefault()
	{
		int X = 7;
		{
		}
		return X;
	}
}
/** @end */

/**
 * @begin separate-blocks-independent
 * @summary The same name may be declared in separate sibling blocks. The first block's X and the second block's X do not collide, and an outer local stays at its default. Empty sibling blocks leave that outer default unchanged.
 */
namespace AccessTest
{
	// Two sibling blocks each declaring their own X.
	void Test()
	{
		{
			int X = 1;
		}
		{
			int X = 2;
		}
	}

	// Observe that sibling blocks keep independent locals of the same name.
	UFUNCTION()
	int SeparateBlocksIndependent()
	{
		int Outer = 0;
		{
			int X = 1;
			if (X != 1)
			{
				return -1;
			}
		}
		{
			int X = 2;
			if (X != 2)
			{
				return -2;
			}
		}
		return Outer;
	}

	// Observe that empty sibling blocks leave the outer value untouched.
	UFUNCTION()
	int EmptySiblingBlocksDefault()
	{
		int X = 9;
		{
		}
		{
		}
		return X;
	}
}
/** @end */

/**
 * @begin derived-protected-write
 * @summary A derived class may write a protected base field. BaseVal starts at 10; UseBase sets it to 20 from ADerivedActor. Two derived instances stay independent after one of them calls UseBase.
 * @topic Deferred
 */
class ABaseActor : AActor
{
	protected int BaseVal = 10;
}

class ADerivedActor : ABaseActor
{
	// Write the protected base field from the derived type.
	void UseBase()
	{
		BaseVal = 20;
	}
}

class ADerivedActorReader : ADerivedActor
{
	// Read the protected base field from a further derived type.
	int ReadBase()
	{
		return BaseVal;
	}

	// Observe that an untouched derived instance holds the protected default of 10.
	UFUNCTION()
	int EmptyDefault()
	{
		return ReadBase();
	}

	// Observe that UseBase writes the protected field to 20.
	UFUNCTION()
	int UseBaseWrites20()
	{
		UseBase();
		return ReadBase();
	}

	// Observe that driving one instance leaves another instance at the default.
	UFUNCTION()
	bool CopyIndependence(ADerivedActorReader Second)
	{
		if (Second is null)
		{
			throw("DerivedProtectedWrite setup: required Second is null");
		}
		Second.UseBase();
		if (ReadBase() != 10)
		{
			return false;
		}
		return Second.ReadBase() == 20;
	}
}
/** @end */

/**
 * @begin mixed-access-levels
 * @summary Mixed public, private, and protected members in one class. PubA starts at 0; PubMethod assigns PrivB from ProtC without changing PubA. Two instances stay independent after one of them is written.
 * @topic Deferred
 */
class AActorMixedLevels : AActor
{
	int PubA = 0;
	private int PrivB = 1;
	protected int ProtC = 2;

	// Assign the private field from the protected field without touching PubA.
	void PubMethod()
	{
		PrivB = ProtC;
	}

	// Observe that an untouched instance holds the public default of 0.
	UFUNCTION()
	int EmptyDefault()
	{
		return PubA;
	}

	// Observe that PubMethod leaves the public field unchanged.
	UFUNCTION()
	int PubMethodLeavesPublic()
	{
		PubMethod();
		return PubA;
	}

	// Observe that writing one instance leaves another instance at the default.
	UFUNCTION()
	bool CopyIndependence(AActorMixedLevels Second)
	{
		if (Second is null)
		{
			throw("MixedAccessLevels setup: required Second is null");
		}
		Second.PubA = 5;
		Second.PubMethod();
		if (PubA != 0)
		{
			return false;
		}
		return Second.PubA == 5;
	}
}
/** @end */

/**
 * @begin private-declarations-compile
 * @summary Private member and method declarations compile. SecretVal and SecretFunc stay private and are not called from outside. Construction succeeds, and two instances stay independent objects.
 * @topic Deferred
 */
class AActorPrivDecl : AActor
{
	private int SecretVal = 42;

	/*
	 * A private method that writes the private field. It is never called from
	 * outside; declaring it is the point.
	 */
	private void SecretFunc()
	{
		SecretVal = 10;
	}

	// Observe that a constructed instance is a live object.
	UFUNCTION()
	bool EmptyConstruct()
	{
		return this != nullptr;
	}

	// Observe that this instance and another instance are distinct objects.
	UFUNCTION()
	bool CopyIndependence(AActorPrivDecl Second)
	{
		if (Second is null)
		{
			throw("PrivateDeclarationsCompile setup: required Second is null");
		}
		return this != Second;
	}
}
/** @end */

/**
 * @begin private-u-property
 * @summary A UPROPERTY may be declared private. Health stays private at 100; construction succeeds without exposing Health. Two instances stay independent objects.
 * @topic Deferred
 */
class AActorUPropPriv : AActor
{
	UPROPERTY()
	private int Health = 100;

	// Observe that a constructed instance is a live object.
	UFUNCTION()
	bool EmptyConstruct()
	{
		return this != nullptr;
	}

	// Observe that this instance and another instance are distinct objects.
	UFUNCTION()
	bool CopyIndependence(AActorUPropPriv Second)
	{
		if (Second is null)
		{
			throw("PrivateUProperty setup: required Second is null");
		}
		return this != Second;
	}
}
/** @end */

/**
 * @begin protected-declarations-compile
 * @summary Protected member and method declarations compile. A derived type may read ProtectedVal, call ProtectedFunc, and write the field. Two derived instances stay independent after one of them is written.
 * @topic Deferred
 */
class AActorProtDecl : AActor
{
	protected int ProtectedVal = 0;

	// An empty protected method that a derived type may call.
	protected void ProtectedFunc()
	{
	}
}

class AActorProtDeclDerived : AActorProtDecl
{
	// Read the protected field from the derived type.
	int ReadProtected()
	{
		return ProtectedVal;
	}

	// Call the protected method from the derived type.
	void CallProtected()
	{
		ProtectedFunc();
	}

	// Write the protected field from the derived type.
	void WriteProtected(int Val)
	{
		ProtectedVal = Val;
	}

	// Observe that an untouched derived instance holds the protected default of 0.
	UFUNCTION()
	int ProtectedDefaultZero()
	{
		return ReadProtected();
	}

	// Observe that calling the protected method leaves the default unchanged.
	UFUNCTION()
	int ProtectedFuncLeavesDefault()
	{
		CallProtected();
		return ReadProtected();
	}

	// Observe that writing one derived instance leaves another at the default.
	UFUNCTION()
	bool CopyIndependence(AActorProtDeclDerived Second)
	{
		if (Second is null)
		{
			throw("ProtectedDeclarationsCompile setup: required Second is null");
		}
		Second.WriteProtected(4);
		if (ReadProtected() != 0)
		{
			return false;
		}
		return Second.ReadProtected() == 4;
	}
}
/** @end */

/**
 * @begin public-default-members
 * @summary Public members are the default on a script actor. PublicVar starts at 0 and PublicFunc is callable without changing that default. Two instances stay independent after one of them is written.
 * @topic Deferred
 */
class AActorPubDefault : AActor
{
	int PublicVar = 0;

	// An empty public method whose only job is to complete.
	void PublicFunc()
	{
	}

	// Observe that an untouched instance holds the public default of 0.
	UFUNCTION()
	int PublicDefaultZero()
	{
		return PublicVar;
	}

	// Observe that calling the public method leaves the default unchanged.
	UFUNCTION()
	int PublicFuncLeavesDefault()
	{
		PublicFunc();
		return PublicVar;
	}

	// Observe that writing one instance leaves another instance at the default.
	UFUNCTION()
	bool CopyIndependence(AActorPubDefault Second)
	{
		if (Second is null)
		{
			throw("PublicDefaultMembers setup: required Second is null");
		}
		Second.PublicVar = 9;
		if (PublicVar != 0)
		{
			return false;
		}
		return Second.PublicVar == 9;
	}
}
/** @end */

/**
 * @begin self-private-read-write
 * @summary A class may read and write its own private field through public accessors. GetX starts at 0; SetX stores the given value, including a negative boundary. Two instances stay independent after one of them is written.
 * @topic Deferred
 */
class AActorSelfPriv : AActor
{
	private int X = 0;

	// Write the private field from inside the declaring class.
	void SetX(int Val)
	{
		X = Val;
	}

	// Read the private field from inside the declaring class.
	int GetX()
	{
		return X;
	}

	// Observe that an untouched instance holds the private default of 0.
	UFUNCTION()
	int EmptyDefault()
	{
		return GetX();
	}

	// Observe that SetX stores a negative value.
	UFUNCTION()
	int NegativeBoundary()
	{
		SetX(-1);
		return GetX();
	}

	// Observe that writing one instance leaves another instance at the default.
	UFUNCTION()
	bool CopyIndependence(AActorSelfPriv Second)
	{
		if (Second is null)
		{
			throw("SelfPrivateReadWrite setup: required Second is null");
		}
		Second.SetX(8);
		if (GetX() != 0)
		{
			return false;
		}
		return Second.GetX() == 8;
	}
}
/** @end */
