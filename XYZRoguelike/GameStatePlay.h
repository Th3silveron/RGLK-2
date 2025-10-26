#pragma once
#include "GameStateData.h"
#include "GameProgress.h"
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "../XYZEngine/GameObject.h"

namespace XYZRoguelike
{
    class GameStatePlay : public GameStateData
    {
    public:
        GameStatePlay();
        virtual ~GameStatePlay();

        void Init() override;
        void Shutdown() override;
        
        // Level progression
        void LoadNextLevel();
        
        // Static progress data for preserving between level transitions
        // Using GameProgress struct for better organization
        static GameProgress savedProgress;
        
        // Legacy static variables (kept for compatibility, but use savedProgress internally)
        static int savedHp;
        static int savedMaxHp;
        static std::vector<std::string> savedInventory;
        static int savedLevel;
        static int savedPlayerLevel; // Player RPG level (1-4)
        static int savedPlayerExp; // Current experience
        static int savedPlayerDamage; // Player attack damage
        static int savedPlayerMaxArmor; // Maximum armor capacity
        static int savedPlayerArmor; // Current armor segments
        void HandleWindowEvent(const sf::Event& event) override;
        void Update(float timeDelta) override;
        void Draw(sf::RenderWindow& window) override;

    private:
        void LoadLevel();
        void LoadPlayerAnimations();
        void LoadEnemies();
        void LoadItems();
        void LoadDecorations();
        void UpdatePlayerMovement(float timeDelta);
        void UpdatePlayerAnimation(float timeDelta);
        void StartAttack();
        void DrawHealthBar(sf::RenderWindow& window, sf::Vector2f position, int hp, int maxHp, float width);
        void DrawArmorBar(sf::RenderWindow& window, sf::Vector2f position, int armor);
        void SpawnFloatingText(const std::string& text, sf::Vector2f position, sf::Color color);
        void CheckDoorInteraction();
        bool HasKey(const std::string& keyType) const;
        void PlaySound(const std::string& soundName); // Play sound if sound option is enabled
        
        // Inventory helper functions
        bool HasItem(const std::string& itemType) const;
        void AddItem(const std::string& itemType);
        bool RemoveItem(const std::string& itemType); // Returns true if item was found and removed
        
        // Level up system
        void AddExperience(int amount);
        void CheckLevelUp();
        void ShowLevelUpMenu();
        void ApplyLevelUpChoice(int choice); // 0=HP, 1=Damage, 2=Armor
        void DrawLevelUpMenu(sf::RenderWindow& window);
        void DrawExpBar(sf::RenderWindow& window);
        void DrawDialogueBox(sf::RenderWindow& window); // Draw dialogue box above player
        void ShowDialogue(const std::string& text, float duration); // Show dialogue for specified duration
        int GetExpForNextLevel() const;
        bool IsPositionBlockedByDecoration(sf::Vector2f worldPos) const;
        bool HasLineOfSight(sf::Vector2f from, sf::Vector2f to) const; // Check if there's a clear line between two points (no walls/doors)

    private:
        // Item on map
        struct Item {
            sf::Sprite sprite;
            sf::Vector2f position;
            std::string type; // "potion_health", "key_gold", "armor_shield"
        };
        std::vector<Item> items;
        
        // Decoration on map
        struct Decoration {
            sf::Sprite sprite;
            sf::Vector2f position;
            std::string type; // Type of decoration (e.g., "idol")
        };
        std::vector<Decoration> decorations;
        
        // Floating text (popup notifications)
        struct FloatingText {
            std::string text;
            sf::Vector2f position;
            sf::Color color;
            float lifetime; // Time remaining before disappearing
            float totalLifetime; // Total duration
        };
        std::vector<FloatingText> floatingTexts;
        
        // Dialogue box (speech bubble above player)
        struct DialogueBox {
            std::string text;
            float lifetime; // Time remaining before disappearing
            float totalLifetime; // Total duration
            bool isActive;
        };
        DialogueBox playerDialogue;
        
        // Enemy on map
        struct Enemy {
            sf::Sprite sprite;
            sf::Vector2f position;
            sf::Vector2f homePosition; // Starting position (for return)
            int direction; // 0=up, 1=down, 2=left, 3=right
            int hp;
            int maxHp;
            bool isDead;
            bool isAttacking;
            float attackAnimTimer;
            int attackFrame;
            float attackCooldown; // Individual cooldown for this enemy
            // Death animation
            bool isPlayingDeathAnim;
            float deathAnimTimer;
            int deathFrame;
            // AI chase
            bool isChasing;
            float chaseTimer; // Time since last saw player
            // Walk animation
            bool isMoving;
            float walkAnimTimer;
            int walkFrame;
            // Spotted by player
            bool hasBeenSpotted; // Has this enemy been seen by player yet?
        };
        std::vector<Enemy> enemies;

    private:
        sf::Sprite playerSprite;
        sf::Vector2f playerPosition;
        sf::Vector2f attackOffset; // Visual offset during attack
        int currentDirection; // 0=up, 1=down, 2=left, 3=right
        float moveSpeed;
        bool isMoving;
        bool isAttacking;
        
        // Player stats
        int playerHp;
        int playerMaxHp;
        int playerArmor; // Current armor segments
        int playerMaxArmor; // Maximum armor segments (increased by level ups)
        int playerLevel; // RPG level (1-4)
        int playerExp; // Current experience points
        int playerDamage; // Attack damage
        
        // Level up menu
        bool isLevelUpMenuOpen;
        int levelUpSelectedOption; // 0=HP, 1=Damage, 2=Armor
        
        // Player death animation
        bool playerIsDead;
        bool isPlayingDeathAnim;
        float deathAnimTimer;
        int deathFrame;
        
        // Player inventory
        std::vector<std::string> inventory; // Simple inventory (keys, items)
        
        // Inventory UI
        struct InventorySlot {
            std::string itemType; // Empty string if slot is empty
            sf::RectangleShape background;
            sf::Sprite itemSprite;
            sf::FloatRect bounds; // For mouse click detection
            bool hasItem;
        };
        std::vector<InventorySlot> inventorySlots; // 6 slots
        bool isInventoryOpen;
        int selectedSlot;
        sf::RenderWindow* windowPtr; // Pointer to window for mouse coordinate conversion
        void DrawInventoryUI(sf::RenderWindow& window);
        void UpdateInventorySlots();
        void UseInventoryItem(int slotIndex);
        void HandleInventoryClick(const sf::Event& event);
        
        // Level progression
        int currentLevel; // 1, 2, or 3
        
        // Animation data
        struct AnimData {
            std::vector<const sf::Texture*> frames;
        };
        AnimData walkAnimations[4];   // up, down, left, right (walk)
        AnimData attackAnimations[4]; // up, down, left, right (attack)
        AnimData enemyWalkAnimations[4];   // up, down, left, right (for enemies)
        AnimData enemyAttackAnimations[4]; // up, down, left, right (enemy attacks)
        AnimData playerDeathAnim;  // Player death animation (3 frames)
        AnimData enemyDeathAnim;   // Enemy death animation (3 frames)
        
        // Helper function to load directional animations (up, down, left, right)
        void LoadDirectionalAnimation(const std::string& baseName, 
                                       const std::string& folder,
                                       const std::string& animType, // "walk" or "attack"
                                       AnimData animations[4],
                                       const int frameCounts[4]); // Frame count for each direction
        
        float animationTimer;
        int currentFrame;
        
        sf::Font debugFont;
        sf::Text debugText;
        sf::Text hintText; // For "Press E to open door" etc
        
        // Camera
        sf::View cameraView;
        
        // Camera shake effect (when player takes damage)
        bool isCameraShaking;
        float cameraShakeTimer;
        float cameraShakeDuration;
        float cameraShakeIntensity;
        sf::Vector2f cameraOriginalCenter;
        void StartCameraShake(float duration, float intensity);
        
        // Fog of War
        std::vector<std::vector<int>> explorationMap; // 0=unexplored, 1=explored, 2=visible
        float visionRadius; // Player's vision radius in tiles
        void UpdateFogOfWar();
        void DrawFogOfWar(sf::RenderWindow& window);
        
        // Damage visual effect
        bool showDamageFlash;
        float damageFlashTimer;
        float damageFlashDuration;
        
        // Sound effects
        sf::Sound soundEffect; // Reusable sound for playing sound effects
        sf::Sound deathSoundEffect; // Separate sound for death sounds (don't interrupt)
        sf::Sound pickupSoundEffect; // Separate sound for important pickups (key, armor)
        sf::Sound monsterSoundEffect; // Separate sound for monster sounds (spotted, etc.) - never interrupt!
        sf::Sound combatSoundEffect; // Separate sound for combat sounds (kick)
        sf::Sound damageSoundEffect; // Separate sound for damage - NEVER INTERRUPT!
        sf::Sound footstepSoundEffect; // Separate sound for footsteps
        std::string currentDeathSound; // Track if death sound is playing
        float soundVolume = 100.f; // Current sound volume (for consistency with menu)
        
        // Footstep system
        float footstepTimer = 0.f;
        float footstepInterval = 0.4f; // Time between footstep sounds
    };
}

