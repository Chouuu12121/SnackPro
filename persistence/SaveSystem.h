#pragma once

#include "../core/GameTypes.h"

#include <string>

int LoadHighScore();
void SaveHighScore(int highScore);

bool IsValidSlot(int slot);
std::string SaveFileForSlot(int slot);

bool SaveGameToSlot(int slot, const SaveData& data);
bool LoadGameFromSlot(int slot, SaveData& data);
SlotPreview GetSlotPreview(int slot);
