#pragma once
#include <vector>
#include <string>
#include "GameBalance.h"

namespace XYZRoguelike
{
    // Structure to hold player progress between levels
    // Replaces static variables with a cleaner approach
    struct GameProgress
    {
        // Player health
        int hp = GameBalance::PLAYER_BASE_HP;
        int maxHp = GameBalance::PLAYER_BASE_MAX_HP;
        
        // Player armor
        int armor = GameBalance::PLAYER_BASE_ARMOR;
        int maxArmor = GameBalance::PLAYER_BASE_MAX_ARMOR;
        
        // Player progression
        int level = GameBalance::PLAYER_BASE_LEVEL; // Current game level (1, 2, 3...)
        int playerLevel = GameBalance::PLAYER_BASE_LEVEL; // RPG level (1-4)
        int exp = GameBalance::PLAYER_BASE_EXP;
        int damage = GameBalance::PLAYER_BASE_DAMAGE;
        
        // Inventory
        std::vector<std::string> inventory;
        
        // Reset progress to initial state
        void Reset()
        {
            hp = GameBalance::PLAYER_BASE_HP;
            maxHp = GameBalance::PLAYER_BASE_MAX_HP;
            armor = GameBalance::PLAYER_BASE_ARMOR;
            maxArmor = GameBalance::PLAYER_BASE_MAX_ARMOR;
            level = GameBalance::PLAYER_BASE_LEVEL;
            playerLevel = GameBalance::PLAYER_BASE_LEVEL;
            exp = GameBalance::PLAYER_BASE_EXP;
            damage = GameBalance::PLAYER_BASE_DAMAGE;
            inventory.clear();
        }
        
        // Save current progress (useful for level transitions)
        void Save(int hp_, int maxHp_, int armor_, int maxArmor_, 
                  int level_, int playerLevel_, int exp_, int damage_,
                  const std::vector<std::string>& inventory_)
        {
            hp = hp_;
            maxHp = maxHp_;
            armor = armor_;
            maxArmor = maxArmor_;
            level = level_;
            playerLevel = playerLevel_;
            exp = exp_;
            damage = damage_;
            inventory = inventory_;
        }
    };
}

