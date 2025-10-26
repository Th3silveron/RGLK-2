#pragma once

namespace XYZRoguelike
{
    // Game balance constants - all gameplay values in one place for easy balancing
    namespace GameBalance
    {
        // === PLAYER STATS ===
        constexpr float PLAYER_MOVE_SPEED = 150.f;
        constexpr int PLAYER_BASE_HP = 100;
        constexpr int PLAYER_BASE_MAX_HP = 100;
        constexpr int PLAYER_BASE_DAMAGE = 25;
        constexpr int PLAYER_BASE_MAX_ARMOR = 3;
        constexpr int PLAYER_BASE_ARMOR = 0;
        constexpr int PLAYER_BASE_LEVEL = 1;
        constexpr int PLAYER_BASE_EXP = 0;
        
        // === PLAYER PROGRESSION ===
        constexpr int LEVEL_UP_HP_BONUS = 10;
        constexpr int LEVEL_UP_DAMAGE_BONUS = 15;
        constexpr int LEVEL_UP_ARMOR_BONUS = 1;
        constexpr int MAX_PLAYER_LEVEL = 4;
        
        // === ENEMY STATS ===
        constexpr int ENEMY_BASE_HP = 75; // +50% from original 50
        constexpr int ENEMY_BASE_DAMAGE = 25;
        constexpr float ENEMY_MOVE_SPEED = 80.f;
        constexpr float ENEMY_CHASE_DURATION = 8.f; // Seconds enemy chases after losing sight
        constexpr float ENEMY_RETURN_SPEED = 60.f; // Speed when returning home
        constexpr float ENEMY_MAX_CHASE_DISTANCE = 600.f; // Max distance from home
        constexpr float ENEMY_VISION_RANGE = 300.f; // Detection range in pixels
        constexpr float ENEMY_ATTACK_RANGE = 70.f; // Attack range in pixels
        constexpr float ENEMY_ATTACK_COOLDOWN = 1.5f; // Seconds between attacks
        
        // === ANIMATION TIMINGS ===
        constexpr float WALK_ANIMATION_SPEED = 0.15f; // Seconds per frame
        constexpr float ATTACK_ANIMATION_SPEED = 0.1f; // Seconds per frame
        constexpr float DEATH_ANIMATION_SPEED = 0.2f; // Seconds per frame
        
        // === CAMERA ===
        constexpr float CAMERA_SHAKE_DAMAGE_DURATION = 0.15f;
        constexpr float CAMERA_SHAKE_DAMAGE_INTENSITY = 8.f;
        constexpr float CAMERA_SMOOTH_SPEED = 5.f;
        
        // === FOG OF WAR ===
        constexpr float VISION_RADIUS = 8.f; // Tiles
        
        // === VISUAL EFFECTS ===
        constexpr float DAMAGE_FLASH_DURATION = 0.2f;
        constexpr float FLOATING_TEXT_DURATION = 1.5f;
        constexpr float FLOATING_TEXT_RISE_SPEED = 30.f;
        constexpr float DIALOGUE_DURATION = 3.f;
        
        // === EXPERIENCE SYSTEM ===
        constexpr int EXP_FOR_LEVEL_2 = 3; // Enemies to kill for level 2
        constexpr int EXP_FOR_LEVEL_3 = 6; // Enemies to kill for level 3
        constexpr int EXP_FOR_LEVEL_4 = 10; // Enemies to kill for level 4
        constexpr int EXP_PER_ENEMY = 1; // Experience gained per enemy kill
        
        // === LEVEL DESIGN ===
        constexpr int LEVEL_1_ENEMY_COUNT = 8;
        constexpr int LEVEL_2_ENEMY_COUNT = 15;
        
        // === INVENTORY ===
        constexpr int INVENTORY_SLOT_COUNT = 6;
        constexpr float INVENTORY_SLOT_SIZE = 64.f;
        constexpr float INVENTORY_SLOT_SPACING = 8.f;
    }
}

