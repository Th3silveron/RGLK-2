#pragma once
#include "GameStateData.h"
#include <SFML/Graphics.hpp>
#include <vector>

namespace XYZRoguelike
{
    enum class Direction
    {
        Up = 0,
        Down = 1,
        Left = 2,
        Right = 3
    };

    class GameStateTest : public GameStateData
    {
    public:
        GameStateTest();
        virtual ~GameStateTest();

        void Init() override;
        void Shutdown() override;
        void HandleWindowEvent(const sf::Event& event) override;
        void Update(float timeDelta) override;
        void Draw(sf::RenderWindow& window) override;

    private:
        void LoadAnimations();
        void UpdateAnimation(float timeDelta);
        void UpdateMovement(float timeDelta);
        void SetDirection(Direction dir);

    private:
        sf::Sprite playerSprite;
        sf::Vector2f playerPosition;
        Direction currentDirection;
        
        // Movement
        float moveSpeed;
        bool isMoving;
        
        // Animation data
        struct AnimationData {
            std::vector<const sf::Texture*> frames;
            int currentFrame;
            float frameTime;
            float frameTimer;
        };
        
        AnimationData animations[4]; // up, down, left, right
        
        sf::Font debugFont;
        sf::Text debugText;
    };
}



