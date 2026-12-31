/********************************************************************
	Minecraft: Pocket Edition - Decompilation Project
	Copyright (C) 2023 iProgramInCpp

	The following code is licensed under the BSD 1 clause license.
	SPDX-License-Identifier: BSD-1-Clause
 ********************************************************************/

#include <cmath>

#include "GameControllerManager.hpp"
#include "client/app/Minecraft.hpp"

const float GameControllerManager::DIRECTION_X_THRESHOLD = 0.3f;
const float GameControllerManager::DIRECTION_Y_THRESHOLD = 0.3f;

float GameControllerManager::_rawStickX[2] = {};
float GameControllerManager::_rawStickY[2] = {};
std::vector<GameController::ButtonEvent> GameControllerManager::_inputs;
GameController::ButtonState GameControllerManager::_states[];
size_t GameControllerManager::_index = -1;

bool GameControllerManager::isTouchedValues[] = { false, false };
float GameControllerManager::stickValuesX[] = { 0.0f, 0.0f };
float GameControllerManager::stickValuesY[] = { 0.0f, 0.0f };
float GameControllerManager::triggerValues[] = { 0.0f, 0.0f };
bool GameControllerManager::inReset = true;

void GameControllerManager::feedButton(GameController::ButtonState state, GameController::EngineButtonID button)
{
	// Prevent Crashes
	if (button >= GameController::BUTTON_MAX || button < 0) {
		return;
	}

	Minecraft::SetInputMethod(InputMethod::CONTROLLER);

	GameController::ButtonEvent event;
	event.state = state;
	event.id = button;
	event.bAllowRemapping = false;

	_inputs.push_back(event);

	_states[button] = state;
}

bool GameControllerManager::next()
{
	if ((size_t)_index + 1 >= _inputs.size())
	{
		if (!_inputs.empty()) clear();
		return false;
	}

	_index++;
	return true;
}

GameController::EngineButtonID GameControllerManager::getEventButton()
{
	return _inputs[_index].id;
}

GameController::ButtonState GameControllerManager::getEventButtonState()
{
	return _inputs[_index].state;
}

bool GameControllerManager::isButtonDown(GameController::EngineButtonID button)
{
	if (button < 0 || button >= GameController::BUTTON_MAX)
		return false;

	return _states[button] == GameController::BTN_STATE_DOWN;
}

bool GameControllerManager::isValidStick(GameController::StickID stickId)
{
	// We have 2 'sticks' on the Xperia Play
	return stickId >= 1 && stickId <= 2;
}

float GameControllerManager::linearTransform(float a1, float a2, float a3, bool b)
{
	if (a1 < 0.0f)
		a2 = -a2;
	if (fabsf(a2) >= fabsf(a1))
		return 0.0f;

	float v5 = (a1 - fabsf(a2)) * a3;
	if (!b || fabsf(v5) <= 1.0f)
		return v5;
	if (v5 > 0.0f)
		return 1.0f;
	return -1.0f;
}

void GameControllerManager::feedStickX(GameController::StickID stickId, bool touched, float x)
{
	if (!isValidStick(stickId))
		return;

	int index = stickId - 1;
	_rawStickX[index] = x;
	_updateStick(index, touched);
}

void GameControllerManager::feedStickY(GameController::StickID stickId, bool touched, float y)
{
	if (!isValidStick(stickId))
		return;

	int index = stickId - 1;
	_rawStickY[index] = y;
	_updateStick(index, touched);
}

void GameControllerManager::_updateStick(int index, bool touched)
{
	const float deadzone = 0.15f;
	float x = _rawStickX[index];
	float y = _rawStickY[index];
	float magnitude = sqrtf(x * x + y * y);
	float directionMagnitude = magnitude;

	isTouchedValues[index] = touched;
	if (magnitude <= deadzone)
	{
		stickValuesX[index] = 0.0f;
		stickValuesY[index] = 0.0f;
	}
	else
	{
		if (magnitude > 1.0f)
			magnitude = 1.0f;
		float scaledMagnitude = (magnitude - deadzone) / (1.0f - deadzone);
		stickValuesX[index] = x / directionMagnitude * scaledMagnitude;
		stickValuesY[index] = y / directionMagnitude * scaledMagnitude;
		Minecraft::SetInputMethod(InputMethod::CONTROLLER);
	}
	inReset = false;
}

void GameControllerManager::feedStick(GameController::StickID stickId, bool touched, float x, float y)
{
	if (!isValidStick(stickId))
		return;

	int index = stickId - 1;
	_rawStickX[index] = x;
	_rawStickY[index] = y;
	_updateStick(index, touched);
}

void GameControllerManager::feedStick(GameController::StickID stickId, bool touched, const Vec2& vec)
{
	feedStick(stickId, touched, vec.x, vec.y);
}

float GameControllerManager::getX(GameController::StickID stickId)
{
	if (!isValidStick(stickId))
		return 0.0f;

	return stickValuesX[stickId - 1];
}

float GameControllerManager::getY(GameController::StickID stickId)
{
	if (!isValidStick(stickId))
		return 0.0f;

	return stickValuesY[stickId - 1];
}

float GameControllerManager::getTransformedX(GameController::StickID stickId, float a2, float a3, bool b)
{
	if (!isValidStick(stickId))
		return 0.0f;

	// @BUG: subtracting by 1? What if we're trying to grab stick 0?
	return linearTransform(stickValuesX[stickId - 1], a2, a3, b);
}

float GameControllerManager::getTransformedY(GameController::StickID stickId, float a2, float a3, bool b)
{
	if (!isValidStick(stickId))
		return 0.0f;

	// @BUG: subtracting by 1? What if we're trying to grab stick 0?
	return linearTransform(stickValuesY[stickId - 1], a2, a3, b);
}

GameController::StickState GameControllerManager::getXDirection(GameController::StickID stickId, float deadzone)
{
	if (GameControllerManager::isValidStick(stickId) && GameControllerManager::isTouched(stickId))
	{
		float x = GameControllerManager::getX(stickId);
		if (x >= deadzone)  return GameController::STICK_STATE_RIGHT;
		if (x <= -deadzone) return GameController::STICK_STATE_LEFT;
	}
	return GameController::STICK_STATE_NONE;
}

GameController::StickState GameControllerManager::getYDirection(GameController::StickID stickId, float deadzone)
{
	if (GameControllerManager::isValidStick(stickId) && GameControllerManager::isTouched(stickId))
	{
		float y = GameControllerManager::getY(stickId);
		if (y >= deadzone)  return GameController::STICK_STATE_UP;
		if (y <= -deadzone) return GameController::STICK_STATE_DOWN;
	}
	return GameController::STICK_STATE_NONE;
}

GameController::StickState GameControllerManager::getDirection(GameController::StickID stickId)
{
	if (GameControllerManager::isValidStick(stickId) && GameControllerManager::isTouched(stickId))
	{
		float x = fabsf(GameControllerManager::getX(stickId));
		float y = fabsf(GameControllerManager::getY(stickId));
		if (x >= y)
			return GameControllerManager::getXDirection(stickId, DIRECTION_X_THRESHOLD);
		else
			return GameControllerManager::getYDirection(stickId, DIRECTION_Y_THRESHOLD);
	}

	return GameController::STICK_STATE_NONE;
}

bool GameControllerManager::isTouched(GameController::StickID stickId)
{
	if (!isValidStick(stickId))
		return false;

	return isTouchedValues[stickId - 1];
}

bool GameControllerManager::isValidTrigger(int triggerNo)
{
	// Most controllers have 2 triggers
	return triggerNo >= 1 && triggerNo <= 2;
}

void GameControllerManager::feedTrigger(int triggerNo, float x)
{
	triggerValues[triggerNo - 1] = x;
	inReset = false;
}

float GameControllerManager::getPressure(int triggerNo)
{
	return isValidTrigger(triggerNo) ? triggerValues[triggerNo - 1] : 0;
}

void GameControllerManager::clear()
{
	_index = -1;
	_inputs.clear();
}

void GameControllerManager::reset()
{
	clear();
	feedStick(1, 0, 0.0f, 0.0f);
	feedStick(2, 0, 0.0f, 0.0f);
	feedTrigger(1, 0.0f);
	feedTrigger(2, 0.0f);
	inReset = true;
}
