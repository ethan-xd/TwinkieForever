#include "SplitSpeeds.h"

void SplitSpeedsModule::DrawSpeedAndSplitText(std::string ValueText, std::string DiffText, ImVec4 TextColor, ImVec4 BgColor)
{
	using namespace ImGui;

	if (PopupPos.x < 0.f || PopupPos.y < 0.f)
	{
		auto* Viewport = GetMainViewport();
		PopupPos = { Viewport->Pos.x + (Viewport->Size.x / 2.f), Viewport->Pos.y + (Viewport->Size.y / 10.f) };
		PopupPosPendingApply = true;
	}

	if (PopupPosPendingApply)
	{
		SetNextWindowPos(PopupPos, ImGuiCond_Always);
	}

	PushStyleColor(ImGuiCol_WindowBg, BgColor);
	if (Begin("##SplitSpeedsPopup", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar))
	{
		PopupPosPendingApply = false;
		SetWindowFontScale(PopupFontScale);

		if (!ValueText.empty())
		{
			TextColored(TextColor, "%s", ValueText.c_str());
		}

		if (!DiffText.empty())
		{
			TextColored(TextColor, "%s", DiffText.c_str());
		}

		PopupPos = GetWindowPos();
	}
	End();
	PopStyleColor();
}

bool SplitSpeedsModule::IsPersonalBest()
{
	int PersonalBest = Twinkie->GetBestTime();

	if (PersonalBest == -1) return true;
	if (Twinkie->GetRaceTime() == PersonalBest and !Twinkie->ChallengeUsesScore())
	{
		return true;
	}
	else if (Twinkie->GetStuntsScore() == PersonalBest and !Twinkie->IsChallengePlatform())
	{
		return true;
	}
	return false;
}

void SplitSpeedsModule::RenderInactive()
{
	using namespace ImGui;

	if (Twinkie->TMInterfaceLoaded) return;

	CurrentChallenge = Twinkie->GetChallenge();

	if (CurrentChallenge != PrevChallenge and CurrentChallenge)
	{
		BestSplits = LoadedSplits[Twinkie->GetChallengeUID()];
	}

	if (Twinkie->IsPlaying())
	{
		if (Twinkie->IsChallengePlatform() or Twinkie->IsOnline()) return;
		if (Twinkie->IsInEditor()) return;

		CurrentState = Twinkie->GetState();

		CurrentRaceTime = Twinkie->GetRaceTime();
		if (CurrentRaceTime < LastRaceTime)
		{
			CurrentCheckpoint = -1;
			LastCheckpoint = -1;

			CurrentCheckpointIdx = -1;

			CurrentRaceTime = 0;
			LastRaceTime = 0;

			LastState = CurrentState;

			Splits = {};
			PopupHideUntil = 0.0;
			PopupValueText = "";
			PopupDiffText = "";
			PopupBgColor = ColorBg;
			return;
		}

		LastRaceTime = CurrentRaceTime;
		
		CurrentCheckpoint = Twinkie->GetCurCheckpointTime();
		
		bool NewCheckpoint = false;
		if (CurrentCheckpoint != LastCheckpoint)
		{
			Splits.push_back(UnsignedSpeed ? fabs(Twinkie->GetDisplaySpeed()) : Twinkie->GetDisplaySpeed());
			CurrentCheckpointIdx++;
			NewCheckpoint = true;
		}

		LastCheckpoint = CurrentCheckpoint;

		if (CurrentCheckpointIdx != -1 and CurrentState != TM::RaceState::BeforeStart)
		{
			float CurrentSplit = Splits[CurrentCheckpointIdx];

			float BestSplit = -1;
			bool IsFaster = false;
			bool IsNew = false;

			if (CurrentCheckpointIdx < BestSplits.size())
			{
				BestSplit = BestSplits[CurrentCheckpointIdx];
				IsFaster = CurrentSplit >= BestSplit;
				IsNew = false;
			}
			else
			{
				IsNew = true;
			}

			if (Enabled)
			{
				ImVec4 SplitTextCol = IsNew ? ColorTextEqual : (IsFaster ? ColorTextAhead : ColorTextBehind);
				ImVec4 SplitBgCol = UseSpeedBasedBgColor ? (IsNew ? ColorBgEqual : (IsFaster ? ColorBgAhead : ColorBgBehind)) : ColorBg;
				std::string ValueTextFormatText = std::vformat("{{:.{}f}}", std::make_format_args(DigitsToShow));
				std::string ValueText = std::vformat(ValueTextFormatText, std::make_format_args(CurrentSplit));
				// determine whether we have a saved best for this split
				bool HasBest = (BestSplit >= 0.0f);
				std::string DiffText = "";
				if (HasBest)
				{
					float SplitDiff = CurrentSplit - BestSplit;
					std::string SignText = SplitDiff < 0 ? ValueTextFormatText : "+" + ValueTextFormatText;
					DiffText = std::vformat(SignText, std::make_format_args(SplitDiff));
				}

				if (NewCheckpoint)
				{
					// If user selected diff-only and there is no saved record, do not show a popup
					if (PopupDisplayMode == 1 && !HasBest)
					{
						// skip showing popup
					}
					else
					{
						// Mode 0 = speed only, Mode 1 = diff only, Mode 2 = both
						PopupValueText = (PopupDisplayMode == 1) ? "" : ValueText;
						PopupDiffText = (PopupDisplayMode == 0) ? "" : DiffText;

						PopupTextColor = SplitTextCol;
						PopupBgColor = SplitBgCol;
						PopupHideUntil = GetTime() + 2.0;
					}
				}
			}
		}

		if (Enabled && (!PopupValueText.empty() || !PopupDiffText.empty()) && GetTime() <= PopupHideUntil)
		{
			DrawSpeedAndSplitText(PopupValueText, PopupDiffText, PopupTextColor, PopupBgColor);
		}

		if (CurrentState == TM::RaceState::Finished)
		{
			if (CurrentState != ActualLastState)
			{
				auto IsPb = IsPersonalBest();
				if (IsPb)
				{
					BestSplits = Splits;
					LoadedSplits[Twinkie->GetChallengeUID()] = Splits;
				}
			}
		}

		ActualLastState = CurrentState;
	}

	PrevChallenge = CurrentChallenge;
}

void SplitSpeedsModule::RenderMenuItem()
{
	using namespace ImGui;

	if (MenuItem(ICON_FK_CLOCK_O " Split Speeds", "", Enabled))
	{
		Enabled = !Enabled;
	}
}

void SplitSpeedsModule::RenderSettings()
{
	using namespace ImGui;

	ColorEdit4("Ahead color", (float*)&ColorTextAhead, ImGuiColorEditFlags_NoInputs);
	ColorEdit4("Behind color", (float*)&ColorTextBehind, ImGuiColorEditFlags_NoInputs);
	ColorEdit4("Equal/New color", (float*)&ColorTextEqual, ImGuiColorEditFlags_NoInputs);
	ColorEdit4("Background color", (float*)&ColorBg, ImGuiColorEditFlags_NoInputs);
	Checkbox("Speed based background color", &UseSpeedBasedBgColor);
	if (UseSpeedBasedBgColor)
	{
		ColorEdit4("Ahead background color", (float*)&ColorBgAhead, ImGuiColorEditFlags_NoInputs);
		ColorEdit4("Behind background color", (float*)&ColorBgBehind, ImGuiColorEditFlags_NoInputs);
		ColorEdit4("Equal/New background color", (float*)&ColorBgEqual, ImGuiColorEditFlags_NoInputs);
	}

	Separator();

	SliderInt("Digits to show", &DigitsToShow, 0, 10);
	Combo("Popup text", &PopupDisplayMode, "Speed only\0Diff only\0Speed + Diff\0");
	SliderFloat("Popup font size", &PopupFontScale, 1.0f, 3.0f, "%.2f");

	if (Button("Show test popup"))
	{
		std::string ValueTextFormatText = std::vformat("{{:.{}f}}", std::make_format_args(DigitsToShow));
		float TestValue = 250.0f;
		float TestDiff = 5.0f;
		std::string TestValueText = std::vformat(ValueTextFormatText, std::make_format_args(TestValue));
		std::string TestDiffText = std::vformat("+" + ValueTextFormatText, std::make_format_args(TestDiff));

		PopupValueText = PopupDisplayMode == 1 ? "" : TestValueText;
		PopupDiffText = PopupDisplayMode == 0 ? "" : TestDiffText;
		PopupTextColor = ColorTextAhead;
		PopupBgColor = UseSpeedBasedBgColor ? ColorBgAhead : ColorBg;
		PopupHideUntil = GetTime() + 2.0;
	}
}

void SplitSpeedsModule::SettingsInit(SettingMgr& Settings)
{
	auto& SplitSpeedsSection = Settings["Split speeds"];
	for (auto& Value : SplitSpeedsSection.Settings)
	{
		if (!Value.Name.starts_with("U_")) continue;
		std::string KeyToAccess = Value.Name.substr(2);
		LoadedSplits[KeyToAccess] = Value.GetAsFloats();
	}
	SplitSpeedsSection["Enabled"].GetAsBool(&Enabled);

	SplitSpeedsSection["Ahead color"].GetAsVec4(&ColorTextAhead);
	SplitSpeedsSection["Behind color"].GetAsVec4(&ColorTextBehind);
	SplitSpeedsSection["Equal color"].GetAsVec4(&ColorTextEqual);
	SplitSpeedsSection["Background color"].GetAsVec4(&ColorBg);
	SplitSpeedsSection["Use speed based background color"].GetAsBool(&UseSpeedBasedBgColor);
	SplitSpeedsSection["Ahead background color"].GetAsVec4(&ColorBgAhead);
	SplitSpeedsSection["Behind background color"].GetAsVec4(&ColorBgBehind);
	SplitSpeedsSection["Equal background color"].GetAsVec4(&ColorBgEqual);

	SplitSpeedsSection["Digits to show"].GetAsInt(&DigitsToShow);

	SplitSpeedsSection["Show absolute speed"].GetAsBool(&UnsignedSpeed);
	SplitSpeedsSection["Popup text mode"].GetAsInt(&PopupDisplayMode);
	PopupDisplayMode = max(0, min(2, PopupDisplayMode));
	SplitSpeedsSection["Popup font size"].GetAsFloat(&PopupFontScale);

	auto PopupPosValues = SplitSpeedsSection["Popup position"].GetAsFloats();
	if (PopupPosValues.size() >= 2)
	{
		PopupPos = { PopupPosValues[0], PopupPosValues[1] };
		PopupPosPendingApply = true;
	}
}

void SplitSpeedsModule::SettingsSave(SettingMgr& Settings)
{
	auto& SplitSpeedsSection = Settings["Split speeds"];
	for (auto& Value : LoadedSplits)
	{
		if (Value.second.size() == 0) continue;
		std::string KeyToAccess = "U_" + Value.first;
		SplitSpeedsSection[KeyToAccess].Set(Value.second);
	}
	SplitSpeedsSection["Enabled"].Set(Enabled);

	SplitSpeedsSection["Ahead color"].Set(ColorTextAhead);
	SplitSpeedsSection["Behind color"].Set(ColorTextBehind);
	SplitSpeedsSection["Equal color"].Set(ColorTextEqual);
	SplitSpeedsSection["Background color"].Set(ColorBg);
	SplitSpeedsSection["Use speed based background color"].Set(UseSpeedBasedBgColor);
	SplitSpeedsSection["Ahead background color"].Set(ColorBgAhead);
	SplitSpeedsSection["Behind background color"].Set(ColorBgBehind);
	SplitSpeedsSection["Equal background color"].Set(ColorBgEqual);

	SplitSpeedsSection["Digits to show"].Set(DigitsToShow);

	SplitSpeedsSection["Show absolute speed"].Set(UnsignedSpeed);
	SplitSpeedsSection["Popup text mode"].Set(PopupDisplayMode);
	SplitSpeedsSection["Popup font size"].Set(PopupFontScale);

	std::vector<float> PopupPosValues = { PopupPos.x, PopupPos.y };
	SplitSpeedsSection["Popup position"].Set(PopupPosValues);
}