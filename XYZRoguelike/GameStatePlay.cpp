#include "GameStatePlay.h"
#include "GameState.h"
#include "Game.h"
#include "Application.h"
#include "MusicManager.h"
#include "GameBalance.h"
#include "../XYZEngine/Logger.h"
#include "../XYZEngine/ResourceSystem.h"
#include "../XYZEngine/LevelSystem.h"
#include "../XYZEngine/randomizer.h"
#include <algorithm>
#include <fstream>

namespace XYZRoguelike
{
    // Static progress object for level transitions
    GameProgress GameStatePlay::savedProgress;
    
    // Legacy static variables (initialized from savedProgress for compatibility)
    int GameStatePlay::savedHp = GameBalance::PLAYER_BASE_HP;
    int GameStatePlay::savedMaxHp = GameBalance::PLAYER_BASE_MAX_HP;
    std::vector<std::string> GameStatePlay::savedInventory;
    int GameStatePlay::savedLevel = GameBalance::PLAYER_BASE_LEVEL;
    int GameStatePlay::savedPlayerLevel = GameBalance::PLAYER_BASE_LEVEL; // Start at RPG level 1
    int GameStatePlay::savedPlayerExp = GameBalance::PLAYER_BASE_EXP; // No experience yet
    int GameStatePlay::savedPlayerDamage = GameBalance::PLAYER_BASE_DAMAGE; // Base damage
    int GameStatePlay::savedPlayerMaxArmor = GameBalance::PLAYER_BASE_MAX_ARMOR; // Base max armor
    int GameStatePlay::savedPlayerArmor = GameBalance::PLAYER_BASE_ARMOR; // Current armor segments
    
    GameStatePlay::GameStatePlay()
        : playerPosition(500.f, 400.f)
        , attackOffset(0.f, 0.f)
        , currentDirection(1) // down
        , moveSpeed(GameBalance::PLAYER_MOVE_SPEED)
        , isMoving(false)
        , isAttacking(false)
        , animationTimer(0.f)
        , currentFrame(0)
        , playerHp(GameBalance::PLAYER_BASE_HP)
        , playerMaxHp(GameBalance::PLAYER_BASE_MAX_HP)
        , playerArmor(GameBalance::PLAYER_BASE_ARMOR)
        , playerMaxArmor(GameBalance::PLAYER_BASE_MAX_ARMOR) // Base max armor
        , playerLevel(GameBalance::PLAYER_BASE_LEVEL) // RPG level
        , playerExp(GameBalance::PLAYER_BASE_EXP) // Starting experience
        , playerDamage(GameBalance::PLAYER_BASE_DAMAGE) // Base damage
        , isLevelUpMenuOpen(false)
        , levelUpSelectedOption(0)
        , currentLevel(1) // Start from level 1
        , playerIsDead(false)
        , isPlayingDeathAnim(false)
        , deathAnimTimer(0.f)
        , deathFrame(0)
        , isInventoryOpen(false)
        , selectedSlot(-1)
        , windowPtr(nullptr)
        , currentDeathSound("")
        , isCameraShaking(false)
        , cameraShakeTimer(0.f)
        , cameraShakeDuration(0.f)
        , cameraShakeIntensity(0.f)
        , cameraOriginalCenter(0.f, 0.f)
        , showDamageFlash(false)
        , damageFlashTimer(0.f)
        , damageFlashDuration(GameBalance::DAMAGE_FLASH_DURATION)
    {
        // Initialize dialogue box
        playerDialogue.text = "";
        playerDialogue.lifetime = 0.f;
        playerDialogue.totalLifetime = 0.f;
        playerDialogue.isActive = false;
        
        XYZEngine::LOG_INFO("GameStatePlay constructor", "GAME");
    }

    GameStatePlay::~GameStatePlay()
    {
        XYZEngine::LOG_INFO("GameStatePlay destructor", "GAME");
    }

    void GameStatePlay::Init()
    {
        XYZEngine::LOG_INFO("=== GAME PLAY INIT ===", "GAME");
        
        // Initialize camera
        cameraView = sf::View();
        cameraView.setSize(800.f, 600.f); // Smaller view for closer camera
        cameraView.setCenter(playerPosition);
        
        // Initialize Fog of War
        visionRadius = 2.0f; // Player can see 2 tiles around (reduced from 6)
        
        // Initialize Inventory UI (6 slots)
        inventorySlots.clear();
        inventorySlots.resize(6);
        for (int i = 0; i < 6; i++)
        {
            inventorySlots[i].hasItem = false;
            inventorySlots[i].itemType = "";
            inventorySlots[i].background.setSize(sf::Vector2f(60.f, 60.f));
            inventorySlots[i].background.setFillColor(sf::Color(40, 40, 40, 200));
            inventorySlots[i].background.setOutlineColor(sf::Color(100, 100, 100));
            inventorySlots[i].background.setOutlineThickness(2.f);
        }
        
        // Restore saved progress or start fresh
        if (savedLevel > 1 && savedLevel <= 3)
        {
            // Continue from saved level
            currentLevel = savedLevel;
            playerHp = std::max(1, std::min(savedHp, 200)); // Clamp HP (higher max for level ups)
            playerMaxHp = std::max(1, std::min(savedMaxHp, 200));
            
            // Copy inventory safely
            inventory.clear();
            try {
                inventory = savedInventory;
            } catch (...) {
                inventory.clear();
            }
            
            // Restore RPG progression
            playerLevel = savedPlayerLevel;
            playerExp = savedPlayerExp;
            playerDamage = savedPlayerDamage;
            playerMaxArmor = savedPlayerMaxArmor;
            playerArmor = std::min(savedPlayerArmor, playerMaxArmor); // Restore armor (clamp to max)
            
            XYZEngine::LOG_INFO("Continuing from level " + std::to_string(currentLevel) + 
                               " | Player Level: " + std::to_string(playerLevel) +
                               " | Max Armor: " + std::to_string(playerMaxArmor) +
                               " | Armor: " + std::to_string(playerArmor), "GAME");
        }
        else
        {
            // Start fresh from level 1
            currentLevel = 1;
            playerHp = 100;
            playerMaxHp = 100;
            playerArmor = 0;
            playerMaxArmor = 3;
            playerLevel = 1;
            playerExp = 0;
            playerDamage = 25;
            inventory.clear();
            savedLevel = 1; // Reset saved level too
            savedPlayerLevel = 1;
            savedPlayerExp = 0;
            savedPlayerDamage = 25;
            savedPlayerMaxArmor = 3;
            savedPlayerArmor = 0;
            XYZEngine::LOG_INFO("Starting new game", "GAME");
        }
        
        // Load level
        LoadLevel();
        
        // Initialize exploration map for Fog of War
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        int mapWidth = levelSystem->GetLevelWidth();
        int mapHeight = levelSystem->GetLevelHeight();
        
        explorationMap.clear();
        explorationMap.resize(mapHeight);
        for (int y = 0; y < mapHeight; y++)
        {
            explorationMap[y].resize(mapWidth, 0); // 0 = unexplored
        }
        
        // Load player animations
        LoadPlayerAnimations();
        
        // Load decorations first (so enemies won't spawn on them)
        LoadDecorations();
        
        // Load enemies
        LoadEnemies();
        
        // Load items
        LoadItems();
        
        // Update inventory UI to show all loaded items
        UpdateInventorySlots();
        
        // Set initial texture (down idle)
        if (!walkAnimations[1].frames.empty() && walkAnimations[1].frames[0])
        {
            playerSprite.setTexture(*walkAnimations[1].frames[0]);
        }
        
        // Setup sprite properties AFTER setting texture
        // Player sprites are 32x32, scaled to 64x64 to match grid
        playerSprite.setOrigin(16.f, 16.f); // Center for 32x32 sprites
        playerSprite.setScale(2.f, 2.f); // Scale to 64x64 (matches tile size)
        
        // Load debug font
        debugFont.loadFromFile("Resources/Fonts/Orbitron.ttf");
        debugText.setFont(debugFont);
        debugText.setCharacterSize(16); // Smaller text
        debugText.setFillColor(sf::Color::White);
        debugText.setOutlineColor(sf::Color::Black);
        debugText.setOutlineThickness(1.f); // Thinner outline
        debugText.setPosition(10.f, 10.f);
        
        // Setup hint text
        hintText.setFont(debugFont);
        hintText.setCharacterSize(18); // Smaller text
        hintText.setFillColor(sf::Color::Green); // Green color
        hintText.setOutlineColor(sf::Color::Black);
        hintText.setOutlineThickness(1.f); // Thinner outline
        
        // Load and play game music
        MusicManager::Instance().LoadGameMusic("Resources/Sounds/Game_ready.wav");
        if (Application::Instance().GetGame().IsEnableOptions(GameOptions::Music))
        {
            // Keep current music volume from settings (don't override it)
            float currentVolume = MusicManager::Instance().GetVolume();
            if (currentVolume <= 0.f)
            {
                // If volume is 0 (first launch or music was off), set to 100%
                MusicManager::Instance().SetVolume(100.f);
            }
            // Otherwise keep existing volume
            MusicManager::Instance().PlayGameMusic();
        }
        
        // Load sound effects
        auto rs = XYZEngine::ResourceSystem::Instance();
        rs->LoadSoundBuffer("Damage", "Resources/Sounds/Damage.wav");
        rs->LoadSoundBuffer("kick", "Resources/Sounds/kick.wav");
        rs->LoadSoundBuffer("switch_sound", "Resources/Sounds/switch_sound.wav");
        rs->LoadSoundBuffer("palyer_die", "Resources/Sounds/palyer_die.wav");
        rs->LoadSoundBuffer("No_key", "Resources/Sounds/No_key.wav");
        rs->LoadSoundBuffer("Kick_no_enemy", "Resources/Sounds/Kick_no_enemy.wav");
        rs->LoadSoundBuffer("Enemy_die", "Resources/Sounds/Enemy_die.wav");
        rs->LoadSoundBuffer("Door_open", "Resources/Sounds/Door_open.wav");
        rs->LoadSoundBuffer("healf", "Resources/Sounds/healf.wav");
        rs->LoadSoundBuffer("shield", "Resources/Sounds/shield.wav");
        rs->LoadSoundBuffer("USE_armor", "Resources/Sounds/USE_armor.wav");
        rs->LoadSoundBuffer("inventory", "Resources/Sounds/inventory.wav");
        rs->LoadSoundBuffer("Key", "Resources/Sounds/Key.wav");
        rs->LoadSoundBuffer("monster_see_1", "Resources/Sounds/monster_see_1.wav");
        rs->LoadSoundBuffer("monster_see_2", "Resources/Sounds/monster_see_2.wav");
        rs->LoadSoundBuffer("emperor", "Resources/Sounds/emperor.wav");
        rs->LoadSoundBuffer("step.wav", "Resources/Sounds/step.wav");
        XYZEngine::LOG_INFO("Sound effects loaded", "AUDIO");
        
        // Play emperor sound and show dialogue ONLY on level 1 (first spawn)
        if (currentLevel == 1)
        {
            PlaySound("emperor");
            ShowDialogue("For the Emperor!", 1.5f); // Show for 1.5 seconds (reduced from 3)
            XYZEngine::LOG_INFO("Player spawned on level 1 - emperor sound played and dialogue shown", "GAME");
        }
        
        XYZEngine::LOG_INFO("=== GAME READY ===", "GAME");
    }

    void GameStatePlay::Shutdown()
    {
        // Clear level
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        levelSystem->ClearLevel();
        
        // Return to menu music
        if (Application::Instance().GetGame().IsEnableOptions(GameOptions::Music))
        {
            MusicManager::Instance().PlayMenuMusic();
        }
        
        XYZEngine::LOG_INFO("Game shutdown", "GAME");
    }

    void GameStatePlay::LoadNextLevel()
    {
        // Save current progress
        savedHp = playerHp;
        savedMaxHp = playerMaxHp;
        savedPlayerArmor = playerArmor; // Save current armor segments
        
        // Remove gene seeds and blue keys from inventory before saving (they don't carry over between map levels)
        std::vector<std::string> inventoryForNextLevel;
        for (const auto& item : inventory)
        {
            if (item != "gene_seed" && item != "key_blue")
            {
                inventoryForNextLevel.push_back(item);
            }
        }
        savedInventory = inventoryForNextLevel;
        
        savedLevel = currentLevel + 1;
        
        // Save RPG progression
        savedPlayerLevel = playerLevel;
        savedPlayerExp = playerExp;
        savedPlayerDamage = playerDamage;
        savedPlayerMaxArmor = playerMaxArmor;
        
        XYZEngine::LOG_INFO("Progress saved. Next level: " + std::to_string(savedLevel) + 
                           " | Player Level: " + std::to_string(savedPlayerLevel) +
                           " | XP: " + std::to_string(savedPlayerExp) +
                           " | Max Armor: " + std::to_string(savedPlayerMaxArmor), "GAME");
    }

    void GameStatePlay::LoadLevel()
    {
        // Determine which level to load
        std::string levelPath = "Resources/level_1.txt";
        
        if (currentLevel == 1)
            levelPath = "Resources/level_1.txt";
        else if (currentLevel == 2)
            levelPath = "Resources/level_2.txt";
        
        XYZEngine::LOG_INFO("Loading level " + std::to_string(currentLevel) + ": " + levelPath, "GAME");
        
        // Load level
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        if (levelSystem->LoadLevel(levelPath))
        {
            // Set player position from spawn point
            auto spawnPos = levelSystem->GetPlayerSpawnPosition();
            playerPosition = levelSystem->GridToWorld(spawnPos.x, spawnPos.y);
            
            XYZEngine::LOG_INFO("Level " + std::to_string(currentLevel) + " loaded successfully", "GAME");
        }
        else
        {
            XYZEngine::LOG_ERROR("Failed to load level " + std::to_string(currentLevel), "GAME");
        }
    }

    // Helper function to load directional animations (reduces code duplication)
    // Note: This loads animations in format: {entity}_{direction}_{animType}_{frame}.png
    void GameStatePlay::LoadDirectionalAnimation(const std::string& baseName, 
                                                   const std::string& folder,
                                                   const std::string& animType,
                                                   AnimData animations[4],
                                                   const int frameCounts[4])
    {
        auto rs = XYZEngine::ResourceSystem::Instance();
        const std::string directions[4] = {"up", "down", "left", "right"};
        
        for (int dir = 0; dir < 4; dir++)
        {
            const std::string& dirName = directions[dir];
            int frameCount = frameCounts[dir];
            
            // Load all frames for this direction
            for (int frame = 1; frame <= frameCount; frame++)
            {
                std::string frameName = baseName + "_" + dirName + "_" + animType + std::to_string(frame);
                std::string framePath = folder + baseName + "_" + dirName + "_" + animType + "_" + std::to_string(frame) + ".png";
                rs->LoadTexture(frameName, framePath, false);
                animations[dir].frames.push_back(rs->GetTextureShared(frameName));
            }
        }
    }
    
    void GameStatePlay::LoadPlayerAnimations()
    {
        auto rs = XYZEngine::ResourceSystem::Instance();

        // WALK animations - manually loaded (idle frames have different naming)
        // UP (idle + 2 walk)
        rs->LoadTexture("p_up_idle", "Resources/Textures/Player/player_up_idle.png", false);
        rs->LoadTexture("p_up_1", "Resources/Textures/Player/player_up_walk_1.png", false);
        rs->LoadTexture("p_up_2", "Resources/Textures/Player/player_up_walk_2.png", false);
        walkAnimations[0].frames = {
            rs->GetTextureShared("p_up_idle"),
            rs->GetTextureShared("p_up_1"),
            rs->GetTextureShared("p_up_2")
        };

        // DOWN (idle + 2 walk)
        rs->LoadTexture("p_down_idle", "Resources/Textures/Player/player_down_idle.png", false);
        rs->LoadTexture("p_down_1", "Resources/Textures/Player/player_down_walk_1.png", false);
        rs->LoadTexture("p_down_2", "Resources/Textures/Player/player_down_walk_2.png", false);
        walkAnimations[1].frames = {
            rs->GetTextureShared("p_down_idle"),
            rs->GetTextureShared("p_down_1"),
            rs->GetTextureShared("p_down_2")
        };

        // LEFT (idle + 3 walk)
        rs->LoadTexture("p_left_idle", "Resources/Textures/Player/player_left_idle.png", false);
        rs->LoadTexture("p_left_1", "Resources/Textures/Player/player_left_walk_1.png", false);
        rs->LoadTexture("p_left_2", "Resources/Textures/Player/player_left_walk_2.png", false);
        rs->LoadTexture("p_left_3", "Resources/Textures/Player/player_left_walk_3.png", false);
        walkAnimations[2].frames = {
            rs->GetTextureShared("p_left_idle"),
            rs->GetTextureShared("p_left_1"),
            rs->GetTextureShared("p_left_2"),
            rs->GetTextureShared("p_left_3")
        };

        // RIGHT (idle + 3 walk)
        rs->LoadTexture("p_right_idle", "Resources/Textures/Player/player_right_idle.png", false);
        rs->LoadTexture("p_right_1", "Resources/Textures/Player/player_right_walk_1.png", false);
        rs->LoadTexture("p_right_2", "Resources/Textures/Player/player_right_walk_2.png", false);
        rs->LoadTexture("p_right_3", "Resources/Textures/Player/player_right_walk_3.png", false);
        walkAnimations[3].frames = {
            rs->GetTextureShared("p_right_idle"),
            rs->GetTextureShared("p_right_1"),
            rs->GetTextureShared("p_right_2"),
            rs->GetTextureShared("p_right_3")
        };

        // ATTACK animations (2 frames each direction) - using helper function
        const int attackFrameCounts[4] = {2, 2, 2, 2}; // up, down, left, right
        LoadDirectionalAnimation("player", "Resources/Textures/Player/", "attack", attackAnimations, attackFrameCounts);

        // DEATH animation (3 frames) - load if files exist
        rs->LoadTexture("p_die_1", "Resources/Textures/Player/player_die_1.png", false);
        rs->LoadTexture("p_die_2", "Resources/Textures/Player/player_die_2.png", false);
        rs->LoadTexture("p_die_3", "Resources/Textures/Player/player_die_3.png", false);
        
        // Check if death textures loaded successfully
        if (rs->GetTextureShared("p_die_1") && rs->GetTextureShared("p_die_2") && rs->GetTextureShared("p_die_3"))
        {
            playerDeathAnim.frames = {
                rs->GetTextureShared("p_die_1"),
                rs->GetTextureShared("p_die_2"),
                rs->GetTextureShared("p_die_3")
            };
            XYZEngine::LOG_INFO("Player death animation loaded", "GAME");
        }
        else
        {
            XYZEngine::LOG_WARNING("Player death animation textures not found - death animation disabled", "GAME");
        }

        XYZEngine::LOG_INFO("Player walk and attack animations loaded", "GAME");
    }

    void GameStatePlay::LoadEnemies()
    {
        auto rs = XYZEngine::ResourceSystem::Instance();
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        
        // Load enemy animations
        // UP
        rs->LoadTexture("e_up_idle", "Resources/Textures/Enemy/enemy_up_idle.png", false);
        rs->LoadTexture("e_up_1", "Resources/Textures/Enemy/enemy_up_walk_1.png", false);
        rs->LoadTexture("e_up_2", "Resources/Textures/Enemy/enemy_up_walk_2.png", false);
        enemyWalkAnimations[0].frames = {
            rs->GetTextureShared("e_up_idle"),
            rs->GetTextureShared("e_up_1"),
            rs->GetTextureShared("e_up_2")
        };
        
        // DOWN
        rs->LoadTexture("e_down_idle", "Resources/Textures/Enemy/enemy_down_idle.png", false);
        rs->LoadTexture("e_down_1", "Resources/Textures/Enemy/enemy_down_walk_1.png", false);
        rs->LoadTexture("e_down_2", "Resources/Textures/Enemy/enemy_down_walk_2.png", false);
        enemyWalkAnimations[1].frames = {
            rs->GetTextureShared("e_down_idle"),
            rs->GetTextureShared("e_down_1"),
            rs->GetTextureShared("e_down_2")
        };
        
        // LEFT
        rs->LoadTexture("e_left_idle", "Resources/Textures/Enemy/enemy_left_idle.png", false);
        rs->LoadTexture("e_left_1", "Resources/Textures/Enemy/enemy_left_walk_1.png", false);
        rs->LoadTexture("e_left_2", "Resources/Textures/Enemy/enemy_left_walk_2.png", false);
        enemyWalkAnimations[2].frames = {
            rs->GetTextureShared("e_left_idle"),
            rs->GetTextureShared("e_left_1"),
            rs->GetTextureShared("e_left_2")
        };
        
        // RIGHT
        rs->LoadTexture("e_right_idle", "Resources/Textures/Enemy/enemy_right_idle.png", false);
        rs->LoadTexture("e_right_1", "Resources/Textures/Enemy/enemy_right_walk_1.png", false);
        rs->LoadTexture("e_right_2", "Resources/Textures/Enemy/enemy_right_walk_2.png", false);
        enemyWalkAnimations[3].frames = {
            rs->GetTextureShared("e_right_idle"),
            rs->GetTextureShared("e_right_1"),
            rs->GetTextureShared("e_right_2")
        };
        
        // Load enemy ATTACK animations
        // UP attack
        rs->LoadTexture("e_up_atk1", "Resources/Textures/Enemy/enemy_up_attack_1.png", false);
        rs->LoadTexture("e_up_atk2", "Resources/Textures/Enemy/enemy_up_attack_2.png", false);
        enemyAttackAnimations[0].frames = {
            rs->GetTextureShared("e_up_atk1"),
            rs->GetTextureShared("e_up_atk2")
        };
        
        // DOWN attack
        rs->LoadTexture("e_down_atk1", "Resources/Textures/Enemy/enemy_down_attack_1.png", false);
        rs->LoadTexture("e_down_atk2", "Resources/Textures/Enemy/enemy_down_attack_2.png", false);
        enemyAttackAnimations[1].frames = {
            rs->GetTextureShared("e_down_atk1"),
            rs->GetTextureShared("e_down_atk2")
        };
        
        // LEFT attack
        rs->LoadTexture("e_left_atk1", "Resources/Textures/Enemy/enemy_left_attack_1.png", false);
        rs->LoadTexture("e_left_atk2", "Resources/Textures/Enemy/enemy_left_attack_2.png", false);
        enemyAttackAnimations[2].frames = {
            rs->GetTextureShared("e_left_atk1"),
            rs->GetTextureShared("e_left_atk2")
        };
        
        // RIGHT attack
        rs->LoadTexture("e_right_atk1", "Resources/Textures/Enemy/enemy_right_attack_1.png", false);
        rs->LoadTexture("e_right_atk2", "Resources/Textures/Enemy/enemy_right_attack_2.png", false);
        enemyAttackAnimations[3].frames = {
            rs->GetTextureShared("e_right_atk1"),
            rs->GetTextureShared("e_right_atk2")
        };
        
        // DEATH animation (3 frames) - load if files exist
        rs->LoadTexture("e_die_1", "Resources/Textures/Enemy/enemy_die_1.png", false);
        rs->LoadTexture("e_die_2", "Resources/Textures/Enemy/enemy_die_2.png", false);
        rs->LoadTexture("e_die_3", "Resources/Textures/Enemy/enemy_die_3.png", false);
        
        // Check if death textures loaded successfully
        if (rs->GetTextureShared("e_die_1") && rs->GetTextureShared("e_die_2") && rs->GetTextureShared("e_die_3"))
        {
            enemyDeathAnim.frames = {
                rs->GetTextureShared("e_die_1"),
                rs->GetTextureShared("e_die_2"),
                rs->GetTextureShared("e_die_3")
            };
            XYZEngine::LOG_INFO("Enemy death animation loaded", "GAME");
        }
        else
        {
            XYZEngine::LOG_WARNING("Enemy death animation textures not found - death animation disabled", "GAME");
        }
        
        // === RANDOM ENEMY SPAWNING ===
        // Generate random number of enemies based on current level
        int numEnemies;
        if (currentLevel == 1)
        {
            numEnemies = random<int>(7, 10);  // Level 1: 7-10 enemies
        }
        else if (currentLevel == 2)
        {
            numEnemies = random<int>(11, 15); // Level 2: 11-15 enemies
        }
        else
        {
            numEnemies = random<int>(15, 20); // Level 2+: 15-20 enemies
        }
        XYZEngine::LOG_INFO("Spawning " + std::to_string(numEnemies) + " enemies randomly on level " + std::to_string(currentLevel), "GAME");
        
        // Get map dimensions
        int mapWidth = levelSystem->GetLevelWidth();
        int mapHeight = levelSystem->GetLevelHeight();
        
        // Get player grid position
        sf::Vector2i playerGrid = levelSystem->WorldToGrid(playerPosition.x, playerPosition.y);
        
        // Minimum distance from player (outside vision radius)
        float minDistanceFromPlayer = 5.0f; // 5 tiles away from player
        
        // Try to spawn enemies
        int spawnAttempts = 0;
        int maxAttempts = 1000; // Prevent infinite loop
        
        while (enemies.size() < static_cast<size_t>(numEnemies) && spawnAttempts < maxAttempts)
        {
            spawnAttempts++;
            
            // Generate random position
            int randomX = random<int>(0, mapWidth - 1);
            int randomY = random<int>(0, mapHeight - 1);
            
            // Check if position is walkable
            if (!levelSystem->IsWalkable(randomX, randomY))
                continue;
            
            // Check if position is blocked by decoration
            sf::Vector2f worldPos = levelSystem->GridToWorld(randomX, randomY);
            if (IsPositionBlockedByDecoration(worldPos))
                continue;
            
            // Calculate distance from player
            float distX = static_cast<float>(randomX - playerGrid.x);
            float distY = static_cast<float>(randomY - playerGrid.y);
            float distance = std::sqrt(distX * distX + distY * distY);
            
            // Check if far enough from player
            if (distance < minDistanceFromPlayer)
                continue;
            
            // Check if not too close to other enemies (optional - prevents clustering)
            bool tooCloseToOther = false;
            for (const auto& existingEnemy : enemies)
            {
                sf::Vector2i existingGrid = levelSystem->WorldToGrid(existingEnemy.position.x, existingEnemy.position.y);
                float enemyDistX = static_cast<float>(randomX - existingGrid.x);
                float enemyDistY = static_cast<float>(randomY - existingGrid.y);
                float enemyDist = std::sqrt(enemyDistX * enemyDistX + enemyDistY * enemyDistY);
                
                if (enemyDist < 2.0f) // At least 2 tiles apart
                {
                    tooCloseToOther = true;
                    break;
                }
            }
            
            if (tooCloseToOther)
                continue;
            
            // Valid position - spawn enemy here!
            Enemy enemy;
            enemy.direction = random<int>(0, 3); // Random facing direction
            enemy.position = levelSystem->GridToWorld(randomX, randomY);
            enemy.homePosition = enemy.position; // Save starting position
            enemy.sprite.setTexture(*enemyWalkAnimations[enemy.direction].frames[0]); // Set initial texture
            enemy.hp = GameBalance::ENEMY_BASE_HP; // Enemy health (+50% from original 50)
            enemy.maxHp = GameBalance::ENEMY_BASE_HP;
            enemy.isDead = false;
            enemy.isAttacking = false;
            enemy.attackAnimTimer = 0.f;
            enemy.attackFrame = 0;
            enemy.attackCooldown = 0.f; // Individual attack cooldown
            enemy.isPlayingDeathAnim = false;
            enemy.deathAnimTimer = 0.f;
            enemy.deathFrame = 0;
            // AI chase
            enemy.isChasing = false;
            enemy.chaseTimer = 0.f;
            // Walk animation
            enemy.isMoving = false;
            enemy.walkAnimTimer = 0.f;
            enemy.walkFrame = 0;
            // Spotted state
            enemy.hasBeenSpotted = false; // Not seen by player yet
            
            // Check texture size and set origin/scale accordingly
            sf::Vector2u texSize = enemyWalkAnimations[enemy.direction].frames[0]->getSize();
            if (texSize.x == 32 && texSize.y == 32)
            {
                // 32x32 sprites - scale to match 64x64 grid
                enemy.sprite.setOrigin(16.f, 16.f);
                enemy.sprite.setScale(2.f, 2.f);
            }
            else
            {
                // 64x64 sprites - use as is
                enemy.sprite.setOrigin(32.f, 32.f);
                enemy.sprite.setScale(1.f, 1.f);
            }
            
            enemy.sprite.setPosition(enemy.position);
            enemies.push_back(enemy);
            
            XYZEngine::LOG_INFO("Enemy #" + std::to_string(enemies.size()) + " spawned at (" + 
                               std::to_string(randomX) + ", " + std::to_string(randomY) + ")", "SPAWN");
        }
        
        XYZEngine::LOG_INFO("Random enemy spawning complete: " + std::to_string(enemies.size()) + " enemies", "GAME");
    }

    void GameStatePlay::LoadItems()
    {
        auto rs = XYZEngine::ResourceSystem::Instance();
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        
        // Load item textures
        rs->LoadTexture("potion_health", "Resources/Textures/Items/Potions/potion_health.png", false);
        rs->LoadTexture("key_gold", "Resources/Textures/Items/Keys/key_gold.png", false);
        rs->LoadTexture("key_blue", "Resources/Textures/Items/Keys/key_blue.png", false);
        rs->LoadTexture("armor_shield", "Resources/Textures/Items/Equipment/armor_shield.png", false);
        rs->LoadTexture("gene_seed", "Resources/Textures/Items/Keys/gene_seed.png", false); // Gene seed is in Keys folder
        
        // Place items based on current level
        if (currentLevel == 1)
        {
            // Level 1: Берем позиции предметов из карты (символы A, K, I)
            
            // Armor (A)
            sf::Vector2i armorPos = levelSystem->GetArmorSpawnPosition();
            if (armorPos.x >= 0 && armorPos.y >= 0)
            {
                Item armor;
                armor.type = "armor_shield";
                armor.position = levelSystem->GridToWorld(armorPos.x, armorPos.y);
                armor.sprite.setTexture(*rs->GetTextureShared("armor_shield"));
                armor.sprite.setOrigin(32.f, 32.f);
                armor.sprite.setPosition(armor.position);
                items.push_back(armor);
            }
            
            // Blue Key (K) - spawns on every level
            sf::Vector2i keyPos = levelSystem->GetKeySpawnPosition();
            if (keyPos.x >= 0 && keyPos.y >= 0)
            {
                const sf::Texture* blueKeyTexture = rs->GetTextureShared("key_blue");
                if (blueKeyTexture)
                {
                    Item blueKey;
                    blueKey.type = "key_blue";
                    blueKey.position = levelSystem->GridToWorld(keyPos.x, keyPos.y);
                    blueKey.sprite.setTexture(*blueKeyTexture);
                    blueKey.sprite.setOrigin(32.f, 32.f);
                    blueKey.sprite.setPosition(blueKey.position);
                    items.push_back(blueKey);
                    XYZEngine::LOG_INFO("Blue Key placed in Room 3", "GAME");
                }
            }
            
            // Gene Seed - Inside blue door room (small room behind blue door)
            // Place it FIRST so it's visible
            const sf::Texture* geneSeedTexture = rs->GetTextureShared("gene_seed");
            if (geneSeedTexture)
            {
                Item geneSeed;
                geneSeed.type = "gene_seed";
                geneSeed.position = levelSystem->GridToWorld(31, 9); // Inside the small room (center of 3x3 room)
                geneSeed.sprite.setTexture(*geneSeedTexture);
                geneSeed.sprite.setOrigin(32.f, 32.f);
                geneSeed.sprite.setPosition(geneSeed.position);
                items.push_back(geneSeed);
                XYZEngine::LOG_INFO("Gene Seed placed inside blue door room at (31, 9)", "GAME");
            }
            else
            {
                XYZEngine::LOG_WARNING("Gene Seed texture not found - skipping", "GAME");
            }
            
            // Potion - randomly placed in one of 3 rooms (avoiding gene seed position)
            const sf::Texture* potionTexture = rs->GetTextureShared("potion_health");
            if (potionTexture)
            {
                // Define possible positions for each room (inside walkable areas, avoiding idols and gene seed)
                // Idol 1 at (3, 5) in room 1, Idol 2 at (28, 5) in room 2, Gene Seed at (31, 9)
                std::vector<sf::Vector2i> room1Positions = {
                    sf::Vector2i(6, 3), sf::Vector2i(8, 3),   // Top area (avoiding drop_pods at 9,4)
                    sf::Vector2i(6, 6), sf::Vector2i(9, 7),   // Bottom area (avoiding idol at 3, 5)
                    sf::Vector2i(10, 4)                       // Right side near door
                };
                std::vector<sf::Vector2i> room2Positions = {
                    sf::Vector2i(23, 3), sf::Vector2i(26, 3),  // Top area (avoiding idol at 28, 5)
                    sf::Vector2i(23, 8), sf::Vector2i(26, 10), // Bottom area (avoiding gene seed at 31, 9)
                    sf::Vector2i(33, 6), sf::Vector2i(33, 11)  // Right side away from idol and gene seed
                };
                std::vector<sf::Vector2i> room3Positions = {
                    sf::Vector2i(22, 21), sf::Vector2i(25, 21), sf::Vector2i(28, 21),
                    sf::Vector2i(22, 23), sf::Vector2i(28, 23)
                };
                
                // Randomly choose a room (1, 2, or 3)
                int randomRoom = random<int>(1, 3);
                std::vector<sf::Vector2i> selectedRoomPositions;
                
                if (randomRoom == 1) {
                    selectedRoomPositions = room1Positions;
                } else if (randomRoom == 2) {
                    selectedRoomPositions = room2Positions;
                } else {
                    selectedRoomPositions = room3Positions;
                }
                
                // Randomly choose a position within the selected room
                int randomIndex = random<int>(0, static_cast<int>(selectedRoomPositions.size()) - 1);
                sf::Vector2i potionGridPos = selectedRoomPositions[randomIndex];
                
                Item potion;
                potion.type = "potion_health";
                potion.position = levelSystem->GridToWorld(potionGridPos.x, potionGridPos.y);
                potion.sprite.setTexture(*potionTexture);
                potion.sprite.setOrigin(32.f, 32.f);
                potion.sprite.setPosition(potion.position);
                items.push_back(potion);
                
                XYZEngine::LOG_INFO("Health potion placed in room " + std::to_string(randomRoom) + " at (" + std::to_string(potionGridPos.x) + ", " + std::to_string(potionGridPos.y) + ")", "GAME");
            }
        }
        else if (currentLevel == 2)
        {
            // Level 2: 4 rooms layout
            
            // Gene Seed - Inside blue door room (Room 1, top left)
            const sf::Texture* geneSeedTexture = rs->GetTextureShared("gene_seed");
            if (geneSeedTexture)
            {
                Item geneSeed;
                geneSeed.type = "gene_seed";
                geneSeed.position = levelSystem->GridToWorld(6, 2); // Inside small room behind blue door
                geneSeed.sprite.setTexture(*geneSeedTexture);
                geneSeed.sprite.setOrigin(32.f, 32.f);
                geneSeed.sprite.setPosition(geneSeed.position);
                items.push_back(geneSeed);
                XYZEngine::LOG_INFO("Gene Seed placed at (6, 2)", "GAME");
            }
            
            // Blue Key - Room 4 (top right) - spawns on every level
            const sf::Texture* blueKeyTexture = rs->GetTextureShared("key_blue");
            if (blueKeyTexture)
            {
                Item blueKey;
                blueKey.type = "key_blue";
                blueKey.position = levelSystem->GridToWorld(28, 5); // Room 4
                blueKey.sprite.setTexture(*blueKeyTexture);
                blueKey.sprite.setOrigin(32.f, 32.f);
                blueKey.sprite.setPosition(blueKey.position);
                items.push_back(blueKey);
                XYZEngine::LOG_INFO("Blue Key placed at (28, 5)", "GAME");
            }
            
            // Armor Shield - random placement
            const sf::Texture* armorTexture = rs->GetTextureShared("armor_shield");
            if (armorTexture)
            {
                std::vector<sf::Vector2i> armorPositions = {
                    sf::Vector2i(3, 13),   // Room 2 left
                    sf::Vector2i(10, 13),  // Room 2 right
                    sf::Vector2i(25, 16),  // Room 3 left
                    sf::Vector2i(30, 17)   // Room 3 right
                };
                
                if (!armorPositions.empty())
                {
                    int randomIndex = random<int>(0, static_cast<int>(armorPositions.size()) - 1);
                    
                    Item armor;
                    armor.type = "armor_shield";
                    armor.position = levelSystem->GridToWorld(armorPositions[randomIndex].x, armorPositions[randomIndex].y);
                    armor.sprite.setTexture(*armorTexture);
                    armor.sprite.setOrigin(32.f, 32.f);
                    armor.sprite.setPosition(armor.position);
                    items.push_back(armor);
                    XYZEngine::LOG_INFO("Armor placed at (" + std::to_string(armorPositions[randomIndex].x) + ", " + std::to_string(armorPositions[randomIndex].y) + ")", "GAME");
                }
            }
            
            // Health Potions - 2 random placements
            const sf::Texture* potionTexture = rs->GetTextureShared("potion_health");
            if (potionTexture)
            {
                std::vector<sf::Vector2i> potionPositions = {
                    sf::Vector2i(3, 4),    // Room 1
                    sf::Vector2i(10, 5),   // Room 1
                    sf::Vector2i(3, 14),   // Room 2
                    sf::Vector2i(10, 16),  // Room 2
                    sf::Vector2i(25, 16),  // Room 3
                    sf::Vector2i(30, 18),  // Room 3
                    sf::Vector2i(28, 5),   // Room 4
                    sf::Vector2i(32, 6)    // Room 4
                };
                
                // Pick 2 random unique positions
                int numPotions = std::min(2, static_cast<int>(potionPositions.size()));
                std::vector<int> usedIndices;
                
                for (int i = 0; i < numPotions && i < static_cast<int>(potionPositions.size()); i++)
                {
                    int randomIndex;
                    bool isUnique;
                    int attempts = 0;
                    
                    do {
                        if (attempts++ > 100) break; // Safety check
                        randomIndex = random<int>(0, static_cast<int>(potionPositions.size()) - 1);
                        isUnique = (std::find(usedIndices.begin(), usedIndices.end(), randomIndex) == usedIndices.end());
                    } while (!isUnique);
                    
                    if (isUnique)
                    {
                        usedIndices.push_back(randomIndex);
                        
                        Item potion;
                        potion.type = "potion_health";
                        potion.position = levelSystem->GridToWorld(potionPositions[randomIndex].x, potionPositions[randomIndex].y);
                        potion.sprite.setTexture(*potionTexture);
                        potion.sprite.setOrigin(32.f, 32.f);
                        potion.sprite.setPosition(potion.position);
                        items.push_back(potion);
                        XYZEngine::LOG_INFO("Potion placed at (" + std::to_string(potionPositions[randomIndex].x) + ", " + std::to_string(potionPositions[randomIndex].y) + ")", "GAME");
                    }
                }
            }
        }
        
        XYZEngine::LOG_INFO("Items loaded for level " + std::to_string(currentLevel), "GAME");
    }

    void GameStatePlay::LoadDecorations()
    {
        auto rs = XYZEngine::ResourceSystem::Instance();
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        
        // Clear previous decorations
        decorations.clear();
        
        // Load decoration textures
        rs->LoadTexture("idol", "Resources/Textures/Items/Decor/idol.png", false);
        rs->LoadTexture("drop_pods", "Resources/Textures/Items/Decor/Drop_Pods.png", false);
        rs->LoadTexture("panzer", "Resources/Textures/Items/Decor/panzer.png", false);
        rs->LoadTexture("machinegun", "Resources/Textures/Items/Decor/machinegun.png", false);
        rs->LoadTexture("wall_2", "Resources/Textures/Items/Decor/wall (2).png", false);
        rs->LoadTexture("F0", "Resources/Textures/Tiles/Walls/F0.png", false);
        
        // Check if textures loaded successfully
        const sf::Texture* idolTexture = rs->GetTextureShared("idol");
        const sf::Texture* dropPodsTexture = rs->GetTextureShared("drop_pods");
        const sf::Texture* panzerTexture = rs->GetTextureShared("panzer");
        const sf::Texture* machinegunTexture = rs->GetTextureShared("machinegun");
        const sf::Texture* wall2Texture = rs->GetTextureShared("wall_2");
        const sf::Texture* F0Texture = rs->GetTextureShared("F0");
        if (!idolTexture || !dropPodsTexture || !panzerTexture || !machinegunTexture || !wall2Texture)
        {
            XYZEngine::LOG_WARNING("Decoration textures not found - skipping decorations", "GAME");
            return;
        }
        
        // Place decorations based on current level
        if (currentLevel == 1)
        {
            // Level 1: Place a couple of idols
            
            // Wall (2) - first room (left room where player starts)
            Decoration wall2;
            wall2.type = "wall_2";
            wall2.position = levelSystem->GridToWorld(3, 5); // Center of room 1
            wall2.sprite.setTexture(*wall2Texture);
            wall2.sprite.setOrigin(64.f, 64.f); // Center for 128x128 sprite
            wall2.sprite.setPosition(wall2.position);
            decorations.push_back(wall2);
            
            // Idol 2 - center of second room (right large room)
            Decoration idol2;
            idol2.type = "idol";
            idol2.position = levelSystem->GridToWorld(28, 5); // Center of room 2
            idol2.sprite.setTexture(*idolTexture);
            idol2.sprite.setOrigin(128.f, 128.f); // Center for 256x256 sprite
            idol2.sprite.setPosition(idol2.position);
            decorations.push_back(idol2);
            
            // Drop Pods - to the right of player in first room
            Decoration dropPods;
            dropPods.type = "drop_pods";
            dropPods.position = levelSystem->GridToWorld(9, 5); // Right of player, slightly lower
            dropPods.sprite.setTexture(*dropPodsTexture);
            dropPods.sprite.setOrigin(128.f, 128.f); // Center for 256x256 sprite
            dropPods.sprite.setPosition(dropPods.position);
            decorations.push_back(dropPods);
            
            // Also add panzer in third room (where exit is)
            // Third room is at the bottom of the map
            Decoration panzer;
            panzer.type = "panzer";
            panzer.position = levelSystem->GridToWorld(25, 22); // Right side of third room, near exit door
            panzer.sprite.setTexture(*panzerTexture);
            panzer.sprite.setOrigin(64.f, 64.f); // Center for 128x128 sprite
            panzer.sprite.setPosition(panzer.position);
            decorations.push_back(panzer);
            
            // Add one machinegun in corridor between rooms 2 and 3
            // Position it in the corridor at row 15, column 25
            Decoration machinegun1;
            machinegun1.type = "machinegun";
            machinegun1.position = levelSystem->GridToWorld(25, 15); // Column 25, row 15
            machinegun1.sprite.setTexture(*machinegunTexture);
            machinegun1.sprite.setOrigin(32.f, 32.f); // Center for 64x64 sprite
            machinegun1.sprite.setPosition(machinegun1.position);
            decorations.push_back(machinegun1);
            
            XYZEngine::LOG_INFO("Decorations loaded: " + std::to_string(decorations.size()) + " objects", "GAME");
        }
        else if (currentLevel == 2)
        {
            // Level 2: Place machinegun, panzer, and wall decorations
            
            // Machinegun 1 - upper left area (row 5, col 12)
            Decoration machinegun1;
            machinegun1.type = "machinegun";
            machinegun1.position = levelSystem->GridToWorld(12, 4); // Row 5 = index 4, Col 13 = index 12
            machinegun1.sprite.setTexture(*machinegunTexture);
            machinegun1.sprite.setOrigin(32.f, 32.f); // Center for 64x64 sprite
            machinegun1.sprite.setPosition(machinegun1.position);
            decorations.push_back(machinegun1);
            
            // Machinegun 2 - center area (row 15, col 27)
            Decoration machinegun2;
            machinegun2.type = "machinegun";
            machinegun2.position = levelSystem->GridToWorld(27, 14); // Row 15 = index 14, Col 28 = index 27
            machinegun2.sprite.setTexture(*machinegunTexture);
            machinegun2.sprite.setOrigin(32.f, 32.f); // Center for 64x64 sprite
            machinegun2.sprite.setPosition(machinegun2.position);
            decorations.push_back(machinegun2);
            
            // Panzer 1 - left area (row 13, col 14)
            Decoration panzer1;
            panzer1.type = "panzer";
            panzer1.position = levelSystem->GridToWorld(14, 12); // Row 13 = index 12, Col 15 = index 14
            panzer1.sprite.setTexture(*panzerTexture);
            panzer1.sprite.setOrigin(64.f, 64.f); // Center for 128x128 sprite
            panzer1.sprite.setPosition(panzer1.position);
            decorations.push_back(panzer1);
            
            // Panzer 2 - upper right room (row 6, col 24) - shifted left from key position
            Decoration panzer2;
            panzer2.type = "panzer";
            panzer2.position = levelSystem->GridToWorld(24, 5); // Row 6 = index 5, Col 25 = index 24
            panzer2.sprite.setTexture(*panzerTexture);
            panzer2.sprite.setOrigin(64.f, 64.f); // Center for 128x128 sprite
            panzer2.sprite.setPosition(panzer2.position);
            decorations.push_back(panzer2);
            
            // Wall (2) 1 - upper left room (row 2, col 3)
            Decoration wall1;
            wall1.type = "wall_2";
            wall1.position = levelSystem->GridToWorld(3, 1); // Row 2 = index 1, Col 4 = index 3
            wall1.sprite.setTexture(*wall2Texture);
            wall1.sprite.setOrigin(64.f, 64.f); // Center for 128x128 sprite
            wall1.sprite.setPosition(wall1.position);
            decorations.push_back(wall1);
            
            // Wall (2) 2 - left center room (row 12, col 3)
            Decoration wall2;
            wall2.type = "wall_2";
            wall2.position = levelSystem->GridToWorld(3, 11); // Row 12 = index 11, Col 4 = index 3
            wall2.sprite.setTexture(*wall2Texture);
            wall2.sprite.setOrigin(64.f, 64.f); // Center for 128x128 sprite
            wall2.sprite.setPosition(wall2.position);
            decorations.push_back(wall2);
            
            // Wall (2) 3 - right lower room (row 14, col 32)
            Decoration wall3;
            wall3.type = "wall_2";
            wall3.position = levelSystem->GridToWorld(32, 13); // Row 14 = index 13, Col 33 = index 32
            wall3.sprite.setTexture(*wall2Texture);
            wall3.sprite.setOrigin(64.f, 64.f); // Center for 128x128 sprite
            wall3.sprite.setPosition(wall3.position);
            decorations.push_back(wall3);
            
            // F0 decoration - bottom corridor (row 20, col 31 where L is marked)
            if (F0Texture)
            {
                Decoration F0;
                F0.type = "F0";
                F0.position = levelSystem->GridToWorld(31, 19); // Row 20 = index 19, Col 31 = index 31
                F0.sprite.setTexture(*F0Texture);
                // Check texture size to set proper origin
                sf::Vector2u texSize = F0Texture->getSize();
                F0.sprite.setOrigin(texSize.x / 2.f, texSize.y / 2.f); // Center origin
                F0.sprite.setPosition(F0.position);
                decorations.push_back(F0);
            }
            
            XYZEngine::LOG_INFO("Level 2 decorations loaded: " + std::to_string(decorations.size()) + " objects", "GAME");
        }
        else
        {
            XYZEngine::LOG_INFO("No decorations for level " + std::to_string(currentLevel), "GAME");
        }
    }

    void GameStatePlay::HandleWindowEvent(const sf::Event& event)
    {
        // Handle level up menu first (highest priority)
        if (isLevelUpMenuOpen)
        {
            // Keyboard controls
            if (event.type == sf::Event::KeyPressed)
            {
                if (event.key.code == sf::Keyboard::Enter)
                {
                    ApplyLevelUpChoice(levelUpSelectedOption);
                    PlaySound("ESC");
                }
            }
            // Mouse controls
            else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left && windowPtr)
            {
                // Convert mouse position to world coordinates
                sf::Vector2i mousePixel(event.mouseButton.x, event.mouseButton.y);
                sf::Vector2f mouseWorld = windowPtr->mapPixelToCoords(mousePixel, cameraView);
                
                // Calculate option positions (same as in DrawLevelUpMenu)
                float optionY = playerPosition.y - 20.f;
                float optionSpacing = 40.f;
                
                // Check which option was clicked
                for (int i = 0; i < 3; i++)
                {
                    float optionCenterY = optionY + i * optionSpacing + 14.f; // 14 = half of text height approx
                    float distance = std::abs(mouseWorld.y - optionCenterY);
                    
                    // If clicked near this option (within 20 pixels vertically)
                    if (distance < 20.f && std::abs(mouseWorld.x - playerPosition.x) < 150.f)
                    {
                        ApplyLevelUpChoice(i);
                        PlaySound("ESC");
                        break;
                    }
                }
            }
            return; // Don't process other events when level up menu is open
        }
        
        if (event.type == sf::Event::KeyPressed)
        {
            if (event.key.code == sf::Keyboard::Escape)
            {
                // Close inventory first if open
                if (isInventoryOpen)
                {
                    isInventoryOpen = false;
                    PlaySound("inventory");
                    XYZEngine::LOG_INFO("Inventory closed", "UI");
                }
                else
                {
                    // Open pause menu (NOT exclusively visible - game is visible behind)
                    XYZEngine::LOG_INFO("ESC pressed - opening pause menu", "GAME");
                    Application::Instance().GetGame().PushState(GameStateType::Pause, false);
                }
            }
            else if (event.key.code == sf::Keyboard::Space)
            {
                // Start attack
                if (!isAttacking)
                {
                    StartAttack();
                }
            }
            else if (event.key.code == sf::Keyboard::E)
            {
                // Interact with door
                CheckDoorInteraction();
            }
            else if (event.key.code == sf::Keyboard::I)
            {
                // Toggle inventory
                isInventoryOpen = !isInventoryOpen;
                PlaySound("inventory");
                if (isInventoryOpen)
                {
                    UpdateInventorySlots();
                    XYZEngine::LOG_INFO("Inventory opened", "UI");
                }
                else
                {
                    XYZEngine::LOG_INFO("Inventory closed", "UI");
                }
            }
        }
        
        // Mouse click in inventory
        if (isInventoryOpen && event.type == sf::Event::MouseButtonPressed)
        {
            if (event.mouseButton.button == sf::Mouse::Left && windowPtr)
            {
                // Convert mouse position to world coordinates
                sf::Vector2i mousePixel(event.mouseButton.x, event.mouseButton.y);
                sf::Vector2f mouseWorld = windowPtr->mapPixelToCoords(mousePixel, cameraView);
                
                // Check which slot was clicked
                for (int i = 0; i < 6; i++)
                {
                    if (inventorySlots[i].bounds.contains(mouseWorld))
                    {
                        // Clicked on slot i
                        XYZEngine::LOG_INFO("Clicked inventory slot " + std::to_string(i), "UI");
                        UseInventoryItem(i);
                        break;
                    }
                }
            }
        }
    }

    bool GameStatePlay::HasKey(const std::string& keyType) const
    {
        return HasItem(keyType);
    }
    
    // ===== INVENTORY HELPER FUNCTIONS =====
    
    bool GameStatePlay::HasItem(const std::string& itemType) const
    {
        return std::find(inventory.begin(), inventory.end(), itemType) != inventory.end();
    }
    
    void GameStatePlay::AddItem(const std::string& itemType)
    {
        inventory.push_back(itemType);
        XYZEngine::LOG_INFO("Added item to inventory: " + itemType, "INVENTORY");
    }
    
    bool GameStatePlay::RemoveItem(const std::string& itemType)
    {
        auto it = std::find(inventory.begin(), inventory.end(), itemType);
        if (it != inventory.end())
        {
            inventory.erase(it);
            XYZEngine::LOG_INFO("Removed item from inventory: " + itemType, "INVENTORY");
            return true;
        }
        return false;
    }

    void GameStatePlay::CheckDoorInteraction()
    {
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        sf::Vector2i playerGrid = levelSystem->WorldToGrid(playerPosition.x, playerPosition.y);
        
        // Check adjacent tiles (up, down, left, right)
        const int dx[] = {0, 0, -1, 1};
        const int dy[] = {-1, 1, 0, 0};
        
        for (int i = 0; i < 4; ++i)
        {
            int checkX = playerGrid.x + dx[i];
            int checkY = playerGrid.y + dy[i];
            
            // Check if this tile is a closed door
            if (levelSystem->IsDoor(checkX, checkY) && levelSystem->IsDoorClosed(checkX, checkY))
            {
                // Found a closed door nearby - check what type
                XYZEngine::DoorType doorType = levelSystem->GetDoorType(checkX, checkY);
                
                if (doorType == XYZEngine::DoorType::Gold || doorType == XYZEngine::DoorType::Exit)
                {
                    // Gold door or Exit door - needs gold key
                    if (HasKey("key_gold"))
                    {
                        // Open the door!
                        levelSystem->OpenDoor(checkX, checkY);
                        PlaySound("Door_open");
                        
                        // Remove gold key from inventory (it's consumed)
                        if (RemoveItem("key_gold"))
                        {
                            XYZEngine::LOG_INFO("Gold key consumed!", "DOOR");
                            
                            // Update inventory UI
                            UpdateInventorySlots();
                        }
                        
                        XYZEngine::LOG_INFO("Gold door opened!", "DOOR");
                        return;
                    }
                    else
                    {
                        PlaySound("No_key");
                        XYZEngine::LOG_INFO("Door is locked! Need a golden key.", "DOOR");
                        return;
                    }
                }
                else if (doorType == XYZEngine::DoorType::Blue)
                {
                    // Blue door - needs blue key
                    if (HasKey("key_blue"))
                    {
                        // Open the door!
                        levelSystem->OpenDoor(checkX, checkY);
                        PlaySound("Door_open");
                        
                        // Remove blue key from inventory (it's consumed)
                        if (RemoveItem("key_blue"))
                        {
                            XYZEngine::LOG_INFO("Blue key consumed!", "DOOR");
                            
                            // Update inventory UI if open
                            if (isInventoryOpen)
                            {
                                UpdateInventorySlots();
                            }
                        }
                        
                        XYZEngine::LOG_INFO("Blue door opened!", "DOOR");
                        return;
                    }
                    else
                    {
                        PlaySound("No_key");
                        XYZEngine::LOG_INFO("Door is locked! Need a blue key.", "DOOR");
                        return;
                    }
                }
            }
        }
        
        XYZEngine::LOG_INFO("No door nearby", "DOOR");
    }

    void GameStatePlay::Update(float timeDelta)
    {
        // Update camera to follow player
        cameraView.setCenter(playerPosition);
        
        // Update camera shake effect
        if (isCameraShaking)
        {
            cameraShakeTimer += timeDelta;
            
            if (cameraShakeTimer >= cameraShakeDuration)
            {
                // Shake finished - restore original position
                isCameraShaking = false;
                cameraView.setCenter(cameraOriginalCenter);
            }
            else
            {
                // Apply random shake offset
                float progress = cameraShakeTimer / cameraShakeDuration;
                float currentIntensity = cameraShakeIntensity * (1.f - progress); // Decay over time
                
                float offsetX = ((std::rand() % 200 - 100) / 100.f) * currentIntensity;
                float offsetY = ((std::rand() % 200 - 100) / 100.f) * currentIntensity;
                
                cameraView.setCenter(cameraOriginalCenter.x + offsetX, cameraOriginalCenter.y + offsetY);
            }
        }
        
        // Update damage flash effect
        if (showDamageFlash)
        {
            damageFlashTimer += timeDelta;
            
            if (damageFlashTimer >= damageFlashDuration)
            {
                showDamageFlash = false;
                damageFlashTimer = 0.f;
            }
        }
        
        // If level up menu is open, pause game updates but track mouse hover
        if (isLevelUpMenuOpen)
        {
            // Track mouse position for hover effect
            if (windowPtr)
            {
                sf::Vector2i mousePixel = sf::Mouse::getPosition(*windowPtr);
                sf::Vector2f mouseWorld = windowPtr->mapPixelToCoords(mousePixel, cameraView);
                
                // Calculate option positions (same as in DrawLevelUpMenu)
                float optionY = playerPosition.y - 20.f;
                float optionSpacing = 40.f;
                
                // Check which option is being hovered
                int hoveredOption = -1;
                for (int i = 0; i < 3; i++)
                {
                    float optionCenterY = optionY + i * optionSpacing + 14.f; // 14 = half of text height approx
                    float distance = std::abs(mouseWorld.y - optionCenterY);
                    
                    // If mouse is near this option (within 20 pixels vertically)
                    if (distance < 20.f && std::abs(mouseWorld.x - playerPosition.x) < 150.f)
                    {
                        hoveredOption = i;
                        break;
                    }
                }
                
                // Update selected option if hovering
                if (hoveredOption != -1 && hoveredOption != levelUpSelectedOption)
                {
                    levelUpSelectedOption = hoveredOption;
                    PlaySound("switch_sound");
                }
            }
            
            return; // Don't update game while choosing upgrade
        }
        
        // Update Fog of War based on player position
        UpdateFogOfWar();
        
        // Update dialogue box
        if (playerDialogue.isActive)
        {
            playerDialogue.lifetime -= timeDelta;
            if (playerDialogue.lifetime <= 0.f)
            {
                playerDialogue.isActive = false;
                XYZEngine::LOG_INFO("Dialogue expired", "UI");
            }
        }
        
        // Update floating texts
        for (auto it = floatingTexts.begin(); it != floatingTexts.end(); )
        {
            it->lifetime -= timeDelta;
            it->position.y -= 30.f * timeDelta; // Float upward
            
            if (it->lifetime <= 0.f)
            {
                it = floatingTexts.erase(it); // Remove expired text
            }
            else
            {
                ++it;
            }
        }
        
        // If player is dead, play death animation and stop
        if (playerIsDead)
        {
            if (isPlayingDeathAnim)
            {
                deathAnimTimer += timeDelta;
                const float deathFrameTime = 0.3f; // Slower animation for dramatic effect
                
                if (deathAnimTimer >= deathFrameTime)
                {
                    deathAnimTimer = 0.f;
                    deathFrame++;
                    
                    if (deathFrame >= static_cast<int>(playerDeathAnim.frames.size()))
                    {
                        // Death animation finished
                        isPlayingDeathAnim = false;
                        XYZEngine::LOG_INFO("Death animation complete. Game Over.", "COMBAT");
                        
                        // Wait a moment, then go to game over screen
                        sf::sleep(sf::seconds(1.0f));
                        Application::Instance().GetGame().LooseGame();
                        return;
                    }
                    else
                    {
                        // Next death frame
                        if (playerDeathAnim.frames[deathFrame])
                        {
                            playerSprite.setTexture(*playerDeathAnim.frames[deathFrame], true);
                        }
                    }
                }
            }
            return; // Don't update anything else when dead
        }
        
        // Don't move while attacking
        if (!isAttacking)
        {
            UpdatePlayerMovement(timeDelta);
        }
        
        // Update animation
        if (isAttacking || isMoving)
        {
            UpdatePlayerAnimation(timeDelta);
        }
        else
        {
            // Reset to idle when not moving and not attacking
            currentFrame = 0;
            if (!walkAnimations[currentDirection].frames.empty() && walkAnimations[currentDirection].frames[0])
            {
                playerSprite.setTexture(*walkAnimations[currentDirection].frames[0], true); // resetRect
            }
        }
        
        // Update sprite position (with attack offset if attacking)
        playerSprite.setPosition(playerPosition + attackOffset);
        
        // Get player grid position for various checks
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        sf::Vector2i playerGrid = levelSystem->WorldToGrid(playerPosition.x, playerPosition.y);
        
        // Check if player entered the EXIT door (standing on it)
        if (levelSystem->IsExitDoor(playerGrid.x, playerGrid.y))
        {
            // Check if door is open
            if (!levelSystem->IsDoorClosed(playerGrid.x, playerGrid.y))
            {
                XYZEngine::LOG_INFO("Player entered exit! Level complete!", "GAME");
                
                // Save progress for next level
                LoadNextLevel();
                
                // Show victory screen (it will handle next level or final victory)
                // Win sound will play on victory screen
                Application::Instance().GetGame().WinGame();
                return;
            }
        }
        
        // Check if player is near a closed door (for hint display)
        bool nearClosedDoor = false;
        
        const int dx[] = {0, 0, -1, 1};
        const int dy[] = {-1, 1, 0, 0};
        
        for (int i = 0; i < 4; ++i)
        {
            int checkX = playerGrid.x + dx[i];
            int checkY = playerGrid.y + dy[i];
            
            if (levelSystem->IsDoor(checkX, checkY) && levelSystem->IsDoorClosed(checkX, checkY))
            {
                nearClosedDoor = true;
                break;
            }
        }
        
        // Update hint text
        if (nearClosedDoor)
        {
            // Find the door type nearby
            XYZEngine::DoorType nearbyDoorType = XYZEngine::DoorType::None;
            bool isExitNearby = false;
            
            for (int i = 0; i < 4; ++i)
            {
                int checkX = playerGrid.x + dx[i];
                int checkY = playerGrid.y + dy[i];
                
                if (levelSystem->IsDoor(checkX, checkY) && levelSystem->IsDoorClosed(checkX, checkY))
                {
                    nearbyDoorType = levelSystem->GetDoorType(checkX, checkY);
                    isExitNearby = levelSystem->IsExitDoor(checkX, checkY);
                    break;
                }
            }
            
            // Show hint based on door type and keys
            if (nearbyDoorType == XYZEngine::DoorType::Gold || nearbyDoorType == XYZEngine::DoorType::Exit)
            {
                if (HasKey("key_gold"))
                {
                    if (isExitNearby)
                    {
                        hintText.setString("Press E to EXIT LEVEL");
                        hintText.setFillColor(sf::Color::Yellow);
                    }
                    else
                    {
                        hintText.setString("Press E to open door");
                        hintText.setFillColor(sf::Color::Green);
                    }
                }
                else
                {
                    hintText.setString("Door locked - need golden key");
                    hintText.setFillColor(sf::Color::Red);
                }
            }
            else if (nearbyDoorType == XYZEngine::DoorType::Blue)
            {
                if (HasKey("key_blue"))
                {
                    hintText.setString("Press E to open BLUE door");
                    hintText.setFillColor(sf::Color::Cyan);
                }
                else
                {
                    hintText.setString("Door locked - need BLUE key");
                    hintText.setFillColor(sf::Color(100, 100, 255)); // Light blue
                }
            }
        }
        else
        {
            hintText.setString(""); // Clear hint
        }
        
        // Check for item pickup
        float pickupRange = 50.f;
        for (auto it = items.begin(); it != items.end(); )
        {
            sf::Vector2f toItem = it->position - playerPosition;
            float distance = std::sqrt(toItem.x * toItem.x + toItem.y * toItem.y);
            
            if (distance <= pickupRange)
            {
                // Pickup item
                // Store item position before erasing
                sf::Vector2f itemPos = it->position;
                
                if (it->type == "potion_health")
                {
                    // Add potion to inventory instead of using immediately
                    AddItem(it->type);
                    PlaySound("Key");
                    XYZEngine::LOG_INFO("Picked up health potion! Added to inventory", "ITEM");
                    SpawnFloatingText("POTION +", itemPos, sf::Color::Green);
                }
                else if (it->type == "key_gold")
                {
                    AddItem("key_gold");
                    PlaySound("Key");
                    XYZEngine::LOG_INFO("Picked up golden key!", "ITEM");
                    SpawnFloatingText("Golden Key", itemPos, sf::Color::Yellow);
                }
                else if (it->type == "armor_shield")
                {
                    AddItem("armor_shield");
                    PlaySound("shield");
                    XYZEngine::LOG_INFO("Picked up shield!", "ITEM");
                    SpawnFloatingText("Shield", itemPos, sf::Color::Cyan);
                }
                else if (it->type == "gene_seed")
                {
                    AddItem("gene_seed");
                    AddExperience(50); // Give 50 XP for gene seed
                    PlaySound("Key"); // Use key sound for now
                    XYZEngine::LOG_INFO("Picked up Gene Seed! +50 XP", "ITEM");
                    SpawnFloatingText("GENE SEED +50 XP", itemPos, sf::Color(255, 0, 255)); // Purple/Magenta
                }
                else if (it->type == "key_blue")
                {
                    AddItem("key_blue");
                    PlaySound("Key");
                    XYZEngine::LOG_INFO("Picked up blue key!", "ITEM");
                    SpawnFloatingText("Blue Key", itemPos, sf::Color::Cyan);
                }
                
                // Update inventory UI whenever we pick up an item
                UpdateInventorySlots();
                
                // Remove item from map
                it = items.erase(it);
            }
            else
            {
                ++it;
            }
        }
        
        // Update enemy animations and AI
        for (auto& enemy : enemies)
        {
            // Update individual attack cooldown
            if (enemy.attackCooldown > 0.f)
            {
                enemy.attackCooldown -= timeDelta;
            }
            
            // Update death animation if playing
            if (enemy.isDead && enemy.isPlayingDeathAnim)
            {
                enemy.deathAnimTimer += timeDelta;
                const float enemyDeathFrameTime = 0.3f;
                
                if (enemy.deathAnimTimer >= enemyDeathFrameTime)
                {
                    enemy.deathAnimTimer = 0.f;
                    enemy.deathFrame++;
                    
                    if (enemy.deathFrame >= static_cast<int>(enemyDeathAnim.frames.size()))
                    {
                        // Death animation finished
                        enemy.isPlayingDeathAnim = false;
                        XYZEngine::LOG_INFO("Enemy death animation complete", "COMBAT");
                    }
                    else
                    {
                        // Next death frame
                        if (enemyDeathAnim.frames[enemy.deathFrame])
                        {
                            enemy.sprite.setTexture(*enemyDeathAnim.frames[enemy.deathFrame], true);
                        }
                    }
                }
                continue; // Skip other updates for dead enemies
            }
            
            if (enemy.isDead) continue;
            
            // Update attack animation
            if (enemy.isAttacking)
            {
                enemy.attackAnimTimer += timeDelta;
                const float enemyAttackFrameTime = 0.15f;
                
                if (enemy.attackAnimTimer >= enemyAttackFrameTime)
                {
                    enemy.attackAnimTimer = 0.f;
                    enemy.attackFrame++;
                    
                    int maxFrames = static_cast<int>(enemyAttackAnimations[enemy.direction].frames.size());
                    if (enemy.attackFrame >= maxFrames)
                    {
                        // Attack animation finished
                        enemy.isAttacking = false;
                        enemy.attackFrame = 0;
                        
                        // Return to idle
                        if (!enemyWalkAnimations[enemy.direction].frames.empty())
                        {
                            enemy.sprite.setTexture(*enemyWalkAnimations[enemy.direction].frames[0], true);
                        }
                    }
                    else
                    {
                        // Next attack frame
                        if (enemyAttackAnimations[enemy.direction].frames[enemy.attackFrame])
                        {
                            enemy.sprite.setTexture(*enemyAttackAnimations[enemy.direction].frames[enemy.attackFrame], true);
                        }
                    }
                }
            }
            
            // Enemy AI - Chase and attack logic
            if (!enemy.isAttacking)
            {
                float enemyDetectionRange = 300.f; // Detection range
                float enemyChaseRange = 500.f; // Max chase range
                float enemyAttackRange = 70.f;
                float enemyMoveSpeed = 80.f; // Enemy move speed
                int enemyDamage = 10;
                
                // Calculate distance to player
                sf::Vector2f toPlayer = playerPosition - enemy.position;
                float distance = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y);
                
                // Check if player is visible to enemy (in player's vision radius = enemy can see too)
                sf::Vector2i enemyGrid = levelSystem->WorldToGrid(enemy.position.x, enemy.position.y);
                bool canSeePlayer = false;
                
                if (enemyGrid.y >= 0 && enemyGrid.y < static_cast<int>(explorationMap.size()) &&
                    enemyGrid.x >= 0 && enemyGrid.x < static_cast<int>(explorationMap[enemyGrid.y].size()))
                {
                    // Enemy can see player if enemy is in player's vision (explorationMap == 2)
                    canSeePlayer = (explorationMap[enemyGrid.y][enemyGrid.x] == 2);
                }
                
                // First time spotted - play sound!
                if (canSeePlayer && !enemy.hasBeenSpotted)
                {
                    enemy.hasBeenSpotted = true;
                    
                    // Choose random sound for variety
                    int soundChoice = random<int>(1, 2);
                    std::string soundName = (soundChoice == 1) ? "monster_see_1" : "monster_see_2";
                    PlaySound(soundName);
                    
                    XYZEngine::LOG_INFO("Enemy spotted player! (" + soundName + ")", "AI");
                }
                
                // Check if player is in detection range AND visible
                if (distance <= enemyDetectionRange && canSeePlayer)
                {
                    enemy.isChasing = true;
                    enemy.chaseTimer = 0.f;
                }
                else if (enemy.isChasing)
                {
                    // If chasing but can't see player, increment timer
                    enemy.chaseTimer += timeDelta;
                    
                    // Stop chasing after 3 seconds without seeing player
                    if (enemy.chaseTimer > 3.0f)
                    {
                        enemy.isChasing = false;
                        XYZEngine::LOG_INFO("Enemy stopped chasing (lost sight)", "AI");
                    }
                }
                
                // If chasing, move towards player
                if (enemy.isChasing)
                {
                    // Stop chasing if player is too far
                    if (distance > enemyChaseRange)
                    {
                        enemy.isChasing = false;
                        XYZEngine::LOG_INFO("Enemy stopped chasing (too far)", "AI");
                    }
                    else
                    {
                        // Move towards player if not in attack range
                        if (distance > enemyAttackRange)
                        {
                            // Normalize direction
                            sf::Vector2f moveDir = toPlayer / distance;
                            
                            // Calculate new position
                            sf::Vector2f newPos = enemy.position + moveDir * enemyMoveSpeed * timeDelta;
                            
                            // Check if new position is walkable and not blocked by decorations
                            sf::Vector2i gridPos = levelSystem->WorldToGrid(newPos.x, newPos.y);
                            if (levelSystem->IsWalkable(gridPos.x, gridPos.y) && !IsPositionBlockedByDecoration(newPos))
                            {
                                enemy.position = newPos;
                                enemy.sprite.setPosition(enemy.position);
                                enemy.isMoving = true;
                                
                                // Update enemy facing direction
                                if (std::abs(moveDir.x) > std::abs(moveDir.y))
                                {
                                    enemy.direction = (moveDir.x > 0.f) ? 3 : 2; // right : left
                                }
                                else
                                {
                                    enemy.direction = (moveDir.y > 0.f) ? 1 : 0; // down : up
                                }
                                
                                // Animate walking
                                enemy.walkAnimTimer += timeDelta;
                                const float enemyWalkFrameTime = 0.15f;
                                
                                if (enemy.walkAnimTimer >= enemyWalkFrameTime)
                                {
                                    enemy.walkAnimTimer = 0.f;
                                    int maxFrames = static_cast<int>(enemyWalkAnimations[enemy.direction].frames.size());
                                    enemy.walkFrame = (enemy.walkFrame + 1) % maxFrames;
                                    
                                    if (enemyWalkAnimations[enemy.direction].frames[enemy.walkFrame])
                                    {
                                        enemy.sprite.setTexture(*enemyWalkAnimations[enemy.direction].frames[enemy.walkFrame], true);
                                    }
                                }
                            }
                            else
                            {
                                enemy.isMoving = false;
                            }
                        }
                        else
                        {
                            enemy.isMoving = false;
                        }
                    }
                }
                
                // Attack if in range (using individual cooldown)
                if (distance <= enemyAttackRange && enemy.attackCooldown <= 0.f)
                {
                    // Check line of sight - enemy can't attack through walls or closed doors
                    if (!HasLineOfSight(enemy.position, playerPosition))
                    {
                        XYZEngine::LOG_DEBUG("Enemy attack blocked by wall/door", "COMBAT");
                        continue; // Skip attack if blocked
                    }
                    
                    // Determine enemy facing direction (if player is not too close)
                    if (distance > 5.f) // Avoid division by very small numbers
                    {
                        // Calculate direction to player
                        toPlayer /= distance; // Normalize
                        
                        if (std::abs(toPlayer.x) > std::abs(toPlayer.y))
                        {
                            enemy.direction = (toPlayer.x > 0.f) ? 3 : 2; // right : left
                        }
                        else
                        {
                            enemy.direction = (toPlayer.y > 0.f) ? 1 : 0; // down : up
                        }
                    }
                    // If too close, keep current direction
                    
                    // Start attack animation
                    enemy.isAttacking = true;
                    enemy.attackFrame = 0;
                    enemy.attackAnimTimer = 0.f;
                    
                    if (!enemyAttackAnimations[enemy.direction].frames.empty())
                    {
                        enemy.sprite.setTexture(*enemyAttackAnimations[enemy.direction].frames[0], true);
                    }
                    
                    // Deal damage - armor absorbs first
                    if (playerArmor > 0)
                    {
                        playerArmor--;
                        PlaySound("Damage");
                        XYZEngine::LOG_INFO("Hit absorbed by armor! Armor remaining: " + std::to_string(playerArmor), "COMBAT");
                        // Visual effect for armor hit (lighter shake)
                        StartCameraShake(0.1f, 2.f); // Short shake, low intensity
                        showDamageFlash = true;
                        damageFlashTimer = 0.f;
                    }
                    else
                    {
                        playerHp -= enemyDamage;
                        PlaySound("Damage");
                        XYZEngine::LOG_INFO("Player hit! HP: " + std::to_string(playerHp), "COMBAT");
                        // Visual effect for HP damage (stronger shake)
                        StartCameraShake(0.2f, 5.f); // Moderate shake, medium intensity
                        showDamageFlash = true;
                        damageFlashTimer = 0.f;
                    }
                    
                    enemy.attackCooldown = 1.5f; // Individual cooldown for this enemy
                    
                    // Check if player died
                    if (playerHp <= 0)
                    {
                        playerHp = 0;
                        playerIsDead = true;
                        PlaySound("palyer_die");
                        
                        // Check if death animation is available
                        if (!playerDeathAnim.frames.empty() && playerDeathAnim.frames[0])
                        {
                            isPlayingDeathAnim = true;
                            deathAnimTimer = 0.f;
                            deathFrame = 0;
                            XYZEngine::LOG_INFO("Player defeated! Playing death animation...", "COMBAT");
                            
                            // Set first death frame
                            playerSprite.setTexture(*playerDeathAnim.frames[0], true);
                        }
                        else
                        {
                            // No death animation - go to game over immediately
                            XYZEngine::LOG_INFO("Player defeated! Game Over (no death animation)", "COMBAT");
                            Application::Instance().GetGame().LooseGame();
                            return;
                        }
                    }
                    
                    break; // Only one enemy attacks per frame
                }
            }
        }
        
        // Debug text updated in Draw()
    }

    void GameStatePlay::UpdatePlayerMovement(float timeDelta)
    {
        isMoving = false;
        sf::Vector2f movement(0.f, 0.f);
        int newDirection = currentDirection;

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W))
        {
            movement.y -= moveSpeed * timeDelta;
            newDirection = 0; // up
            isMoving = true;
        }
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::S))
        {
            movement.y += moveSpeed * timeDelta;
            newDirection = 1; // down
            isMoving = true;
        }
        
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
        {
            movement.x -= moveSpeed * timeDelta;
            newDirection = 2; // left
            isMoving = true;
        }
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
        {
            movement.x += moveSpeed * timeDelta;
            newDirection = 3; // right
            isMoving = true;
        }

        // Update direction
        if (newDirection != currentDirection)
        {
            currentDirection = newDirection;
            currentFrame = 0;
            animationTimer = 0.f;
        }

        // Apply movement with collision check
        sf::Vector2f newPosition = playerPosition + movement;
        
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        sf::Vector2i gridPos = levelSystem->WorldToGrid(newPosition.x, newPosition.y);
        
        // Check both tile walkability and decoration collision
        if (levelSystem->IsWalkable(gridPos.x, gridPos.y) && !IsPositionBlockedByDecoration(newPosition))
        {
            playerPosition = newPosition;
        }
        
        // Footstep sounds
        if (isMoving)
        {
            footstepTimer += timeDelta;
            
            // Play footstep sound at intervals
            if (footstepTimer >= footstepInterval)
            {
                footstepTimer = 0.f;
                
                // Only play if sound is enabled
                if (Application::Instance().GetGame().IsEnableOptions(GameOptions::Sound))
                {
                    auto rs = XYZEngine::ResourceSystem::Instance();
                    const sf::SoundBuffer* buffer = rs->GetSoundBufferShared("step.wav");
                    
                    if (buffer)
                    {
                        footstepSoundEffect.setBuffer(*buffer);
                        footstepSoundEffect.setVolume(soundVolume * 0.5f); // Footsteps at 50% volume
                        footstepSoundEffect.play();
                    }
                }
            }
        }
        else
        {
            // Reset footstep timer when not moving
            footstepTimer = 0.f;
        }
    }

    void GameStatePlay::StartAttack()
    {
        isAttacking = true;
        currentFrame = 0;
        animationTimer = 0.f;
        
        // Set visual offset to compensate for attack sprite positioning
        // Attack sprites are same size as walk sprites (32x32 scaled to 64x64)
        attackOffset = sf::Vector2f(-18.f, -24.f); // Visual adjustment for attack animation
        
        // Set first attack frame
        if (!attackAnimations[currentDirection].frames.empty() && attackAnimations[currentDirection].frames[0])
        {
            playerSprite.setTexture(*attackAnimations[currentDirection].frames[0], true); // resetRect = true
        }
        
        // Check for enemies in front of player and deal damage
        float attackRange = 80.f; // Attack range in pixels
        int attackDamage = playerDamage; // Use player's current damage
        
        // Calculate attack direction vector
        sf::Vector2f attackDir(0.f, 0.f);
        switch (currentDirection)
        {
        case 0: attackDir = sf::Vector2f(0.f, -1.f); break; // up
        case 1: attackDir = sf::Vector2f(0.f, 1.f); break;  // down
        case 2: attackDir = sf::Vector2f(-1.f, 0.f); break; // left
        case 3: attackDir = sf::Vector2f(1.f, 0.f); break;  // right
        }
        
        // Check each enemy
        bool hitEnemy = false;
        for (auto& enemy : enemies)
        {
            if (enemy.isDead) continue;
            
            // Calculate distance to enemy
            sf::Vector2f toEnemy = enemy.position - playerPosition;
            float distance = std::sqrt(toEnemy.x * toEnemy.x + toEnemy.y * toEnemy.y);
            
            // Check if enemy is in range and in attack direction
            if (distance <= attackRange)
            {
                bool canHit = false;
                
                // If enemy is very close (melee range), always hit regardless of direction
                if (distance < 40.f)
                {
                    canHit = true;
                }
                else
                {
                    // Normalize direction to enemy
                    toEnemy /= distance;
                    
                    // Check if enemy is in front (dot product > 0.5)
                    float dot = attackDir.x * toEnemy.x + attackDir.y * toEnemy.y;
                    
                    if (dot > 0.5f)
                    {
                        canHit = true;
                    }
                }
                
                if (canHit)
                {
                    // Check line of sight - can't attack through walls or closed doors
                    if (!HasLineOfSight(playerPosition, enemy.position))
                    {
                        XYZEngine::LOG_DEBUG("Attack blocked by wall/door", "COMBAT");
                        continue; // Skip this enemy
                    }
                    
                    // Deal damage
                    enemy.hp -= attackDamage;
                    PlaySound("kick");
                    hitEnemy = true;
                    XYZEngine::LOG_INFO("Hit enemy! HP: " + std::to_string(enemy.hp), "COMBAT");
                    
                    // Check if enemy died
                    if (enemy.hp <= 0)
                    {
                        enemy.hp = 0;
                        enemy.isDead = true;
                        PlaySound("Enemy_die");
                        
                        // Check if death animation is available
                        if (!enemyDeathAnim.frames.empty() && enemyDeathAnim.frames[0])
                        {
                            enemy.isPlayingDeathAnim = true;
                            enemy.deathAnimTimer = 0.f;
                            enemy.deathFrame = 0;
                            XYZEngine::LOG_INFO("Enemy defeated! Playing death animation...", "COMBAT");
                            
                            // Set first death frame
                            enemy.sprite.setTexture(*enemyDeathAnim.frames[0], true);
                        }
                        else
                        {
                            // No death animation available
                            enemy.isPlayingDeathAnim = false;
                            XYZEngine::LOG_INFO("Enemy defeated! (no death animation)", "COMBAT");
                        }
                        
                        // Grant experience for kill
                        AddExperience(25); // 25 XP per enemy
                        
                        // Drop key logic
                        // Count alive enemies
                        int aliveEnemies = 0;
                        for (const auto& e : enemies)
                        {
                            if (!e.isDead) aliveEnemies++;
                        }
                        
                        // Drop key if:
                        // 1. Last enemy (100% chance)
                        // 2. Random chance (30%)
                        bool shouldDropKey = false;
                        
                        if (aliveEnemies == 0)
                        {
                            // Last enemy - guaranteed drop
                            shouldDropKey = true;
                            XYZEngine::LOG_INFO("Last enemy defeated - key guaranteed!", "LOOT");
                        }
                        else
                        {
                            // Random drop (30% chance)
                            int random = std::rand() % 100;
                            if (random < 30)
                            {
                                shouldDropKey = true;
                                XYZEngine::LOG_INFO("Key dropped from enemy (lucky!)", "LOOT");
                            }
                        }
                        
                        // Drop key at enemy position
                        // Check if player already has a key OR if key is already on the ground
                        bool keyAlreadyExists = HasKey("key_gold");
                        if (!keyAlreadyExists)
                        {
                            // Check if key is already on the ground
                            for (const auto& item : items)
                            {
                                if (item.type == "key_gold")
                                {
                                    keyAlreadyExists = true;
                                    break;
                                }
                            }
                        }
                        
                        if (shouldDropKey && !keyAlreadyExists)
                        {
                            auto rs = XYZEngine::ResourceSystem::Instance();
                            Item key;
                            key.type = "key_gold";
                            key.position = enemy.position; // Drop at enemy's position
                            key.sprite.setTexture(*rs->GetTextureShared("key_gold"));
                            key.sprite.setOrigin(32.f, 32.f);
                            key.sprite.setPosition(key.position);
                            items.push_back(key);
                            
                            XYZEngine::LOG_INFO("Golden key dropped!", "LOOT");
                        }
                        else if (shouldDropKey && keyAlreadyExists)
                        {
                            XYZEngine::LOG_DEBUG("Key not dropped - player already has one or it's on the ground", "LOOT");
                        }
                    }
                    
                    break; // Only hit one enemy per attack
                }
            }
        }
        
        // If we didn't hit any enemy, play miss sound
        if (!hitEnemy)
        {
            PlaySound("Kick_no_enemy");
        }
        
        XYZEngine::LOG_INFO("Attack started", "GAME");
    }

    void GameStatePlay::UpdatePlayerAnimation(float timeDelta)
    {
        const float frameTime = isAttacking ? 0.1f : 0.15f; // Attack is faster
        animationTimer += timeDelta;
        
        if (animationTimer >= frameTime)
        {
            animationTimer = 0.f;
            
            if (isAttacking)
            {
                // Attack animation
                int maxFrames = static_cast<int>(attackAnimations[currentDirection].frames.size());
                currentFrame++;
                
                if (currentFrame >= maxFrames)
                {
                    // Attack finished, return to idle
                    isAttacking = false;
                    currentFrame = 0;
                    
                    // Remove visual offset
                    attackOffset = sf::Vector2f(0.f, 0.f);
                    
                    if (!walkAnimations[currentDirection].frames.empty() && walkAnimations[currentDirection].frames[0])
                    {
                        playerSprite.setTexture(*walkAnimations[currentDirection].frames[0], true); // resetRect
                    }
                    XYZEngine::LOG_INFO("Attack finished", "GAME");
                }
                else
                {
                    // Next attack frame
                    if (attackAnimations[currentDirection].frames[currentFrame])
                    {
                        playerSprite.setTexture(*attackAnimations[currentDirection].frames[currentFrame], true); // resetRect
                    }
                }
            }
            else
            {
                // Walk animation
                int maxFrames = static_cast<int>(walkAnimations[currentDirection].frames.size());
                if (maxFrames > 0)
                {
                    currentFrame = (currentFrame + 1) % maxFrames;
                    
                    if (walkAnimations[currentDirection].frames[currentFrame])
                    {
                        playerSprite.setTexture(*walkAnimations[currentDirection].frames[currentFrame], true); // resetRect
                    }
                }
            }
        }
    }

    void GameStatePlay::UpdateInventorySlots()
    {
        auto rs = XYZEngine::ResourceSystem::Instance();
        
        // Clear all slots first
        for (auto& slot : inventorySlots)
        {
            slot.hasItem = false;
            slot.itemType = "";
        }
        
        // Fill slots with inventory items
        int slotIndex = 0;
        for (const auto& itemType : inventory)
        {
            if (slotIndex >= 6) break; // Max 6 slots
            
            inventorySlots[slotIndex].hasItem = true;
            inventorySlots[slotIndex].itemType = itemType;
            
            // Set item sprite
            const sf::Texture* itemTexture = rs->GetTextureShared(itemType);
            if (itemTexture)
            {
                inventorySlots[slotIndex].itemSprite.setTexture(*itemTexture);
                inventorySlots[slotIndex].itemSprite.setOrigin(32.f, 32.f);
                
                // Gene Seed and Blue Key are 30% smaller in inventory
                if (itemType == "gene_seed" || itemType == "key_blue")
                {
                    inventorySlots[slotIndex].itemSprite.setScale(1.68f, 1.68f); // 2.4 * 0.7 = 1.68 (30% smaller)
                }
                // Gold Key is 10% smaller
                else if (itemType == "key_gold")
                {
                    inventorySlots[slotIndex].itemSprite.setScale(2.16f, 2.16f); // 2.4 * 0.9 = 2.16 (10% smaller)
                }
                else
                {
                    inventorySlots[slotIndex].itemSprite.setScale(2.4f, 2.4f); // 3x larger (0.8 * 3 = 2.4)
                }
            }
            
            slotIndex++;
        }
    }

    void GameStatePlay::UseInventoryItem(int slotIndex)
    {
        if (slotIndex < 0 || slotIndex >= 6)
            return;
        
        if (!inventorySlots[slotIndex].hasItem)
            return;
        
        std::string itemType = inventorySlots[slotIndex].itemType;
        
        if (itemType == "potion_health")
        {
            // Use health potion - restore 30% of max HP
            int healAmount = static_cast<int>(playerMaxHp * 0.3f);
            playerHp = std::min(playerHp + healAmount, playerMaxHp);
            PlaySound("healf");
            XYZEngine::LOG_INFO("Used health potion! Restored " + std::to_string(healAmount) + " HP. Current: " + std::to_string(playerHp) + "/" + std::to_string(playerMaxHp), "ITEM");
            
            // Show floating text
            SpawnFloatingText("+" + std::to_string(healAmount) + " HP", playerPosition, sf::Color::Green);
            
            // Remove from inventory
            RemoveItem(itemType);
            
            // Update slots
            UpdateInventorySlots();
        }
        else if (itemType == "armor_shield")
        {
            // Use shield - restore armor to maximum
            playerArmor = playerMaxArmor; // Restore to max
            PlaySound("USE_armor");
            XYZEngine::LOG_INFO("Shield used! Armor restored to max: " + std::to_string(playerArmor) + "/" + std::to_string(playerMaxArmor), "ITEM");
            
            // Remove from inventory (armor is consumed)
            RemoveItem(itemType);
            
            // Update slots
            UpdateInventorySlots();
        }
        else if (itemType == "key_gold")
        {
            XYZEngine::LOG_INFO("Key cannot be used from inventory - approach a door and press E", "ITEM");
        }
        else if (itemType == "key_blue")
        {
            XYZEngine::LOG_INFO("Blue key cannot be used from inventory - approach a special door and press E", "ITEM");
        }
        else if (itemType == "gene_seed")
        {
            XYZEngine::LOG_INFO("Gene Seed is a quest item - it will be removed at the next map level", "ITEM");
        }
    }

    void GameStatePlay::UpdateFogOfWar()
    {
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        sf::Vector2i playerGrid = levelSystem->WorldToGrid(playerPosition.x, playerPosition.y);
        
        int mapWidth = levelSystem->GetLevelWidth();
        int mapHeight = levelSystem->GetLevelHeight();
        
        // First, set all tiles to "explored" (1) if they were visible before
        for (int y = 0; y < mapHeight; y++)
        {
            for (int x = 0; x < mapWidth; x++)
            {
                if (explorationMap[y][x] == 2) // Was visible
                {
                    explorationMap[y][x] = 1; // Now just explored
                }
            }
        }
        
        // Mark tiles in vision radius as visible (2)
        int visionTiles = static_cast<int>(visionRadius);
        
        for (int dy = -visionTiles; dy <= visionTiles; dy++)
        {
            for (int dx = -visionTiles; dx <= visionTiles; dx++)
            {
                int checkX = playerGrid.x + dx;
                int checkY = playerGrid.y + dy;
                
                // Check bounds
                if (checkX < 0 || checkX >= mapWidth || checkY < 0 || checkY >= mapHeight)
                    continue;
                
                // Check distance (circular vision)
                float distance = std::sqrt(static_cast<float>(dx * dx + dy * dy));
                if (distance <= visionRadius)
                {
                    explorationMap[checkY][checkX] = 2; // Visible
                }
            }
        }
    }

    void GameStatePlay::DrawInventoryUI(sf::RenderWindow& window)
    {
        if (!isInventoryOpen)
            return;
        
        // Draw inventory panel near player
        float slotSize = 60.f;
        float padding = 10.f;
        int slotsPerRow = 3;
        int rows = 2;
        
        float panelWidth = slotsPerRow * (slotSize + padding) + padding;
        float panelHeight = rows * (slotSize + padding) + padding + 30.f; // Extra space for title
        
        // Panel background
        sf::RectangleShape panel(sf::Vector2f(panelWidth, panelHeight));
        panel.setPosition(playerPosition.x - panelWidth / 2.f, playerPosition.y + 100.f);
        panel.setFillColor(sf::Color(20, 20, 20, 230));
        panel.setOutlineColor(sf::Color(150, 150, 150));
        panel.setOutlineThickness(3.f);
        window.draw(panel);
        
        // Title
        sf::Text titleText;
        titleText.setFont(debugFont);
        titleText.setString("INVENTORY");
        titleText.setCharacterSize(20);
        titleText.setFillColor(sf::Color::White);
        titleText.setOutlineColor(sf::Color::Black);
        titleText.setOutlineThickness(1.f);
        sf::FloatRect titleBounds = titleText.getLocalBounds();
        titleText.setOrigin(titleBounds.width / 2.f, 0.f);
        titleText.setPosition(playerPosition.x, playerPosition.y + 110.f);
        window.draw(titleText);
        
        // Draw slots
        for (int i = 0; i < 6; i++)
        {
            int row = i / slotsPerRow;
            int col = i % slotsPerRow;
            
            float slotX = playerPosition.x - panelWidth / 2.f + padding + col * (slotSize + padding);
            float slotY = playerPosition.y + 100.f + 40.f + row * (slotSize + padding);
            
            // Slot background
            inventorySlots[i].background.setPosition(slotX, slotY);
            inventorySlots[i].bounds = sf::FloatRect(slotX, slotY, slotSize, slotSize); // Save bounds for click detection
            window.draw(inventorySlots[i].background);
            
            // Item sprite if present
            if (inventorySlots[i].hasItem)
            {
                // Offset to move item right and down slightly
                float offsetX = 37.f;
                float offsetY = 32.f;
                
                // Gene Seed: move it slightly left and up
                if (inventorySlots[i].itemType == "gene_seed")
                {
                    offsetX = 27.f; // 10 pixels left from default
                    offsetY = 27.f; // 5 pixels up from default
                }
                // Blue Key: move it slightly left and up
                else if (inventorySlots[i].itemType == "key_blue")
                {
                    offsetX = 29.f; // 8 pixels left from default
                    offsetY = 27.f; // 5 pixels up from default
                }
                // Gold Key: move it up
                else if (inventorySlots[i].itemType == "key_gold")
                {
                    offsetX = 37.f; // default
                    offsetY = 27.f; // 5 pixels up from default
                }
                // Shield: move it slightly right
                else if (inventorySlots[i].itemType == "armor_shield")
                {
                    offsetX = 40.f; // 3 pixels right from default
                    offsetY = 32.f; // default
                }
                
                inventorySlots[i].itemSprite.setPosition(slotX + slotSize / 2.f + offsetX, slotY + slotSize / 2.f + offsetY);
                window.draw(inventorySlots[i].itemSprite);
            }
        }
    }

    void GameStatePlay::DrawFogOfWar(sf::RenderWindow& window)
    {
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        int tileSize = levelSystem->GetTileSize();
        int mapWidth = levelSystem->GetLevelWidth();
        int mapHeight = levelSystem->GetLevelHeight();
        
        sf::RectangleShape fogTile(sf::Vector2f(static_cast<float>(tileSize), static_cast<float>(tileSize)));
        
        for (int y = 0; y < mapHeight; y++)
        {
            for (int x = 0; x < mapWidth; x++)
            {
                sf::Vector2f worldPos = levelSystem->GridToWorld(x, y);
                fogTile.setPosition(worldPos.x - tileSize / 2.f, worldPos.y - tileSize / 2.f);
                
                int explorationState = explorationMap[y][x];
                
                if (explorationState == 0)
                {
                    // Unexplored - full black fog
                    fogTile.setFillColor(sf::Color(0, 0, 0, 255));
                    window.draw(fogTile);
                }
                else if (explorationState == 1)
                {
                    // Explored but not visible - gray fog
                    fogTile.setFillColor(sf::Color(0, 0, 0, 180));
                    window.draw(fogTile);
                }
                // explorationState == 2: Visible - no fog
            }
        }
    }

    void GameStatePlay::DrawArmorBar(sf::RenderWindow& window, sf::Vector2f position, int armor)
    {
        if (armor <= 0)
            return;
        
        float segmentWidth = 15.f;
        float segmentHeight = 5.f;
        float segmentGap = 3.f;
        float offsetY = -50.f; // Above health bar
        
        // Draw each armor segment (no hard limit, grows with level ups)
        for (int i = 0; i < armor; i++)
        {
            sf::RectangleShape segment(sf::Vector2f(segmentWidth, segmentHeight));
            float segmentX = position.x - ((armor * (segmentWidth + segmentGap) - segmentGap) / 2.f) + i * (segmentWidth + segmentGap);
            segment.setPosition(segmentX, position.y + offsetY);
            segment.setFillColor(sf::Color(50, 150, 255)); // Blue color
            segment.setOutlineColor(sf::Color(30, 100, 200)); // Darker blue outline
            segment.setOutlineThickness(1.f);
            window.draw(segment);
        }
    }

    void GameStatePlay::DrawHealthBar(sf::RenderWindow& window, sf::Vector2f position, int hp, int maxHp, float width)
    {
        float barHeight = 6.f;
        float offsetY = -40.f; // Above character
        
        // Background (dark gray)
        sf::RectangleShape background(sf::Vector2f(width, barHeight));
        background.setPosition(position.x - width / 2.f, position.y + offsetY);
        background.setFillColor(sf::Color(40, 40, 40));
        background.setOutlineColor(sf::Color::Black);
        background.setOutlineThickness(1.f);
        window.draw(background);
        
        // Health fill
        float hpPercent = static_cast<float>(hp) / static_cast<float>(maxHp);
        float fillWidth = width * hpPercent;
        
        if (fillWidth > 0.f)
        {
            sf::RectangleShape fill(sf::Vector2f(fillWidth, barHeight));
            fill.setPosition(position.x - width / 2.f, position.y + offsetY);
            
            // Color based on HP percentage
            if (hpPercent > 0.6f)
                fill.setFillColor(sf::Color(0, 200, 0)); // Green
            else if (hpPercent > 0.3f)
                fill.setFillColor(sf::Color(255, 200, 0)); // Yellow
            else
                fill.setFillColor(sf::Color(200, 0, 0)); // Red
            
            window.draw(fill);
        }
    }

    void GameStatePlay::Draw(sf::RenderWindow& window)
    {
        // Save window pointer for mouse coordinate conversion
        windowPtr = &window;
        
        // Apply camera view
        window.setView(cameraView);
        
        // Background
        window.clear(sf::Color(20, 20, 20));
        
        // Draw level tiles
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        levelSystem->DrawTiles(window);
        
        // Draw decorations (on top of floor, below everything else)
        for (const auto& decor : decorations)
        {
            window.draw(decor.sprite);
        }
        
        // Draw items
        for (const auto& item : items)
        {
            window.draw(item.sprite);
        }
        
        // Draw enemies (always draw, even if dead - to show death animation)
        for (const auto& enemy : enemies)
        {
            window.draw(enemy.sprite);
            
            // Only draw HP bar if alive
            if (!enemy.isDead)
            {
                DrawHealthBar(window, enemy.position, enemy.hp, enemy.maxHp, 50.f);
            }
        }
        
        // Draw player
        window.draw(playerSprite);
        
        // Only draw HP bar and armor if alive
        if (!playerIsDead)
        {
            DrawArmorBar(window, playerPosition, playerArmor); // Draw armor above HP
            DrawHealthBar(window, playerPosition, playerHp, playerMaxHp, 60.f);
        }
        
        // Draw Fog of War (after all game objects, before UI)
        DrawFogOfWar(window);
        
        // === SWITCH TO SCREEN COORDINATES FOR UI ===
        // Reset to default view for UI elements (so they don't move with camera)
        window.setView(window.getDefaultView());
        sf::Vector2f screenSize = (sf::Vector2f)window.getView().getSize();
        
        // Draw experience bar (top-left, fixed position)
        DrawExpBar(window);
        
        // Draw player stats in top-left corner (fixed position)
        std::string statsStr = "Level " + std::to_string(playerLevel) + " | HP: " + std::to_string(playerHp) + "/" + std::to_string(playerMaxHp);
        if (playerArmor > 0)
        {
            statsStr += " | Armor: " + std::to_string(playerArmor) + "/" + std::to_string(playerMaxArmor);
        }
        
        debugText.setString(statsStr);
        debugText.setCharacterSize(18);
        debugText.setFillColor(sf::Color::White);
        debugText.setOutlineColor(sf::Color::Black);
        debugText.setOutlineThickness(2.f);
        debugText.setPosition(10.f, 10.f); // Fixed screen position
        window.draw(debugText);
        
        // Draw controls hint in top-right corner (fixed position)
        sf::Text controlsText;
        controlsText.setFont(debugFont);
        controlsText.setCharacterSize(15);
        controlsText.setFillColor(sf::Color::White);
        controlsText.setOutlineColor(sf::Color::Black);
        controlsText.setOutlineThickness(1.5f);
        
        std::string controlsStr = "CONTROLS:\n";
        controlsStr += "WASD - Move\n";
        controlsStr += "SPACE - Attack\n";
        controlsStr += "I - Inventory\n";
        controlsStr += "ESC - Pause";
        
        controlsText.setString(controlsStr);
        
        // Position in top-right corner
        sf::FloatRect controlsBounds = controlsText.getLocalBounds();
        float controlsX = screenSize.x - controlsBounds.width - 25.f;
        float controlsY = 10.f;
        
        // Draw semi-transparent background panel
        sf::RectangleShape controlsPanel;
        controlsPanel.setSize(sf::Vector2f(controlsBounds.width + 20.f, controlsBounds.height + 20.f));
        controlsPanel.setPosition(controlsX - 10.f, controlsY - 5.f);
        controlsPanel.setFillColor(sf::Color(20, 20, 20, 200));
        controlsPanel.setOutlineColor(sf::Color(150, 150, 150, 180));
        controlsPanel.setOutlineThickness(2.f);
        window.draw(controlsPanel);
        
        controlsText.setPosition(controlsX, controlsY);
        window.draw(controlsText);
        
        // Switch back to camera view for game world UI and floating texts
        window.setView(cameraView);
        
        // Draw Inventory UI (if open) - uses camera coordinates relative to player
        DrawInventoryUI(window);
        
        // Draw Level Up menu (if open) - uses camera coordinates relative to player
        DrawLevelUpMenu(window);
        
        // Draw dialogue box above player (if active) - uses camera coordinates
        DrawDialogueBox(window);
        
        // Draw floating texts (follow world objects, use camera view)
        for (const auto& floatText : floatingTexts)
        {
            sf::Text text;
            text.setFont(debugFont);
            text.setString(floatText.text);
            text.setCharacterSize(24);
            text.setFillColor(floatText.color);
            text.setOutlineColor(sf::Color::Black);
            text.setOutlineThickness(2.f);
            
            // Calculate alpha based on lifetime
            float alpha = (floatText.lifetime / floatText.totalLifetime) * 255.f;
            sf::Color colorWithAlpha = floatText.color;
            colorWithAlpha.a = static_cast<sf::Uint8>(alpha);
            text.setFillColor(colorWithAlpha);
            
            // Center text
            sf::FloatRect textBounds = text.getLocalBounds();
            text.setOrigin(textBounds.width / 2.f, textBounds.height / 2.f);
            text.setPosition(floatText.position);
            
            window.draw(text);
        }
        
        // Switch back to screen view for damage flash and hint text
        window.setView(window.getDefaultView());
        
        // Draw hint text (centered at bottom) - fixed screen position
        if (!hintText.getString().isEmpty())
        {
            sf::Vector2f screenSize = (sf::Vector2f)window.getView().getSize();
            sf::FloatRect textBounds = hintText.getLocalBounds();
            hintText.setOrigin(textBounds.width / 2.f, 0.f);
            hintText.setPosition(screenSize.x / 2.f, screenSize.y - 80.f); // Fixed screen position at bottom
            window.draw(hintText);
        }
        
        // Draw damage flash effect (red overlay) - LAST so it's on top of everything
        if (showDamageFlash)
        {
            sf::Vector2f screenSize = (sf::Vector2f)window.getView().getSize();
            sf::RectangleShape damageOverlay;
            damageOverlay.setSize(screenSize);
            damageOverlay.setPosition(0.f, 0.f); // Full screen overlay
            
            // Red flash that fades out
            float alpha = 100.f * (1.f - damageFlashTimer / damageFlashDuration); // Fade from 100 to 0
            damageOverlay.setFillColor(sf::Color(255, 0, 0, static_cast<sf::Uint8>(alpha)));
            window.draw(damageOverlay);
        }
    }
    
    void GameStatePlay::SpawnFloatingText(const std::string& text, sf::Vector2f position, sf::Color color)
    {
        FloatingText floatText;
        floatText.text = text;
        floatText.position = position;
        floatText.color = color;
        floatText.lifetime = 2.0f; // 2 seconds
        floatText.totalLifetime = 2.0f;
        
        floatingTexts.push_back(floatText);
        XYZEngine::LOG_INFO("Spawned floating text: " + text, "UI");
    }
    
    void GameStatePlay::ShowDialogue(const std::string& text, float duration)
    {
        playerDialogue.text = text;
        playerDialogue.lifetime = duration;
        playerDialogue.totalLifetime = duration;
        playerDialogue.isActive = true;
        XYZEngine::LOG_INFO("Dialogue shown: " + text, "UI");
    }
    
    void GameStatePlay::PlaySound(const std::string& soundName)
    {
        // Check if sound is enabled
        if (!Application::Instance().GetGame().IsEnableOptions(GameOptions::Sound))
        {
            return; // Sound disabled
        }
        
        // Get sound buffer from resource system
        auto rs = XYZEngine::ResourceSystem::Instance();
        const sf::SoundBuffer* buffer = rs->GetSoundBufferShared(soundName);
        
        if (buffer)
        {
            // Determine volume for this sound
            float volume = soundVolume;
            
            // Make pickup sounds louder
            if (soundName == "shield")
            {
                volume = std::min(soundVolume * 50.0f, 100.f); // Shield: 50x louder, but cap at 100
            }
            else if (soundName == "Key")
            {
                volume = std::min(soundVolume * 50.0f, 100.f); // Key: 50x louder, but cap at 100
            }
            else if (soundName == "No_key")
            {
                volume = std::min(soundVolume * 50.0f, 100.f); // No key: 50x louder, but cap at 100
            }
            else if (soundName == "TAKE_item")
            {
                volume = std::min(soundVolume * 50.0f, 100.f); // Potion: 50x louder, but cap at 100
            }
            
            // Check if this is a MONSTER SOUND - HIGHEST PRIORITY! Never interrupt!
            if (soundName == "monster_see_1" || soundName == "monster_see_2")
            {
                // Use separate channel for monster sounds - NEVER SKIP!
                monsterSoundEffect.setBuffer(*buffer);
                monsterSoundEffect.setVolume(volume); // Apply volume
                monsterSoundEffect.play();
                XYZEngine::LOG_DEBUG("Playing MONSTER sound: " + soundName + " (PRIORITY!)", "AUDIO");
            }
            // Check if this is a death sound
            else if (soundName == "Enemy_die" || soundName == "palyer_die")
            {
                // Use separate channel for death sounds
                deathSoundEffect.setBuffer(*buffer);
                deathSoundEffect.setVolume(volume); // Apply volume
                deathSoundEffect.play();
                currentDeathSound = soundName;
                XYZEngine::LOG_DEBUG("Playing death sound: " + soundName, "AUDIO");
            }
            // Check if this is an important sound (Key, shield, No_key, TAKE_item) - always play on separate channel
            else if (soundName == "Key" || soundName == "shield" || soundName == "No_key" || soundName == "TAKE_item")
            {
                // Use separate channel for important sounds - never skip these!
                pickupSoundEffect.setBuffer(*buffer);
                pickupSoundEffect.setVolume(volume); // Apply volume
                pickupSoundEffect.play();
                XYZEngine::LOG_DEBUG("Playing IMPORTANT sound: " + soundName + " at volume " + std::to_string(volume), "AUDIO");
            }
            // Check if this is Damage sound - HIGHEST PRIORITY! Never interrupt!
            else if (soundName == "Damage")
            {
                // Use separate channel for damage sound - NEVER INTERRUPT!
                damageSoundEffect.setBuffer(*buffer);
                damageSoundEffect.setVolume(volume); // Apply volume
                damageSoundEffect.play();
                XYZEngine::LOG_DEBUG("Playing DAMAGE sound: " + soundName + " (PRIORITY - NEVER INTERRUPT!)", "AUDIO");
            }
            // Check if this is a combat sound (kick, Kick_no_enemy) - use separate channel
            else if (soundName == "kick" || soundName == "Kick_no_enemy")
            {
                // Use separate channel for combat sounds - avoid interruptions
                combatSoundEffect.setBuffer(*buffer);
                combatSoundEffect.setVolume(volume); // Apply volume
                combatSoundEffect.play();
                XYZEngine::LOG_DEBUG("Playing COMBAT sound: " + soundName + " at volume " + std::to_string(volume), "AUDIO");
            }
            else
            {
                // Don't interrupt death sounds with regular sounds
                if (deathSoundEffect.getStatus() == sf::Sound::Playing)
                {
                    XYZEngine::LOG_DEBUG("Skipping sound (death sound playing): " + soundName, "AUDIO");
                    return;
                }
                
                // Play regular sound
                soundEffect.setBuffer(*buffer);
                soundEffect.setVolume(volume); // Apply volume
                soundEffect.play();
                XYZEngine::LOG_DEBUG("Playing sound: " + soundName + " at volume " + std::to_string(volume), "AUDIO");
            }
        }
        else
        {
            XYZEngine::LOG_WARNING("Sound not found: " + soundName, "AUDIO");
        }
    }
    
    // ===== LINE OF SIGHT CHECK =====
    
    bool GameStatePlay::HasLineOfSight(sf::Vector2f from, sf::Vector2f to) const
    {
        auto levelSystem = XYZEngine::LevelSystem::Instance();
        
        // Convert to grid coordinates
        sf::Vector2i gridFrom = levelSystem->WorldToGrid(from.x, from.y);
        sf::Vector2i gridTo = levelSystem->WorldToGrid(to.x, to.y);
        
        // Bresenham's line algorithm to check all tiles between from and to
        int x0 = gridFrom.x;
        int y0 = gridFrom.y;
        int x1 = gridTo.x;
        int y1 = gridTo.y;
        
        int dx = std::abs(x1 - x0);
        int dy = std::abs(y1 - y0);
        int sx = (x0 < x1) ? 1 : -1;
        int sy = (y0 < y1) ? 1 : -1;
        int err = dx - dy;
        
        int x = x0;
        int y = y0;
        
        while (true)
        {
            // Check if current tile blocks line of sight (wall = not walkable)
            if (!levelSystem->IsWalkable(x, y))
            {
                return false; // Wall blocks line of sight
            }
            
            // Check if there's a closed door
            if (levelSystem->IsDoor(x, y) && levelSystem->IsDoorClosed(x, y))
            {
                return false; // Closed door blocks line of sight
            }
            
            // Reached destination
            if (x == x1 && y == y1)
            {
                break;
            }
            
            // Bresenham step
            int e2 = 2 * err;
            if (e2 > -dy)
            {
                err -= dy;
                x += sx;
            }
            if (e2 < dx)
            {
                err += dx;
                y += sy;
            }
        }
        
        return true; // Clear line of sight
    }
    
    // ===== CAMERA SHAKE EFFECT =====
    
    void GameStatePlay::StartCameraShake(float duration, float intensity)
    {
        isCameraShaking = true;
        cameraShakeDuration = duration;
        cameraShakeTimer = 0.f;
        cameraShakeIntensity = intensity;
        cameraOriginalCenter = cameraView.getCenter();
    }
    
    // ===== DECORATION COLLISION =====
    
    bool GameStatePlay::IsPositionBlockedByDecoration(sf::Vector2f worldPos) const
    {
        for (const auto& decor : decorations)
        {
            // Calculate collision box for decoration based on type
            float collisionRadius;
            if (decor.type == "idol")
            {
                // For 256x256 idol sprite, use 230x230 collision box (almost full sprite)
                collisionRadius = 115.f; // Half of collision box (230/2 = 115)
            }
            else if (decor.type == "drop_pods")
            {
                // For 256x256 drop pods sprite, use same collision box as idol
                collisionRadius = 115.f; // Half of collision box (230/2 = 115)
            }
            else if (decor.type == "panzer")
            {
                // For 128x128 panzer sprite, use full collision box
                collisionRadius = 64.f; // Half of collision box (128/2 = 64)
            }
            else if (decor.type == "machinegun")
            {
                // For 64x64 machinegun sprite, use full collision box
                collisionRadius = 32.f; // Half of collision box (64/2 = 32)
            }
            else if (decor.type == "wall_2")
            {
                // For 128x128 wall (2) sprite, use full collision box
                collisionRadius = 64.f; // Half of collision box (128/2 = 64)
            }
            else if (decor.type == "F0")
            {
                // For F0 sprite, use standard collision box (assuming 64x64 tile)
                collisionRadius = 32.f; // Half of collision box (64/2 = 32)
            }
            else
            {
                // Default collision radius for unknown decorations
                collisionRadius = 32.f;
            }
            
            sf::Vector2f toDecor = worldPos - decor.position;
            float distX = std::abs(toDecor.x);
            float distY = std::abs(toDecor.y);
            
            // Check if position is inside decoration's collision box
            if (distX < collisionRadius && distY < collisionRadius)
            {
                return true; // Blocked by decoration
            }
        }
        
        return false; // Not blocked
    }
    
    // ===== LEVEL UP SYSTEM =====
    
    int GameStatePlay::GetExpForNextLevel() const
    {
        // Experience required for next level
        if (playerLevel == 1) return 100;
        if (playerLevel == 2) return 200;
        if (playerLevel == 3) return 300;
        return 999999; // Max level reached
    }
    
    void GameStatePlay::AddExperience(int amount)
    {
        if (playerLevel >= GameBalance::MAX_PLAYER_LEVEL) return; // Max level
        
        playerExp += amount;
        XYZEngine::LOG_INFO("Gained " + std::to_string(amount) + " XP | Total: " + 
                           std::to_string(playerExp) + "/" + std::to_string(GetExpForNextLevel()), "LEVEL");
        
        CheckLevelUp();
    }
    
    void GameStatePlay::CheckLevelUp()
    {
        if (playerLevel >= GameBalance::MAX_PLAYER_LEVEL) return; // Max level
        
        int expNeeded = GetExpForNextLevel();
        
        if (playerExp >= expNeeded)
        {
            // Level up!
            playerLevel++;
            playerExp = 0; // Reset experience to 0 for next level
            XYZEngine::LOG_INFO("LEVEL UP! Now level " + std::to_string(playerLevel) + " | XP reset to 0", "LEVEL");
            
            ShowLevelUpMenu();
        }
    }
    
    void GameStatePlay::ShowLevelUpMenu()
    {
        isLevelUpMenuOpen = true;
        levelUpSelectedOption = 0; // Default: HP
        XYZEngine::LOG_INFO("Level up menu opened", "UI");
    }
    
    void GameStatePlay::ApplyLevelUpChoice(int choice)
    {
        switch (choice)
        {
        case 0: // HP
            playerMaxHp += GameBalance::LEVEL_UP_HP_BONUS;
            playerHp += GameBalance::LEVEL_UP_HP_BONUS; // Also heal
            XYZEngine::LOG_INFO("HP increased! Max HP: " + std::to_string(playerMaxHp), "LEVEL");
            SpawnFloatingText("+10 MAX HP", playerPosition, sf::Color::Green);
            break;
            
        case 1: // Damage
            playerDamage += GameBalance::LEVEL_UP_DAMAGE_BONUS;
            XYZEngine::LOG_INFO("Damage increased! Damage: " + std::to_string(playerDamage), "LEVEL");
            SpawnFloatingText("+15 DAMAGE", playerPosition, sf::Color::Red);
            break;
            
        case 2: // Armor capacity
            playerMaxArmor += GameBalance::LEVEL_UP_ARMOR_BONUS; // Increase maximum armor (doesn't give armor immediately)
            XYZEngine::LOG_INFO("Armor capacity increased! Max: " + std::to_string(playerMaxArmor) + " (current: " + std::to_string(playerArmor) + ")", "LEVEL");
            SpawnFloatingText("+1 MAX ARMOR", playerPosition, sf::Color::Cyan);
            break;
        }
        
        isLevelUpMenuOpen = false;
        XYZEngine::LOG_INFO("Level up complete!", "LEVEL");
    }
    
    void GameStatePlay::DrawExpBar(sf::RenderWindow& window)
    {
        if (playerLevel >= GameBalance::MAX_PLAYER_LEVEL) return; // Max level - no XP bar
        
        // Position: top-left corner, below HP info (fixed screen position)
        float barWidth = 220.f;
        float barHeight = 18.f;
        float barX = 10.f; // Fixed screen position
        float barY = 40.f; // Below HP text (10 + 18 height + 12 spacing)
        
        int expNeeded = GetExpForNextLevel();
        float expPercent = static_cast<float>(playerExp) / static_cast<float>(expNeeded);
        
        // Background
        sf::RectangleShape background(sf::Vector2f(barWidth, barHeight));
        background.setPosition(barX, barY);
        background.setFillColor(sf::Color(40, 40, 40));
        background.setOutlineColor(sf::Color::White);
        background.setOutlineThickness(1.f);
        window.draw(background);
        
        // Filled part
        if (expPercent > 0.f)
        {
            sf::RectangleShape fill(sf::Vector2f(barWidth * expPercent, barHeight));
            fill.setPosition(barX, barY);
            fill.setFillColor(sf::Color(255, 215, 0)); // Gold color
            window.draw(fill);
        }
        
        // Text: "XP: 50/100" - positioned on the bar
        sf::Text expText;
        expText.setFont(debugFont);
        expText.setString("XP: " + std::to_string(playerExp) + "/" + std::to_string(expNeeded));
        expText.setCharacterSize(12);
        expText.setFillColor(sf::Color::White);
        expText.setOutlineColor(sf::Color::Black);
        expText.setOutlineThickness(1.5f);
        
        // Center text vertically on the bar
        sf::FloatRect textBounds = expText.getLocalBounds();
        expText.setPosition(barX + 5.f, barY + (barHeight / 2.f) - (textBounds.height / 2.f) - 2.f);
        window.draw(expText);
    }
    
    void GameStatePlay::DrawDialogueBox(sf::RenderWindow& window)
    {
        if (!playerDialogue.isActive) return;
        
        // White rectangular dialogue box above player (speech bubble style)
        float boxWidth = 250.f;
        float boxHeight = 50.f;
        float offsetY = -80.f; // Above health bar (which is at -40)
        
        // Background box (white with slight transparency)
        sf::RectangleShape dialogueBox(sf::Vector2f(boxWidth, boxHeight));
        dialogueBox.setPosition(playerPosition.x - boxWidth / 2.f, playerPosition.y + offsetY);
        dialogueBox.setFillColor(sf::Color(255, 255, 255, 230)); // White, slightly transparent
        dialogueBox.setOutlineColor(sf::Color(0, 0, 0)); // Black outline
        dialogueBox.setOutlineThickness(2.f);
        window.draw(dialogueBox);
        
        // Text inside dialogue box
        sf::Text dialogueText;
        dialogueText.setFont(debugFont);
        dialogueText.setString(playerDialogue.text);
        dialogueText.setCharacterSize(20);
        dialogueText.setFillColor(sf::Color::Black); // Black text on white background
        dialogueText.setStyle(sf::Text::Bold);
        
        // Center text inside box
        sf::FloatRect textBounds = dialogueText.getLocalBounds();
        dialogueText.setOrigin(textBounds.width / 2.f, textBounds.height / 2.f);
        dialogueText.setPosition(playerPosition.x, playerPosition.y + offsetY + boxHeight / 2.f - 5.f);
        window.draw(dialogueText);
    }
    
    void GameStatePlay::DrawLevelUpMenu(sf::RenderWindow& window)
    {
        if (!isLevelUpMenuOpen) return;
        
        // Semi-transparent overlay (full screen) - more transparent
        sf::RectangleShape overlay(sf::Vector2f(800.f, 600.f));
        overlay.setPosition(playerPosition.x - 400.f, playerPosition.y - 300.f);
        overlay.setFillColor(sf::Color(0, 0, 0, 100)); // More transparent (was 180, now 100)
        window.draw(overlay);
        
        // Menu panel (center)
        float panelWidth = 400.f;
        float panelHeight = 300.f;
        sf::RectangleShape panel(sf::Vector2f(panelWidth, panelHeight));
        panel.setPosition(playerPosition.x - panelWidth / 2.f, playerPosition.y - panelHeight / 2.f);
        panel.setFillColor(sf::Color(30, 30, 30, 250));
        panel.setOutlineColor(sf::Color(255, 215, 0)); // Gold outline
        panel.setOutlineThickness(4.f);
        window.draw(panel);
        
        // Title: "LEVEL UP!"
        sf::Text titleText;
        titleText.setFont(debugFont);
        titleText.setString("LEVEL UP!");
        titleText.setCharacterSize(48);
        titleText.setFillColor(sf::Color(255, 215, 0)); // Gold
        titleText.setOutlineColor(sf::Color::Black);
        titleText.setOutlineThickness(2.f);
        sf::FloatRect titleBounds = titleText.getLocalBounds();
        titleText.setOrigin(titleBounds.width / 2.f, 0.f);
        titleText.setPosition(playerPosition.x, playerPosition.y - 120.f);
        window.draw(titleText);
        
        // Level number
        sf::Text levelText;
        levelText.setFont(debugFont);
        levelText.setString("LEVEL " + std::to_string(playerLevel));
        levelText.setCharacterSize(32);
        levelText.setFillColor(sf::Color::White);
        levelText.setOutlineColor(sf::Color::Black);
        levelText.setOutlineThickness(2.f);
        sf::FloatRect levelBounds = levelText.getLocalBounds();
        levelText.setOrigin(levelBounds.width / 2.f, 0.f);
        levelText.setPosition(playerPosition.x, playerPosition.y - 70.f);
        window.draw(levelText);
        
        // Options
        std::string options[3] = {
            "+10 MAX HP",
            "+15 DAMAGE",
            "+1 MAX ARMOR"
        };
        
        float optionY = playerPosition.y - 20.f;
        float optionSpacing = 40.f;
        
        for (int i = 0; i < 3; i++)
        {
            sf::Text optionText;
            optionText.setFont(debugFont);
            optionText.setString(options[i]);
            optionText.setCharacterSize(28);
            
            // Highlight selected option
            if (i == levelUpSelectedOption)
            {
                optionText.setFillColor(sf::Color::Yellow);
                optionText.setScale(1.2f, 1.2f);
            }
            else
            {
                optionText.setFillColor(sf::Color::White);
            }
            
            optionText.setOutlineColor(sf::Color::Black);
            optionText.setOutlineThickness(2.f);
            
            sf::FloatRect bounds = optionText.getLocalBounds();
            optionText.setOrigin(bounds.width / 2.f, 0.f);
            optionText.setPosition(playerPosition.x, optionY + i * optionSpacing);
            window.draw(optionText);
        }
        
        // Hint
        sf::Text hintText;
        hintText.setFont(debugFont);
        hintText.setString("MOUSE: Hover & Click | ENTER: Choose");
        hintText.setCharacterSize(18);
        hintText.setFillColor(sf::Color(200, 200, 200));
        hintText.setOutlineColor(sf::Color::Black);
        hintText.setOutlineThickness(1.f);
        sf::FloatRect hintBounds = hintText.getLocalBounds();
        hintText.setOrigin(hintBounds.width / 2.f, 0.f);
        hintText.setPosition(playerPosition.x, playerPosition.y + 100.f);
        window.draw(hintText);
    }
}
