#include "pch.h"
#include "LevelSystem.h"
#include "Logger.h"
#include "ResourceSystem.h"
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>

namespace XYZEngine
{
    LevelSystem* LevelSystem::Instance()
    {
        static LevelSystem instance;
        return &instance;
    }

    LevelSystem::LevelSystem()
    {
        // Seed random for floor variants
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        
        LOG_INFO("LevelSystem initialized", "LEVEL");
    }

    LevelSystem::~LevelSystem()
    {
        ClearLevel();
        LOG_INFO("LevelSystem destroyed", "LEVEL");
    }

    bool LevelSystem::LoadLevel(const std::string& levelPath)
    {
        LOG_INFO("Loading level from: " + levelPath, "LEVEL");

        // Load textures if not loaded yet
        if (!texturesLoaded)
        {
            LoadTileTextures();
        }

        // Clear previous level
        ClearLevel();

        // Load level file
        std::ifstream file(levelPath);
        if (!file.is_open())
        {
            LOG_ERROR("Failed to open level file: " + levelPath, "LEVEL");
            return false;
        }

        std::vector<std::string> lines;
        std::string line;
        
        while (std::getline(file, line))
        {
            if (!line.empty())
            {
                lines.push_back(line);
            }
        }
        file.close();

        if (lines.empty())
        {
            LOG_ERROR("Level file is empty: " + levelPath, "LEVEL");
            return false;
        }

        // Set level dimensions
        levelHeight = static_cast<int>(lines.size());
        levelWidth = static_cast<int>(lines[0].length());

        // Initialize walkable map
        walkableMap.resize(levelHeight);
        for (int y = 0; y < levelHeight; y++)
        {
            walkableMap[y].resize(levelWidth, false);
        }

        // Clear spawn positions
        playerSpawnPos = sf::Vector2i(-1, -1);
        enemySpawnPositions.clear();
        armorSpawnPos = sf::Vector2i(-1, -1);
        keySpawnPos = sf::Vector2i(-1, -1);
        potionSpawnPos = sf::Vector2i(-1, -1);

        // Parse level and create tiles
        for (int y = 0; y < levelHeight; y++)
        {
            for (int x = 0; x < static_cast<int>(lines[y].length()); x++)
            {
                char tileChar = lines[y][x];
                CreateTile(x, y, tileChar);
            }
        }

        // Post-process: Auto-detect corner orientations ONLY for = and # walls
        // Manual corners (z, x, c, v) are already set
        // Corners are where horizontal (=) and vertical (#) walls meet
        // Example room:
        // 1======2
        // #++++++#
        // #++++++#
        // 4======3
        auto rs = ResourceSystem::Instance();
        
        for (auto& tile : tiles)
        {
            // Bounds checking for line access
            if (tile.gridY < 0 || tile.gridY >= static_cast<int>(lines.size()))
                continue;
            if (tile.gridX < 0 || tile.gridX >= static_cast<int>(lines[tile.gridY].length()))
                continue;
            
            char currentChar = lines[tile.gridY][tile.gridX];
            
            // Skip if not a wall character OR if it's a manual corner
            if (currentChar != '=' && currentChar != '#')
                continue;
            
            // Skip manual corners - they're already set
            if (currentChar == 'z' || currentChar == 'x' || currentChar == 'c' || currentChar == 'v')
                continue;
            
            // Get neighbors
            char above = ' ', below = ' ', left = ' ', right = ' ';
            
            if (tile.gridY > 0 && tile.gridX < static_cast<int>(lines[tile.gridY - 1].length()))
                above = lines[tile.gridY - 1][tile.gridX];
            
            if (tile.gridY < levelHeight - 1 && tile.gridX < static_cast<int>(lines[tile.gridY + 1].length()))
                below = lines[tile.gridY + 1][tile.gridX];
            
            if (tile.gridX > 0)
                left = lines[tile.gridY][tile.gridX - 1];
            
            if (tile.gridX < static_cast<int>(lines[tile.gridY].length()) - 1)
                right = lines[tile.gridY][tile.gridX + 1];
            
            // Detect corners based on where = and # meet
            // Top-left (x): = with # below and to the right
            if (currentChar == '=' && (below == '#' || below == 'O') && (right == '=' || right == 'D' || right == 'm' || right == 'B'))
            {
                tile.sprite.setTexture(*rs->GetTextureShared("wall_corner_LU"));
            }
            // Top-right (z): = with # below and to the left
            else if (currentChar == '=' && (below == '#' || below == 'O') && (left == '=' || left == 'D' || left == 'm' || left == 'B'))
            {
                tile.sprite.setTexture(*rs->GetTextureShared("wall_corner_RU"));
            }
            // Bottom-left (c): = with # above and to the right
            else if (currentChar == '=' && (above == '#' || above == 'O') && (right == '=' || right == 'D' || right == 'm' || right == 'B'))
            {
                tile.sprite.setTexture(*rs->GetTextureShared("wall_corner_LD"));
            }
            // Bottom-right (v): = with # above and to the left
            else if (currentChar == '=' && (above == '#' || above == 'O') && (left == '=' || left == 'D' || left == 'm' || left == 'B'))
            {
                tile.sprite.setTexture(*rs->GetTextureShared("wall_corner_RD"));
            }
        }

        LOG_INFO("Level loaded: " + std::to_string(levelWidth) + "x" + std::to_string(levelHeight), "LEVEL");
        LOG_INFO("Player spawn: (" + std::to_string(playerSpawnPos.x) + ", " + std::to_string(playerSpawnPos.y) + ")", "LEVEL");
        LOG_INFO("Enemy spawns: " + std::to_string(enemySpawnPositions.size()), "LEVEL");

        return true;
    }

    void LevelSystem::ClearLevel()
    {
        tiles.clear();
        walkableMap.clear();
        
        levelWidth = 0;
        levelHeight = 0;
        playerSpawnPos = sf::Vector2i(-1, -1);
        enemySpawnPositions.clear();
        armorSpawnPos = sf::Vector2i(-1, -1);
        keySpawnPos = sf::Vector2i(-1, -1);
        potionSpawnPos = sf::Vector2i(-1, -1);

        LOG_DEBUG("Level cleared", "LEVEL");
    }

    void LevelSystem::LoadTileTextures()
    {
        auto rs = ResourceSystem::Instance();

        // Load floor textures
        rs->LoadTexture("floor_dirt", "Resources/Textures/Tiles/Floor/floor_dirt.png", false);
        rs->LoadTexture("floor_wood", "Resources/Textures/Tiles/Floor/floor_wood.png", false);
        rs->LoadTexture("floor_stone", "Resources/Textures/Tiles/Floor/floor_stone_1.png", false);

        // Load wall textures
        rs->LoadTexture("wall_vertical", "Resources/Textures/Tiles/Walls/wall_vertical.png", false);
        rs->LoadTexture("wall_horizontal", "Resources/Textures/Tiles/Walls/wall_horizontal.png", false);
        
        // Load wall corner textures
        rs->LoadTexture("wall_corner_LU", "Resources/Textures/Tiles/Walls/wall_corner_LU.png", false);
        rs->LoadTexture("wall_corner_LD", "Resources/Textures/Tiles/Walls/wall_corner_LD.png", false);
        rs->LoadTexture("wall_corner_RU", "Resources/Textures/Tiles/Walls/wall_corner_RU.png", false);
        rs->LoadTexture("wall_corner_RD", "Resources/Textures/Tiles/Walls/wall_corner_RD.png", false);
        
        // Load special wall textures
        rs->LoadTexture("T1", "Resources/Textures/Tiles/Walls/T1.png", false);

        // Load door textures (gold doors)
        rs->LoadTexture("door_vertical_closed", "Resources/Textures/Tiles/Doors/door_vertical_closed.png", false);
        rs->LoadTexture("door_vertical_open", "Resources/Textures/Tiles/Doors/door_vertical_open.png", false);
        rs->LoadTexture("door_horizontal_closed", "Resources/Textures/Tiles/Doors/door_horizontal_closed.png", false);
        rs->LoadTexture("door_horizontal_open", "Resources/Textures/Tiles/Doors/door_horizontal_open.png", false);
        
        // Load blue door textures
        rs->LoadTexture("door_vertical_closed_blue", "Resources/Textures/Tiles/Doors/door_vertical_closed_blue.png", false);
        rs->LoadTexture("door_vertical_open_blue", "Resources/Textures/Tiles/Doors/door_vertical_open_blue.png", false);
        rs->LoadTexture("door_horizontal_closed_blue", "Resources/Textures/Tiles/Doors/door_horizontal_closed_blue.png", false);
        rs->LoadTexture("door_horizontal_open_blue", "Resources/Textures/Tiles/Doors/door_horizontal_open_blue.png", false);

        texturesLoaded = true;
        LOG_INFO("Tile textures loaded", "LEVEL");
    }

    FloorVariant LevelSystem::GetRandomFloorVariant() const
    {
        // Временно: весь пол каменный для проверки
        return FloorVariant::Stone;
        
        /* Оригинальная рандомизация:
        int random = std::rand() % 3;
        switch (random)
        {
        case 0: return FloorVariant::Dirt;
        case 1: return FloorVariant::Wood;
        case 2: return FloorVariant::Stone;
        default: return FloorVariant::Dirt;
        }
        */
    }

    void LevelSystem::CreateTile(int gridX, int gridY, char tileChar)
    {
        Tile tile;
        tile.gridX = gridX;
        tile.gridY = gridY;
        tile.isOpen = false; // Doors start closed
        tile.isExitDoor = false; // Not exit door by default
        tile.doorType = DoorType::None; // Default: not a door
        
        auto rs = ResourceSystem::Instance();
        sf::Vector2f worldPos = GridToWorld(gridX, gridY);
        
        // Parse tile type and set properties
        switch (tileChar)
        {
        case '#': // Wall (vertical)
            tile.type = TileTypeSimple::Wall;
            tile.floorVariant = FloorVariant::Dirt;
            tile.sprite.setTexture(*rs->GetTextureShared("wall_vertical"));
            tile.walkable = false;
            walkableMap[gridY][gridX] = false;
            break;
            
        case '=': // Wall (horizontal)
            tile.type = TileTypeSimple::Wall;
            tile.floorVariant = FloorVariant::Dirt;
            tile.sprite.setTexture(*rs->GetTextureShared("wall_horizontal"));
            tile.walkable = false;
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'z': // Wall corner - Right-Up (RU)
            tile.type = TileTypeSimple::Wall;
            tile.floorVariant = FloorVariant::Dirt;
            tile.sprite.setTexture(*rs->GetTextureShared("wall_corner_RU"));
            tile.walkable = false;
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'x': // Wall corner - Left-Up (LU)
            tile.type = TileTypeSimple::Wall;
            tile.floorVariant = FloorVariant::Dirt;
            tile.sprite.setTexture(*rs->GetTextureShared("wall_corner_LU"));
            tile.walkable = false;
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'c': // Wall corner - Left-Down (LD)
            tile.type = TileTypeSimple::Wall;
            tile.floorVariant = FloorVariant::Dirt;
            tile.sprite.setTexture(*rs->GetTextureShared("wall_corner_LD"));
            tile.walkable = false;
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'v': // Wall corner - Right-Down (RD)
            tile.type = TileTypeSimple::Wall;
            tile.floorVariant = FloorVariant::Dirt;
            tile.sprite.setTexture(*rs->GetTextureShared("wall_corner_RD"));
            tile.walkable = false;
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'T': // Special wall - T1 texture
            tile.type = TileTypeSimple::Wall;
            tile.floorVariant = FloorVariant::Dirt;
            tile.sprite.setTexture(*rs->GetTextureShared("T1"));
            tile.walkable = false;
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'm': // EXIT door (horizontal, closed) - special marker
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = false;
            tile.isExitDoor = true; // This is the exit!
            tile.doorType = DoorType::Exit;
            tile.sprite.setTexture(*rs->GetTextureShared("door_horizontal_closed"));
            tile.walkable = false;
            walkableMap[gridY][gridX] = false;
            break;

        case '.': // Floor
            tile.type = TileTypeSimple::Floor;
            tile.floorVariant = GetRandomFloorVariant();
            
            // Set texture based on floor variant
            switch (tile.floorVariant)
            {
            case FloorVariant::Dirt:
                tile.sprite.setTexture(*rs->GetTextureShared("floor_dirt"));
                break;
            case FloorVariant::Wood:
                tile.sprite.setTexture(*rs->GetTextureShared("floor_wood"));
                break;
            case FloorVariant::Stone:
                tile.sprite.setTexture(*rs->GetTextureShared("floor_stone"));
                break;
            }
            
            tile.walkable = true;
            walkableMap[gridY][gridX] = true;
            break;

        case 'D': // Door (horizontal, closed) - GOLD
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = false;
            tile.doorType = DoorType::Gold;
            tile.sprite.setTexture(*rs->GetTextureShared("door_horizontal_closed"));
            tile.walkable = false; // Закрытая дверь непроходима
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'B': // Door (horizontal, open) - GOLD
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = true;
            tile.doorType = DoorType::Gold;
            tile.sprite.setTexture(*rs->GetTextureShared("door_horizontal_open"));
            tile.walkable = true; // Открытая дверь проходима
            walkableMap[gridY][gridX] = true;
            break;
            
        case 'L': // Door (vertical, closed) - GOLD
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = false;
            tile.doorType = DoorType::Gold;
            tile.sprite.setTexture(*rs->GetTextureShared("door_vertical_closed"));
            tile.walkable = false; // Закрытая дверь непроходима
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'X': // EXIT door (horizontal, closed) - leads to next level!
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = false;
            tile.isExitDoor = true; // This is the exit!
            tile.doorType = DoorType::Exit;
            tile.sprite.setTexture(*rs->GetTextureShared("door_horizontal_closed"));
            tile.walkable = false;
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'd': // Door (vertical, open) - GOLD
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = true;
            tile.doorType = DoorType::Gold;
            tile.sprite.setTexture(*rs->GetTextureShared("door_vertical_open"));
            tile.walkable = true; // Открытая дверь проходима
            walkableMap[gridY][gridX] = true;
            break;
            
        case 'H': // Door (horizontal, closed) - GOLD
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = false;
            tile.doorType = DoorType::Gold;
            tile.sprite.setTexture(*rs->GetTextureShared("door_horizontal_closed"));
            tile.walkable = false; // Закрытая дверь непроходима
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'h': // Door (horizontal, open) - GOLD
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = true;
            tile.doorType = DoorType::Gold;
            tile.sprite.setTexture(*rs->GetTextureShared("door_horizontal_open"));
            tile.walkable = true; // Открытая дверь проходима
            walkableMap[gridY][gridX] = true;
            break;
            
        // === BLUE DOORS ===
        case 'Q': // Door (vertical, closed) - BLUE
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = false;
            tile.doorType = DoorType::Blue;
            tile.sprite.setTexture(*rs->GetTextureShared("door_vertical_closed_blue"));
            tile.walkable = false; // Закрытая дверь непроходима
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'q': // Door (vertical, open) - BLUE
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = true;
            tile.doorType = DoorType::Blue;
            tile.sprite.setTexture(*rs->GetTextureShared("door_vertical_open_blue"));
            tile.walkable = true; // Открытая дверь проходима
            walkableMap[gridY][gridX] = true;
            break;
            
        case 'W': // Door (horizontal, closed) - BLUE
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = false;
            tile.doorType = DoorType::Blue;
            tile.sprite.setTexture(*rs->GetTextureShared("door_horizontal_closed_blue"));
            tile.walkable = false; // Закрытая дверь непроходима
            walkableMap[gridY][gridX] = false;
            break;
            
        case 'w': // Door (horizontal, open) - BLUE
            tile.type = TileTypeSimple::Door;
            tile.floorVariant = FloorVariant::Stone;
            tile.isOpen = true;
            tile.doorType = DoorType::Blue;
            tile.sprite.setTexture(*rs->GetTextureShared("door_horizontal_open_blue"));
            tile.walkable = true; // Открытая дверь проходима
            walkableMap[gridY][gridX] = true;
            break;

        case 'P': // Player spawn
            tile.type = TileTypeSimple::Floor;
            tile.floorVariant = FloorVariant::Stone;
            tile.sprite.setTexture(*rs->GetTextureShared("floor_stone"));
            tile.walkable = true;
            walkableMap[gridY][gridX] = true;
            playerSpawnPos = sf::Vector2i(gridX, gridY);
            break;

        case 'E': // Enemy spawn
            tile.type = TileTypeSimple::Floor;
            tile.floorVariant = FloorVariant::Stone;
            tile.sprite.setTexture(*rs->GetTextureShared("floor_stone"));
            tile.walkable = true;
            walkableMap[gridY][gridX] = true;
            enemySpawnPositions.push_back(sf::Vector2i(gridX, gridY));
            break;
            
        case 'A': // Armor spawn
            tile.type = TileTypeSimple::Floor;
            tile.floorVariant = FloorVariant::Stone;
            tile.sprite.setTexture(*rs->GetTextureShared("floor_stone"));
            tile.walkable = true;
            walkableMap[gridY][gridX] = true;
            armorSpawnPos = sf::Vector2i(gridX, gridY);
            break;
            
        case 'K': // Key spawn
            tile.type = TileTypeSimple::Floor;
            tile.floorVariant = FloorVariant::Stone;
            tile.sprite.setTexture(*rs->GetTextureShared("floor_stone"));
            tile.walkable = true;
            walkableMap[gridY][gridX] = true;
            keySpawnPos = sf::Vector2i(gridX, gridY);
            break;
            
        case 'I': // Potion spawn (Item)
            tile.type = TileTypeSimple::Floor;
            tile.floorVariant = FloorVariant::Stone;
            tile.sprite.setTexture(*rs->GetTextureShared("floor_stone"));
            tile.walkable = true;
            walkableMap[gridY][gridX] = true;
            potionSpawnPos = sf::Vector2i(gridX, gridY);
            break;

        case ' ': // Empty space - don't create tile
        case '\t': // Tab - don't create tile
            // Пустое пространство - не создаем тайл вообще
            walkableMap[gridY][gridX] = false;
            return; // Don't add this tile to the tiles vector

        default: // Unknown character, treat as floor
            tile.type = TileTypeSimple::Floor;
            tile.floorVariant = FloorVariant::Stone;
            tile.sprite.setTexture(*rs->GetTextureShared("floor_stone"));
            tile.walkable = true;
            walkableMap[gridY][gridX] = true;
            break;
        }

        // Auto-scale 32x32 sprites to 64x64 (for backward compatibility)
        sf::Vector2u textureSize = tile.sprite.getTexture()->getSize();
        if (textureSize.x == 32 && textureSize.y == 32)
        {
            // Old 32x32 tiles - scale to 64x64
            tile.sprite.setScale(2.f, 2.f);
        }
        // All 64x64 tiles use default scale (1.0)

        // All tiles positioned the same way: top-left corner
        tile.sprite.setPosition(worldPos.x - tileSize / 2.f, worldPos.y - tileSize / 2.f);

        tiles.push_back(tile);
    }

    bool LevelSystem::IsWalkable(int gridX, int gridY) const
    {
        if (gridX < 0 || gridX >= levelWidth || gridY < 0 || gridY >= levelHeight)
        {
            return false;
        }
        return walkableMap[gridY][gridX];
    }

    sf::Vector2f LevelSystem::GridToWorld(int gridX, int gridY) const
    {
        return sf::Vector2f(
            static_cast<float>(gridX * tileSize + tileSize / 2),
            static_cast<float>(gridY * tileSize + tileSize / 2)
        );
    }

    sf::Vector2i LevelSystem::WorldToGrid(float worldX, float worldY) const
    {
        return sf::Vector2i(
            static_cast<int>(worldX / tileSize),
            static_cast<int>(worldY / tileSize)
        );
    }

    void LevelSystem::DrawTiles(sf::RenderWindow& window)
    {
        for (const auto& tile : tiles)
        {
            window.draw(tile.sprite);
        }
    }

    bool LevelSystem::IsDoor(int gridX, int gridY) const
    {
        for (const auto& tile : tiles)
        {
            if (tile.gridX == gridX && tile.gridY == gridY)
            {
                return tile.type == TileTypeSimple::Door;
            }
        }
        return false;
    }

    bool LevelSystem::IsDoorClosed(int gridX, int gridY) const
    {
        for (const auto& tile : tiles)
        {
            if (tile.gridX == gridX && tile.gridY == gridY && tile.type == TileTypeSimple::Door)
            {
                return !tile.isOpen;
            }
        }
        return false;
    }

    bool LevelSystem::IsExitDoor(int gridX, int gridY) const
    {
        for (const auto& tile : tiles)
        {
            if (tile.gridX == gridX && tile.gridY == gridY)
            {
                return tile.isExitDoor;
            }
        }
        return false;
    }

    DoorType LevelSystem::GetDoorType(int gridX, int gridY) const
    {
        for (const auto& tile : tiles)
        {
            if (tile.gridX == gridX && tile.gridY == gridY && tile.type == TileTypeSimple::Door)
            {
                return tile.doorType;
            }
        }
        return DoorType::None;
    }

    void LevelSystem::OpenDoor(int gridX, int gridY)
    {
        auto rs = ResourceSystem::Instance();
        
        for (auto& tile : tiles)
        {
            if (tile.gridX == gridX && tile.gridY == gridY && tile.type == TileTypeSimple::Door)
            {
                if (!tile.isOpen)
                {
                    tile.isOpen = true;
                    tile.walkable = true;
                    walkableMap[gridY][gridX] = true;
                    
                    // Change texture to open door based on door type
                    auto currentTexture = tile.sprite.getTexture();
                    
                    // Check door type and set appropriate open texture
                    if (tile.doorType == DoorType::Blue)
                    {
                        // Blue doors
                        if (currentTexture == rs->GetTextureShared("door_vertical_closed_blue"))
                        {
                            tile.sprite.setTexture(*rs->GetTextureShared("door_vertical_open_blue"));
                        }
                        else if (currentTexture == rs->GetTextureShared("door_horizontal_closed_blue"))
                        {
                            tile.sprite.setTexture(*rs->GetTextureShared("door_horizontal_open_blue"));
                        }
                        LOG_INFO("Blue door opened at (" + std::to_string(gridX) + ", " + std::to_string(gridY) + ")", "LEVEL");
                    }
                    else
                    {
                        // Gold doors (and exit doors)
                        if (currentTexture == rs->GetTextureShared("door_vertical_closed"))
                        {
                            tile.sprite.setTexture(*rs->GetTextureShared("door_vertical_open"));
                        }
                        else if (currentTexture == rs->GetTextureShared("door_horizontal_closed"))
                        {
                            tile.sprite.setTexture(*rs->GetTextureShared("door_horizontal_open"));
                        }
                        LOG_INFO("Gold door opened at (" + std::to_string(gridX) + ", " + std::to_string(gridY) + ")", "LEVEL");
                    }
                }
                return;
            }
        }
    }
}
