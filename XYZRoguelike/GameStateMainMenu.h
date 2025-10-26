#pragma once
#include "SFML/Graphics.hpp"
#include <SFML/Audio.hpp>
#include "GameStateData.h"
#include "Menu.h"
#include <string>

namespace XYZRoguelike
{
	class Game;

	class GameStateMainMenuData : public GameStateData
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
        void UpdateSelectedItemText(); // Update previousSelectedItemText after menu navigation
        sf::Vector2f GetTextOrigin(const sf::Text& text, sf::Vector2f anchor) const
        {
            sf::FloatRect bounds = text.getLocalBounds();
            return sf::Vector2f(bounds.width * anchor.x, bounds.height * anchor.y);
        }

    private:
        sf::Font font;
        Menu menu;
        sf::Text controlsText;
        
        // Background
        sf::Sprite backgroundSprite;
        
        // Sound effects
        sf::Sound soundEffect; // Reusable sound for playing sound effects
        
        // Volume tracking
        float soundVolume = 100.f; // Current sound volume (100, 50, or 0)
        float musicVolume = 100.f; // Current music volume (100, 50, or 0)
        
        // Mouse hover tracking (to play sound only when selection changes)
        std::string previousSelectedItemText = "";
    };
}
