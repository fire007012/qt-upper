#include "OperatorInputManager.h"
#include <QtGlobal>

namespace {

double normalizeStickAxis(int16_t value)
{
    if (value == 0) {
        return 0.0;
    }
    const double scaled = value < 0
        ? static_cast<double>(value) / 32768.0
        : static_cast<double>(value) / 32767.0;
    return qBound(-1.0, scaled, 1.0);
}

double normalizeTriggerAxis(uint8_t value)
{
    return qBound(0.0, static_cast<double>(value) / 255.0, 1.0);
}

} // namespace

OperatorInputManager::OperatorInputManager(QObject *parent)
    : QObject(parent)
{
}

void OperatorInputManager::setControlMode(ControlMode mode)
{
    if (m_controlMode == mode) {
        return;
    }
    m_controlMode = mode;
    emit controlModeChanged(m_controlMode);
}

bool OperatorInputManager::syncControlModeFromProtocol(const QString &modeText)
{
    ControlMode parsed = m_controlMode;
    if (!parseControlMode(modeText, &parsed)) {
        return false;
    }
    setControlMode(parsed);
    return true;
}

void OperatorInputManager::setInputSource(Communication::OperatorInputState::Source source)
{
    m_inputSource = source;
}

void OperatorInputManager::setGamepadConnected(bool connected)
{
    m_gamepadConnected = connected;
    if (!connected) {
        m_latestGamepadState = {};
        m_gamepadStickEmergencyHeld = false;
    }
}

bool OperatorInputManager::updateKeyboardKeys(const QStringList &pressedKeys)
{
    const bool changed = (pressedKeys != m_keyboardPressedKeys);
    m_keyboardPressedKeys = pressedKeys;
    return changed;
}

bool OperatorInputManager::updateGamepadState(const ControllerState &state, bool connected)
{
    m_latestGamepadState = state;
    m_gamepadConnected = connected;

    const bool stickEmergencyPressed = state.leftThumb && state.rightThumb;
    if (stickEmergencyPressed && !m_gamepadStickEmergencyHeld) {
        m_gamepadStickEmergencyHeld = true;
        emit emergencyStopTriggered(QStringLiteral("gamepad_l3_r3"));
        return true;
    }
    if (!stickEmergencyPressed) {
        m_gamepadStickEmergencyHeld = false;
    }
    return false;
}

void OperatorInputManager::setLatestGamepadSample(const ControllerState &state)
{
    m_latestGamepadState = state;
}

void OperatorInputManager::clear()
{
    m_keyboardPressedKeys.clear();
    m_latestGamepadState = {};
    m_gamepadStickEmergencyHeld = false;
}

Communication::OperatorInputState OperatorInputManager::buildSnapshot(
    const QStringList &liveKeyboardKeys,
    bool gamepadConnected) const
{
    Communication::OperatorInputState inputState;
    inputState.mode = modeNameForProtocol(m_controlMode);
    inputState.ttlMs = 300;
    inputState.source = m_inputSource;
    inputState.keyboard.pressedKeys = liveKeyboardKeys;
    inputState.gamepad = makeGamepadInputState(m_latestGamepadState, gamepadConnected);
    return inputState;
}

QString OperatorInputManager::modeNameForProtocol(ControlMode mode)
{
    return mode == ControlMode::Arm ? QStringLiteral("arm") : QStringLiteral("vehicle");
}

QString OperatorInputManager::displayNameForControlMode(ControlMode mode)
{
    return mode == ControlMode::Arm ? QStringLiteral("机械臂操控") : QStringLiteral("车体运动");
}

bool OperatorInputManager::parseControlMode(const QString &modeText, ControlMode *mode)
{
    if (!mode) {
        return false;
    }
    const QString normalized = modeText.trimmed().toLower();
    if (normalized == QStringLiteral("arm") || normalized == QStringLiteral("servo")) {
        *mode = ControlMode::Arm;
        return true;
    }
    if (normalized == QStringLiteral("vehicle")
        || normalized == QStringLiteral("base")
        || normalized == QStringLiteral("trajectory")) {
        *mode = ControlMode::Vehicle;
        return true;
    }
    return false;
}

Communication::GamepadInputState OperatorInputManager::makeGamepadInputState(
    const ControllerState &state,
    bool connected)
{
    Communication::GamepadInputState gamepad;
    gamepad.connected = connected;

    gamepad.buttons.a = state.buttonA;
    gamepad.buttons.b = state.buttonB;
    gamepad.buttons.x = state.buttonX;
    gamepad.buttons.y = state.buttonY;
    gamepad.buttons.start = state.buttonStart;
    gamepad.buttons.back = state.buttonBack;
    gamepad.buttons.lb = state.leftShoulder;
    gamepad.buttons.rb = state.rightShoulder;
    gamepad.buttons.l3 = state.leftThumb;
    gamepad.buttons.r3 = state.rightThumb;
    gamepad.buttons.dpadUp = state.dpadUp;
    gamepad.buttons.dpadDown = state.dpadDown;
    gamepad.buttons.dpadLeft = state.dpadLeft;
    gamepad.buttons.dpadRight = state.dpadRight;

    gamepad.axes.leftX = connected ? normalizeStickAxis(state.sThumbLX) : 0.0;
    gamepad.axes.leftY = connected ? normalizeStickAxis(state.sThumbLY) : 0.0;
    gamepad.axes.rightX = connected ? normalizeStickAxis(state.sThumbRX) : 0.0;
    gamepad.axes.rightY = connected ? normalizeStickAxis(state.sThumbRY) : 0.0;
    gamepad.axes.lt = connected ? normalizeTriggerAxis(state.bLeftTrigger) : 0.0;
    gamepad.axes.rt = connected ? normalizeTriggerAxis(state.bRightTrigger) : 0.0;

    return gamepad;
}
