#pragma once
#include "GameStateData.h"
#include "Menu.h"
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <string>

namespace XYZRoguelike
{
    class GameStatePauseData : public GameStateData
    {
    public:
        void Init() override;
        void Shutdown() override;
        void HandleWindowEvent(const sf::Event& event) override;
        void Update(float timeDelta) override;
        void Draw(sf::RenderWindow& window) override;

    private:
        void UpdateMusicVolume();
        void ApplyTextStyle(sf::Text& text, unsigned int size, bool isTitle = false);
        void PlaySound(const std::string& soundName); // Play sound if sound option is enabled
        sf::Vector2f GetTextOrigin(const sf::Text& text, sf::Vector2f anchor) const
        {
            sf::FloatRect bounds = text.getLocalBounds();
            return sf::Vector2f(bounds.width * anchor.x, bounds.height * anchor.y);
        }

    private:
        sf::Font font;
        Menu menu;
        sf::Text titleText;
        
        // Semi-transparent overlay
        sf::RectangleShape overlay;
        
        // Sound effects
        sf::Sound soundEffect; // Reusable sound for playing sound effects
        
        // Volume tracking
        float soundVolume = 100.f; // Current sound volume (100, 50, or 0)
        float musicVolume = 100.f; // Current music volume (100, 50, or 0)
        
        // Track selected item for mouse hover sound
        std::string previousSelectedItemText;
        void UpdateSelectedItemText();
    };
}



