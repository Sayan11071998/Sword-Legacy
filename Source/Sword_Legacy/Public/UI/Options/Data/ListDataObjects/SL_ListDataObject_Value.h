#pragma once

#include "CoreMinimal.h"
#include "UI/Options/Data/ListDataObjects/SL_ListDataObject_Base.h"
#include "SL_ListDataObject_Value.generated.h"

class FSL_OptionsDataInteractionHelper;

UCLASS(Abstract)
class SWORD_LEGACY_API USL_ListDataObject_Value : public USL_ListDataObject_Base
{
	GENERATED_BODY()
	
public:
	void SetDataDynamicGetter(const TSharedPtr<FSL_OptionsDataInteractionHelper>& InDynamicGetter);
	void SetDataDynamicSetter(const TSharedPtr<FSL_OptionsDataInteractionHelper>& InDynamicSetter);
	
	// ~ Begin USL_ListDataObject_Base Interface
	virtual bool HasDefaultValue() const override { return DefaultStringValue.IsSet(); }
	// ~ End USL_ListDataObject_Base Interface
	
protected:
	TSharedPtr<FSL_OptionsDataInteractionHelper> DataDynamicGetter;
	TSharedPtr<FSL_OptionsDataInteractionHelper> DataDynamicSetter;
	
private:
	TOptional<FString> DefaultStringValue;

protected:
	FORCEINLINE FString GetDefaultValueAsString() const { return DefaultStringValue.GetValue(); }

public:
	FORCEINLINE void SetDefaultValueFromString(const FString& InDefaultValue) { DefaultStringValue = InDefaultValue; }
};