#include "GameStateTest.h"
#include "Game.h"
#include "Application.h"
#include "../XYZEngine/ResourceSystem.h"
#include "../XYZEngine/Logger.h"
#include <algorithm>

namespace XYZRoguelike
{
    GameStateTest::GameStateTest()
        : currentDirection(Direction::Down)
        , isMoving(false)
        , moveSpeed(200.f)
        , playerPosition(1920.f / 2.f, 1080.f / 2.f)
    {
        XYZEngine::LOG_INFO("GameStateTest constructor", "GAME");
    }

    GameStateTest::~GameStateTest()
    {
        XYZEngine::LOG_INFO("GameStateTest destructor", "GAME");
    }

    void GameStateTest::Init()
    {
        XYZEngine::LOG_INFO("=== SPRITE ANIMATION TEST INIT START ===", "GAME");
        
        try
        {
            LoadAnimations();
            XYZEngine::LOG_INFO("Animations loaded", "GAME");

        // Set initial sprite (down idle)
        if (!animations[(int)Direction::Down].frames.empty())
        {
            playerSprite.setTexture(*animations[(int)Direction::Down].frames[0]);
            playerSprite.setScale(4.f, 4.f); // Scale x4 to see better
            playerSprite.setOrigin(16.f, 16.f); // Center origin
        }

        // Load debug font
        debugFont.loadFromFile("Resources/Fonts/Roboto-Regular.ttf");
        debugText.setFont(debugFont);
        debugText.setCharacterSize(24);
        debugText.setFillColor(sf::Color::White);
        debugText.setOutlineColor(sf::Color::Black);
        debugText.setOutlineThickness(2.f);
        debugText.setPosition(50.f, 50.f);

            XYZEngine::LOG_INFO("=== CONTROLS ===", "GAME");
            XYZEngine::LOG_INFO("WASD - Move (with animation)", "GAME");
            XYZEngine::LOG_INFO("Arrow Keys - Change direction (no movement)", "GAME");
            XYZEngine::LOG_INFO("ESC - Exit test", "GAME");
            XYZEngine::LOG_INFO("=== INIT COMPLETE ===", "GAME");
        }
        catch (const std::exception& e)
        {
            XYZEngine::LOG_ERROR("Exception in Init: " + std::string(e.what()), "GAME");
        }
    }

    void GameStateTest::Shutdown()
    {
        auto resourceSystem = XYZEngine::ResourceSystem::Instance();
        
        // Delete all loaded textures
        resourceSystem->DeleteSharedTexture("player_up_idle");
        resourceSystem->DeleteSharedTexture("player_up_walk_1");
        resourceSystem->DeleteSharedTexture("player_up_walk_2");
        
        resourceSystem->DeleteSharedTexture("player_down_idle");
        resourceSystem->DeleteSharedTexture("player_down_walk_1");
        resourceSystem->DeleteSharedTexture("player_down_walk_2");
        
        resourceSystem->DeleteSharedTexture("player_left_idle");
        resourceSystem->DeleteSharedTexture("player_left_walk_1");
        resourceSystem->DeleteSharedTexture("player_left_walk_2");
        resourceSystem->DeleteSharedTexture("player_left_walk_3");
        
        resourceSystem->DeleteSharedTexture("player_right_idle");
        resourceSystem->DeleteSharedTexture("player_right_walk_1");
        resourceSystem->DeleteSharedTexture("player_right_walk_2");
        resourceSystem->DeleteSharedTexture("player_right_walk_3");
        
        XYZEngine::LOG_INFO("GameStateTest shutdown", "GAME");
    }

    void GameStateTest::LoadAnimations()
    {
        auto resourceSystem = XYZEngine::ResourceSystem::Instance();

        // UP animation (idle + 2 walk frames)
        resourceSystem->LoadTexture("player_up_idle", "Resources/Textures/Player/player_up_idle.png", false);
        
        auto upIdle = resourceSystem->GetTextureShared("player_up_idle");
        if (upIdle)
        {
            animations[(int)Direction::Up].frames.push_back(upIdle);
        }
        
        resourceSystem->LoadTexture("player_up_walk_1", "Resources/Textures/Player/player_up_walk_1.png", false);
        auto upWalk1 = resourceSystem->GetTextureShared("player_up_walk_1");
        if (upWalk1)
        {
            animations[(int)Direction::Up].frames.push_back(upWalk1);
        }
        
        resourceSystem->LoadTexture("player_up_walk_2", "Resources/Textures/Player/player_up_walk_2.png", false);
        auto upWalk2 = resourceSystem->GetTextureShared("player_up_walk_2");
        if (upWalk2)
        {
            animations[(int)Direction::Up].frames.push_back(upWalk2);
        }
        
        animations[(int)Direction::Up].currentFrame = 0;
        animations[(int)Direction::Up].frameTime = 0.15f;
        animations[(int)Direction::Up].frameTimer = 0.f;

        // DOWN animation (idle + 2 walk frames)
        resourceSystem->LoadTexture("player_down_idle", "Resources/Textures/Player/player_down_idle.png", false);
        auto downIdle = resourceSystem->GetTextureShared("player_down_idle");
        if (downIdle) animations[(int)Direction::Down].frames.push_back(downIdle);
        
        resourceSystem->LoadTexture("player_down_walk_1", "Resources/Textures/Player/player_down_walk_1.png", false);
        auto downWalk1 = resourceSystem->GetTextureShared("player_down_walk_1");
        if (downWalk1) animations[(int)Direction::Down].frames.push_back(downWalk1);
        
        resourceSystem->LoadTexture("player_down_walk_2", "Resources/Textures/Player/player_down_walk_2.png", false);
        auto downWalk2 = resourceSystem->GetTextureShared("player_down_walk_2");
        if (downWalk2) animations[(int)Direction::Down].frames.push_back(downWalk2);
        
        animations[(int)Direction::Down].currentFrame = 0;
        animations[(int)Direction::Down].frameTime = 0.15f;
        animations[(int)Direction::Down].frameTimer = 0.f;

        // LEFT animation (idle + 3 walk frames)
        resourceSystem->LoadTexture("player_left_idle", "Resources/Textures/Player/player_left_idle.png", false);
        auto leftIdle = resourceSystem->GetTextureShared("player_left_idle");
        if (leftIdle) animations[(int)Direction::Left].frames.push_back(leftIdle);
        
        resourceSystem->LoadTexture("player_left_walk_1", "Resources/Textures/Player/player_left_walk_1.png", false);
        auto leftWalk1 = resourceSystem->GetTextureShared("player_left_walk_1");
        if (leftWalk1) animations[(int)Direction::Left].frames.push_back(leftWalk1);
        
        resourceSystem->LoadTexture("player_left_walk_2", "Resources/Textures/Player/player_left_walk_2.png", false);
        auto leftWalk2 = resourceSystem->GetTextureShared("player_left_walk_2");
        if (leftWalk2) animations[(int)Direction::Left].frames.push_back(leftWalk2);
        
        resourceSystem->LoadTexture("player_left_walk_3", "Resources/Textures/Player/player_left_walk_3.png", false);
        auto leftWalk3 = resourceSystem->GetTextureShared("player_left_walk_3");
        if (leftWalk3) animations[(int)Direction::Left].frames.push_back(leftWalk3);
        
        animations[(int)Direction::Left].currentFrame = 0;
        animations[(int)Direction::Left].frameTime = 0.15f;
        animations[(int)Direction::Left].frameTimer = 0.f;

        // RIGHT animation (idle + 3 walk frames)
        resourceSystem->LoadTexture("player_right_idle", "Resources/Textures/Player/player_right_idle.png", false);
        auto rightIdle = resourceSystem->GetTextureShared("player_right_idle");
        if (rightIdle) animations[(int)Direction::Right].frames.push_back(rightIdle);
        
        resourceSystem->LoadTexture("player_right_walk_1", "Resources/Textures/Player/player_right_walk_1.png", false);
        auto rightWalk1 = resourceSystem->GetTextureShared("player_right_walk_1");
        if (rightWalk1) animations[(int)Direction::Right].frames.push_back(rightWalk1);
        
        resourceSystem->LoadTexture("player_right_walk_2", "Resources/Textures/Player/player_right_walk_2.png", false);
        auto rightWalk2 = resourceSystem->GetTextureShared("player_right_walk_2");
        if (rightWalk2) animations[(int)Direction::Right].frames.push_back(rightWalk2);
        
        resourceSystem->LoadTexture("player_right_walk_3", "Resources/Textures/Player/player_right_walk_3.png", false);
        auto rightWalk3 = resourceSystem->GetTextureShared("player_right_walk_3");
        if (rightWalk3) animations[(int)Direction::Right].frames.push_back(rightWalk3);
        
        animations[(int)Direction::Right].currentFrame = 0;
        animations[(int)Direction::Right].frameTime = 0.15f;
        animations[(int)Direction::Right].frameTimer = 0.f;

        int totalFrames = static_cast<int>(animations[0].frames.size() + animations[1].frames.size() + 
                         animations[2].frames.size() + animations[3].frames.size());
        XYZEngine::LOG_INFO("Animations loaded. Total frames: " + std::to_string(totalFrames), "GAME");
    }

    void GameStateTest::HandleWindowEvent(const sf::Event& event)
    {
        if (event.type == sf::Event::KeyPressed)
        {
            switch (event.key.code)
            {
            // Arrow Keys - just change direction without movement
            case sf::Keyboard::Up:
                SetDirection(Direction::Up);
                XYZEngine::LOG_INFO("Direction: UP", "GAME");
                break;

            case sf::Keyboard::Down:
                SetDirection(Direction::Down);
                XYZEngine::LOG_INFO("Direction: DOWN", "GAME");
                break;

            case sf::Keyboard::Left:
                SetDirection(Direction::Left);
                XYZEngine::LOG_INFO("Direction: LEFT", "GAME");
                break;

            case sf::Keyboard::Right:
                SetDirection(Direction::Right);
                XYZEngine::LOG_INFO("Direction: RIGHT", "GAME");
                break;

            case sf::Keyboard::Escape:
                Application::Instance().GetGame().ExitGame();
                XYZEngine::LOG_INFO("Exiting test...", "GAME");
                break;
            }
        }
    }

    void GameStateTest::Update(float timeDelta)
    {
        UpdateMovement(timeDelta);
        
        if (isMoving)
        {
            UpdateAnimation(timeDelta);
        }
        else
        {
            // Reset to idle frame when not moving
            animations[(int)currentDirection].currentFrame = 0;
            animations[(int)currentDirection].frameTimer = 0.f;
            if (!animations[(int)currentDirection].frames.empty())
            {
                playerSprite.setTexture(*animations[(int)currentDirection].frames[0]);
            }
        }

        // Update sprite position
        playerSprite.setPosition(playerPosition);

        // Update debug text
        std::string directionName[] = { "UP", "DOWN", "LEFT", "RIGHT" };
        std::string moveStatus = isMoving ? "MOVING" : "IDLE";
        int frameCount = static_cast<int>(animations[(int)currentDirection].frames.size());
        int currentFrame = animations[(int)currentDirection].currentFrame;
        
        debugText.setString(
            "SPRITE ANIMATION TEST\n\n" +
            std::string("Direction: ") + directionName[(int)currentDirection] + "\n" +
            "State: " + moveStatus + "\n" +
            "Frame: " + std::to_string(currentFrame + 1) + "/" + std::to_string(frameCount) + "\n\n" +
            "Controls:\n" +
            "WASD - Move with animation\n" +
            "Arrow Keys - Change direction\n" +
            "ESC - Exit"
        );
    }
    
    void GameStateTest::UpdateMovement(float timeDelta)
    {
        isMoving = false;
        sf::Vector2f movement(0.f, 0.f);

        // WASD for movement
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W))
        {
            movement.y -= moveSpeed * timeDelta;
            SetDirection(Direction::Up);
            isMoving = true;
        }
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::S))
        {
            movement.y += moveSpeed * timeDelta;
            SetDirection(Direction::Down);
            isMoving = true;
        }
        
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
        {
            movement.x -= moveSpeed * timeDelta;
            SetDirection(Direction::Left);
            isMoving = true;
        }
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
        {
            movement.x += moveSpeed * timeDelta;
            SetDirection(Direction::Right);
            isMoving = true;
        }

        playerPosition += movement;

        // Keep player on screen
        playerPosition.x = std::max(64.f, std::min(playerPosition.x, 1920.f - 64.f));
        playerPosition.y = std::max(64.f, std::min(playerPosition.y, 1080.f - 64.f));
    }

    void GameStateTest::Draw(sf::RenderWindow& window)
    {
        // Black background
        window.clear(sf::Color(20, 20, 20));

        // Draw player sprite in center (scaled x4 to see clearly)
        window.draw(playerSprite);

        // Draw debug info
        window.draw(debugText);
    }

    void GameStateTest::SetDirection(Direction dir)
    {
        // Only reset animation if direction actually changed
        if (currentDirection != dir)
        {
            currentDirection = dir;
            
            // Reset animation for new direction
            animations[(int)dir].currentFrame = 0;
            animations[(int)dir].frameTimer = 0.f;
            
            // Update sprite texture
            if (!animations[(int)dir].frames.empty())
            {
                playerSprite.setTexture(*animations[(int)dir].frames[0]);
            }
        }
    }

    void GameStateTest::UpdateAnimation(float timeDelta)
    {
        auto& anim = animations[(int)currentDirection];
        
        if (anim.frames.empty()) return;

        anim.frameTimer += timeDelta;
        
        if (anim.frameTimer >= anim.frameTime)
        {
            anim.frameTimer = 0.f;
            anim.currentFrame = (anim.currentFrame + 1) % anim.frames.size();
            
            // Update sprite texture
            playerSprite.setTexture(*anim.frames[anim.currentFrame]);
        }
    }
}
