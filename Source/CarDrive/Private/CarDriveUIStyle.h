#pragma once

#include "CoreMinimal.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"

/** C++'ta kurulan menülerin ortak renk ve yardımcıları. */
namespace CarDriveUI
{
	inline const FLinearColor TextColor(0.92f, 0.94f, 0.96f);
	inline const FLinearColor DimTextColor(0.55f, 0.6f, 0.66f);
	inline const FLinearColor AccentColor(1.f, 0.55f, 0.1f);
	inline const FLinearColor ButtonTint(0.12f, 0.13f, 0.15f);
	inline const FLinearColor PanelColor(0.025f, 0.028f, 0.035f, 0.94f);

	inline UTextBlock* MakeText(UWidgetTree* Tree, const FText& Text, int32 Size, const FLinearColor& Color, const char* Weight = "Regular")
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>();
		Block->SetText(Text);
		Block->SetFont(FCoreStyle::GetDefaultFontStyle(Weight, Size));
		Block->SetColorAndOpacity(FSlateColor(Color));
		return Block;
	}

	inline UButton* MakeButton(UWidgetTree* Tree, const FText& Text, int32 FontSize)
	{
		UButton* Button = Tree->ConstructWidget<UButton>();
		Button->SetBackgroundColor(ButtonTint);
		UTextBlock* Label = MakeText(Tree, Text, FontSize, TextColor, "Bold");
		Label->SetJustification(ETextJustify::Center);
		Button->AddChild(Label);
		return Button;
	}
}
