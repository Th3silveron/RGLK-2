#include "Application.h"
#include <cstdlib>
#include <Logger.h>

using namespace XYZEngine;

namespace XYZRoguelike
{
	Application& Application::Instance()
	{
		static Application instance;
		return instance;
	}

	Application::Application()
	{
		try {
			// Initialize logger first
			Logger::Instance().Initialize("roguelike_game.log");
			Logger::Instance().SetLogLevel(LogLevel::INFO);
			LOG_INFO("Application starting...", "APPLICATION");
			
			// Init random number generator
			unsigned int seed = (unsigned int)time(nullptr); // Get current time as seed. You can also use any other number to fix randomization
			srand(seed);
			LOG_INFO("Random number generator initialized with seed: " + std::to_string(seed), "APPLICATION");
		}
		catch (const std::exception&) {
			// If logger fails, we can't log the error, so just continue
			// In a real application, you might want to show a message box
		}
	}

	Application::~Application()
	{
		try {
			LOG_INFO("Application shutting down...", "APPLICATION");
		}
		catch (...) {
			// Ignore logging errors during shutdown
		}
		
		try {
			Logger::Instance().Shutdown();
		}
		catch (...) {
			// Ignore logger shutdown errors
		}
	}

	void Application::Run()
	{
		try {
			// Create window with error handling
			window.create(sf::VideoMode(SETTINGS.SCREEN_WIDTH, SETTINGS.SCREEN_HEIGHT), SETTINGS.GAME_NAME);
			
			if (!window.isOpen()) {
				LOG_ERROR("Failed to create window with primary resolution, trying fallback", "APPLICATION");
				// Try with smaller resolution
				window.create(sf::VideoMode(800, 600), SETTINGS.GAME_NAME);
				
				if (!window.isOpen()) {
					LOG_ERROR("Failed to create window with fallback resolution", "APPLICATION");
					return;
				}
			}
			
			LOG_INFO("Window created successfully", "APPLICATION");
			
			// Init game clock
			sf::Clock gameClock;

			// Game loop
			while (window.isOpen()) {
				float startTime = gameClock.getElapsedTime().asSeconds();

				if (!window.isOpen()) {
					break;
				}
				
				game.UpdateGame(SETTINGS.TIME_PER_FRAME, window);

				float endTime = gameClock.getElapsedTime().asSeconds();
				float deltaTime = endTime - startTime;
				if (deltaTime < SETTINGS.TIME_PER_FRAME) {
					// Reduce framerate to not spam CPU and GPU
					sf::sleep(sf::seconds(SETTINGS.TIME_PER_FRAME - deltaTime));
				}
			}
		}
		catch (const std::exception& e) {
			LOG_ERROR("Exception in Application::Run(): " + std::string(e.what()), "APPLICATION");
		}
	}

	void Application::Exit()
	{
		LOG_INFO("Application exiting due to game over...", "APPLICATION");
		window.close();
	}

}

/*┌─┐ ─┐
　│▒│ /▒/
　│▒│/▒/
　│▒ /▒/─┬─┐
　│▒│▒|▒│▒│
┌┴─┴─┐-┘─┘
│▒┌──┘▒▒▒│
└┐▒▒▒▒▒▒┌┘
　 └┐▒▒▒▒┌┘*/