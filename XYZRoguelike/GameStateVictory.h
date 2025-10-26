#pragma once
#include "GameStateData.h"
#include "Menu.h"
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

namespace XYZRoguelike
{
    class GameStateVictory : public GameStateData
    {
    public:
        GameStateVictory();
        virtual ~GameStateVictory();

        void Init() override;
        void Shutdown() override;
        void HandleWindowEvent(const sf::Event& event) override;
        void Update(float timeDelta) override;
        void Draw(sf::RenderWindow& window) override;

    private:
        void ApplyTextStyle(sf::Text& text, unsigned int size, bool isTitle = false);
        sf::Vector2f GetTextOrigin(const sf::Text& text, sf::Vector2f anchor);
        void PlaySound(const std::string& soundName);
        void UpdateSelectedItemText();

    private:
        sf::Font font;
        sf::Text titleText;
        sf::Text statsText;
        Menu menu;
        sf::Texture backgroundTexture;
        sf::Sprite backgroundSprite;
        sf::Sound soundEffect;
        sf::Sound winSound; // Sound for victory
        std::string previousSelectedItemText;
    };
}










