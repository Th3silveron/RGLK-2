#pragma once
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

namespace XYZEngine
{
    enum class TileTypeSimple
    {
        Floor,
        Wall,
        Door
    };

    enum class FloorVariant
    {
        Dirt,
        Wood,
        Stone
    };

    enum class DoorType
    {
        None,        // Not a door
        Gold,        // Gold door (opened by gold key)
        Blue,        // Blue door (opened by blue key)
        Exit         // Exit door (leads to next level)
    };

    struct Tile
    {
        TileTypeSimple type;
        FloorVariant floorVariant;
        sf::Sprite sprite;
        int gridX;
        int gridY;
        bool walkable;
        bool isOpen; // For doors: true = open, false = closed
        bool isExitDoor; // For exit door (leads to next level)
        DoorType doorType; // Type of door (Gold, Blue, Exit)
    };

    class LevelSystem
    {
    public:
        static LevelSystem* Instance();

        // Load level from file
        bool LoadLevel(const std::string& levelPath);
        
        // Clear current level
        void ClearLevel();

        // Get tile size (32x32)
        int GetTileSize() const { return tileSize; }

        // Get level dimensions
        int GetLevelWidth() const { return levelWidth; }
        int GetLevelHeight() const { return levelHeight; }

        // Check if tile is walkable at grid position
        bool IsWalkable(int gridX, int gridY) const;

        // Get world position from grid position
        sf::Vector2f GridToWorld(int gridX, int gridY) const;

        // Get grid position from world position
        sf::Vector2i WorldToGrid(float worldX, float worldY) const;

        // Draw all tiles
        void DrawTiles(sf::RenderWindow& window);
        
        // Door interaction
        bool IsDoor(int gridX, int gridY) const;
        bool IsDoorClosed(int gridX, int gridY) const;
        bool IsExitDoor(int gridX, int gridY) const;
        DoorType GetDoorType(int gridX, int gridY) const;
        void OpenDoor(int gridX, int gridY);

        // Spawn points
        sf::Vector2i GetPlayerSpawnPosition() const { return playerSpawnPos; }
        const std::vector<sf::Vector2i>& GetEnemySpawnPositions() const { return enemySpawnPositions; }
        
        // Item spawn points
        sf::Vector2i GetArmorSpawnPosition() const { return armorSpawnPos; }
        sf::Vector2i GetKeySpawnPosition() const { return keySpawnPos; }
        sf::Vector2i GetPotionSpawnPosition() const { return potionSpawnPos; }

    private:
        LevelSystem();
        ~LevelSystem();

        LevelSystem(const LevelSystem&) = delete;
        LevelSystem& operator=(const LevelSystem&) = delete;

        void LoadTileTextures();
        void CreateTile(int gridX, int gridY, char tileChar);
        FloorVariant GetRandomFloorVariant() const;

    private:
        int tileSize = 64; // Standard roguelike tile size
        int levelWidth = 0;
        int levelHeight = 0;

        std::vector<Tile> tiles;
        std::vector<std::vector<bool>> walkableMap; // 2D grid for pathfinding

        sf::Vector2i playerSpawnPos;
        std::vector<sf::Vector2i> enemySpawnPositions;
        
        // Item spawn positions
        sf::Vector2i armorSpawnPos;
        sf::Vector2i keySpawnPos;
        sf::Vector2i potionSpawnPos;

        // Tile textures
        bool texturesLoaded = false;
    };
}


