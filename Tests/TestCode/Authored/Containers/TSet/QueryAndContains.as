/**
 * @summary Pure value TSet Contains, Num, IsEmpty, and equality tests.
 * @topic Containers, TSet, GameHost, Positive, JIT, QueryAndContains, IsolatedEngine
 */

/**
 * @begin ContainsReportsMembership
 * @summary Contains returns true for present members across pure value types.
 */
bool ContainsReportsMembership()
{
	TSet<int32> Values;
	Values.Add(1);
	Values.Add(2);
	return Values.Contains(2);
}

bool ContainsReportsMembershipBool()
{
	TSet<bool> Values;
	Values.Add(true);
	Values.Add(false);
	return Values.Contains(false);
}

bool ContainsReportsMembershipFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	Values.Add(FName("Green"));
	return Values.Contains(FName("Green"));
}

bool ContainsReportsMembershipFString()
{
	TSet<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	return Values.Contains("beta");
}

bool ContainsReportsMembershipFVector()
{
	TSet<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	return Values.Contains(FVector(0.0f, 1.0f, 0.0f));
}

void FillByContainsReportsMembership(TSet<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
}

void FillByContainsReportsMembershipBool(TSet<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
}

void FillByContainsReportsMembershipFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Add(FName("Green"));
}

void FillByContainsReportsMembershipFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
}

void FillByContainsReportsMembershipFVector(TSet<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
}

void MutateContainsReportsMembership(TSet<int32>& Values)
{
	Values.Add(2);
}

void MutateContainsReportsMembershipBool(TSet<bool>& Values)
{
	Values.Add(false);
}

void MutateContainsReportsMembershipFName(TSet<FName>& Values)
{
	Values.Add(FName("Green"));
}

void MutateContainsReportsMembershipFString(TSet<FString>& Values)
{
	Values.Add("beta");
}

void MutateContainsReportsMembershipFVector(TSet<FVector>& Values)
{
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
}

bool ReadContainsReportsMembership(const TSet<int32>& Values)
{
	return Values.Contains(2);
}

bool ReadContainsReportsMembershipBool(const TSet<bool>& Values)
{
	return Values.Contains(false);
}

bool ReadContainsReportsMembershipFName(const TSet<FName>& Values)
{
	return Values.Contains(FName("Green"));
}

bool ReadContainsReportsMembershipFString(const TSet<FString>& Values)
{
	return Values.Contains("beta");
}

bool ReadContainsReportsMembershipFVector(const TSet<FVector>& Values)
{
	return Values.Contains(FVector(0.0f, 1.0f, 0.0f));
}

bool Verify_ContainsReportsMembership()
{
	if (!ContainsReportsMembership()) return false;
	if (!ContainsReportsMembershipBool()) return false;
	if (!ContainsReportsMembershipFName()) return false;
	if (!ContainsReportsMembershipFString()) return false;
	if (!ContainsReportsMembershipFVector()) return false;
	TSet<int32> Set_ContainsReportsMembership;
	FillByContainsReportsMembership(Set_ContainsReportsMembership);
	if (!ReadContainsReportsMembership(Set_ContainsReportsMembership)) return false;
	MutateContainsReportsMembership(Set_ContainsReportsMembership);
	TSet<bool> Set_ContainsReportsMembershipBool;
	FillByContainsReportsMembershipBool(Set_ContainsReportsMembershipBool);
	if (!ReadContainsReportsMembershipBool(Set_ContainsReportsMembershipBool)) return false;
	MutateContainsReportsMembershipBool(Set_ContainsReportsMembershipBool);
	TSet<FName> Set_ContainsReportsMembershipFName;
	FillByContainsReportsMembershipFName(Set_ContainsReportsMembershipFName);
	if (!ReadContainsReportsMembershipFName(Set_ContainsReportsMembershipFName)) return false;
	MutateContainsReportsMembershipFName(Set_ContainsReportsMembershipFName);
	TSet<FString> Set_ContainsReportsMembershipFString;
	FillByContainsReportsMembershipFString(Set_ContainsReportsMembershipFString);
	if (!ReadContainsReportsMembershipFString(Set_ContainsReportsMembershipFString)) return false;
	MutateContainsReportsMembershipFString(Set_ContainsReportsMembershipFString);
	TSet<FVector> Set_ContainsReportsMembershipFVector;
	FillByContainsReportsMembershipFVector(Set_ContainsReportsMembershipFVector);
	if (!ReadContainsReportsMembershipFVector(Set_ContainsReportsMembershipFVector)) return false;
	MutateContainsReportsMembershipFVector(Set_ContainsReportsMembershipFVector);
	return true;
}
/** @end */

/**
 * @begin ContainsMissing
 * @summary Contains returns false for absent members across pure value types.
 */
bool ContainsMissing()
{
	TSet<int> Values;
	Values.Add(10);
	return !Values.Contains(99) && Values.Contains(10);
}

bool ContainsMissingBool()
{
	TSet<bool> Values;
	Values.Add(true);
	return !Values.Contains(false) && Values.Contains(true);
}

bool ContainsMissingFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	return !Values.Contains(FName("Missing")) && Values.Contains(FName("Red"));
}

bool ContainsMissingFString()
{
	TSet<FString> Values;
	Values.Add("alpha");
	return !Values.Contains("missing") && Values.Contains("alpha");
}

bool ContainsMissingFVector()
{
	TSet<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	return !Values.Contains(FVector(9.0f, 9.0f, 9.0f)) && Values.Contains(FVector(1.0f, 0.0f, 0.0f));
}

void FillByContainsMissing(TSet<int32>& Result)
{
	Result.Add(10);
}

void FillByContainsMissingBool(TSet<bool>& Result)
{
	Result.Add(true);
}

void FillByContainsMissingFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
}

void FillByContainsMissingFString(TSet<FString>& Result)
{
	Result.Add("alpha");
}

void FillByContainsMissingFVector(TSet<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
}

void MutateContainsMissing(TSet<int32>& Values)
{
	Values.Add(10);
}

void MutateContainsMissingBool(TSet<bool>& Values)
{
	Values.Add(true);
}

void MutateContainsMissingFName(TSet<FName>& Values)
{
	Values.Add(FName("Red"));
}

void MutateContainsMissingFString(TSet<FString>& Values)
{
	Values.Add("alpha");
}

void MutateContainsMissingFVector(TSet<FVector>& Values)
{
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
}

bool ReadContainsMissing(const TSet<int32>& Values)
{
	return !Values.Contains(99) && Values.Contains(10);
}

bool ReadContainsMissingBool(const TSet<bool>& Values)
{
	return !Values.Contains(false) && Values.Contains(true);
}

bool ReadContainsMissingFName(const TSet<FName>& Values)
{
	return !Values.Contains(FName("Missing")) && Values.Contains(FName("Red"));
}

bool ReadContainsMissingFString(const TSet<FString>& Values)
{
	return !Values.Contains("missing") && Values.Contains("alpha");
}

bool ReadContainsMissingFVector(const TSet<FVector>& Values)
{
	return !Values.Contains(FVector(9.0f, 9.0f, 9.0f)) && Values.Contains(FVector(1.0f, 0.0f, 0.0f));
}

bool Verify_ContainsMissing()
{
	if (!ContainsMissing()) return false;
	if (!ContainsMissingBool()) return false;
	if (!ContainsMissingFName()) return false;
	if (!ContainsMissingFString()) return false;
	if (!ContainsMissingFVector()) return false;
	TSet<int32> Set_ContainsMissing;
	FillByContainsMissing(Set_ContainsMissing);
	if (!ReadContainsMissing(Set_ContainsMissing)) return false;
	MutateContainsMissing(Set_ContainsMissing);
	TSet<bool> Set_ContainsMissingBool;
	FillByContainsMissingBool(Set_ContainsMissingBool);
	if (!ReadContainsMissingBool(Set_ContainsMissingBool)) return false;
	MutateContainsMissingBool(Set_ContainsMissingBool);
	TSet<FName> Set_ContainsMissingFName;
	FillByContainsMissingFName(Set_ContainsMissingFName);
	if (!ReadContainsMissingFName(Set_ContainsMissingFName)) return false;
	MutateContainsMissingFName(Set_ContainsMissingFName);
	TSet<FString> Set_ContainsMissingFString;
	FillByContainsMissingFString(Set_ContainsMissingFString);
	if (!ReadContainsMissingFString(Set_ContainsMissingFString)) return false;
	MutateContainsMissingFString(Set_ContainsMissingFString);
	TSet<FVector> Set_ContainsMissingFVector;
	FillByContainsMissingFVector(Set_ContainsMissingFVector);
	if (!ReadContainsMissingFVector(Set_ContainsMissingFVector)) return false;
	MutateContainsMissingFVector(Set_ContainsMissingFVector);
	return true;
}
/** @end */

/**
 * @begin NumCountsElements
 * @summary Num reports unique element count across pure value types.
 */
void FillByNumCountsElements(TSet<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Add(1);
}

void FillByNumCountsElementsBool(TSet<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
}

void FillByNumCountsElementsFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Add(FName("Green"));
	Result.Add(FName("Red"));
}

void FillByNumCountsElementsFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("alpha");
}

void FillByNumCountsElementsFVector(TSet<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
}

void MutateNumCountsElements(TSet<int32>& Values)
{
	Values.Add(2);
}

void MutateNumCountsElementsBool(TSet<bool>& Values)
{
	Values.Add(false);
}

void MutateNumCountsElementsFName(TSet<FName>& Values)
{
	Values.Add(FName("Green"));
}

void MutateNumCountsElementsFString(TSet<FString>& Values)
{
	Values.Add("beta");
}

void MutateNumCountsElementsFVector(TSet<FVector>& Values)
{
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
}

bool NumCountsElements()
{
	TSet<int32> Empty;
	TSet<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Add(1);
	return Empty.Num() == 0 && Values.Num() == 2;
}

bool NumCountsElementsBool()
{
	TSet<bool> Empty;
	TSet<bool> Values;
	Values.Add(true);
	Values.Add(false);
	Values.Add(true);
	return Empty.Num() == 0 && Values.Num() == 2;
}

bool NumCountsElementsFName()
{
	TSet<FName> Empty;
	TSet<FName> Values;
	Values.Add(FName("Red"));
	Values.Add(FName("Green"));
	Values.Add(FName("Red"));
	return Empty.Num() == 0 && Values.Num() == 2;
}

bool NumCountsElementsFString()
{
	TSet<FString> Empty;
	TSet<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("alpha");
	return Empty.Num() == 0 && Values.Num() == 2;
}

bool NumCountsElementsFVector()
{
	TSet<FVector> Empty;
	TSet<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	return Empty.Num() == 0 && Values.Num() == 2;
}

bool ReadNumCountsElements(const TSet<int32>& Values)
{
	return Values.Num() == 2;
}

bool ReadNumCountsElementsBool(const TSet<bool>& Values)
{
	return Values.Num() == 2;
}

bool ReadNumCountsElementsFName(const TSet<FName>& Values)
{
	return Values.Num() == 2;
}

bool ReadNumCountsElementsFString(const TSet<FString>& Values)
{
	return Values.Num() == 2;
}

bool ReadNumCountsElementsFVector(const TSet<FVector>& Values)
{
	return Values.Num() == 2;
}

bool Verify_NumCountsElements()
{
	if (!NumCountsElements()) return false;
	if (!NumCountsElementsBool()) return false;
	if (!NumCountsElementsFName()) return false;
	if (!NumCountsElementsFString()) return false;
	if (!NumCountsElementsFVector()) return false;
	TSet<int32> Set_NumCountsElements;
	FillByNumCountsElements(Set_NumCountsElements);
	if (!ReadNumCountsElements(Set_NumCountsElements)) return false;
	MutateNumCountsElements(Set_NumCountsElements);
	TSet<bool> Set_NumCountsElementsBool;
	FillByNumCountsElementsBool(Set_NumCountsElementsBool);
	if (!ReadNumCountsElementsBool(Set_NumCountsElementsBool)) return false;
	MutateNumCountsElementsBool(Set_NumCountsElementsBool);
	TSet<FName> Set_NumCountsElementsFName;
	FillByNumCountsElementsFName(Set_NumCountsElementsFName);
	if (!ReadNumCountsElementsFName(Set_NumCountsElementsFName)) return false;
	MutateNumCountsElementsFName(Set_NumCountsElementsFName);
	TSet<FString> Set_NumCountsElementsFString;
	FillByNumCountsElementsFString(Set_NumCountsElementsFString);
	if (!ReadNumCountsElementsFString(Set_NumCountsElementsFString)) return false;
	MutateNumCountsElementsFString(Set_NumCountsElementsFString);
	TSet<FVector> Set_NumCountsElementsFVector;
	FillByNumCountsElementsFVector(Set_NumCountsElementsFVector);
	if (!ReadNumCountsElementsFVector(Set_NumCountsElementsFVector)) return false;
	MutateNumCountsElementsFVector(Set_NumCountsElementsFVector);
	return true;
}
/** @end */

/**
 * @begin PredicatesAndEquality
 * @summary IsEmpty tracks Num and operator== compares set membership.
 */
bool EqualityComparesElements()
{
	TSet<int32> Left;
	Left.Add(1);
	Left.Add(2);
	TSet<int32> Right;
	Right.Add(2);
	Right.Add(1);
	TSet<int32> EmptyLeft;
	TSet<int32> EmptyRight;
	TSet<int32> Different;
	Different.Add(1);
	return Left == Right
		&& EmptyLeft == EmptyRight
		&& !(Left == EmptyLeft)
		&& !(Left == Different);
}

bool IsEmptyTracksNum()
{
	TSet<int32> Empty;
	TSet<int32> Values;
	Values.Add(1);
	return Empty.IsEmpty() && !Values.IsEmpty();
}

bool Verify_PredicatesAndEquality()
{
	if (!EqualityComparesElements()) return false;
	if (!IsEmptyTracksNum()) return false;
	return true;
}
/** @end */
