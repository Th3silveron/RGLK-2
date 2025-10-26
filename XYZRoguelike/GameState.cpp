#include "GameState.h"
#include "GameStateData.h"
#include "GameStateMainMenu.h"
#include "GameStatePlay.h"
#include "GameStateTest.h"
#include "GameStateGameOver.h"
#include "GameStateVictory.h"
#include "GameStatePause.h"

#include <assert.h>


namespace XYZRoguelike
{
	GameState::GameState(GameStateType type, bool isExclusivelyVisible) noexcept
		: type(type)
		, isExclusivelyVisible(isExclusivelyVisible)
	{
		switch (type)
		{
		case GameStateType::MainMenu:
		{
			data = std::make_shared<GameStateMainMenuData>();
			break;
		}
		case GameStateType::Play:
		{
			data = std::make_shared<GameStatePlay>();
			break;
		}
		case GameStateType::Test:
		{
			data = std::make_shared<GameStateTest>();
			break;
		}
		case GameStateType::GameOver:
		{
			data = std::make_shared<GameStateGameOver>();
			break;
		}
		case GameStateType::Victory:
		{
			data = std::make_shared<GameStateVictory>();
			break;
		}
		case GameStateType::Pause:
		{
			data = std::make_shared<GameStatePauseData>();
			break;
		}
		default:
			// Unknown game state type - this should not happen
			break;
		}
		if (data) {
			data->Init();
		}
	}

	GameState::~GameState() noexcept
	{
		if (data) {
			data = nullptr;
		}
	}

	void GameState::Update(float timeDelta)
	{
		if (data) {
			data->Update(timeDelta);
		}
	}

	void GameState::Draw(sf::RenderWindow& window)
	{
		if (data) {
			data->Draw(window);
		}
	}

	void GameState::HandleWindowEvent(sf::Event& event)
	{
		if (data) {
			data->HandleWindowEvent(event);
		}
	}
}