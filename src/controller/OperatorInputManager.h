#ifndef OPERATOR_INPUT_MANAGER_H
#define OPERATOR_INPUT_MANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include "../communication/HostProtocol.h"
#include "../communication/SharedStructs.h"
#include "handlekey.h"

enum class ControlMode {
    Vehicle = 0,
    Arm = 2
};

/**
 * @brief 操作者输入与控制域状态协调器
 *
 * 职责：
 * 1. 统一维护键盘、手柄快照与输入源切换
 * 2. 维护权威控制模式（由下位机同步）与协议/显示名称转换
 * 3. 检测手柄 L3+R3 组合急停边沿
 * 4. 构造无副作用的 OperatorInputState 快照供通信层发送
 */
class OperatorInputManager : public QObject
{
    Q_OBJECT

public:
    explicit OperatorInputManager(QObject *parent = nullptr);

    ControlMode controlMode() const { return m_controlMode; }
    Communication::OperatorInputState::Source inputSource() const { return m_inputSource; }
    bool gamepadConnected() const { return m_gamepadConnected; }
    QStringList keyboardPressedKeys() const { return m_keyboardPressedKeys; }

    void setControlMode(ControlMode mode);
    bool syncControlModeFromProtocol(const QString &modeText);
    void setInputSource(Communication::OperatorInputState::Source source);
    void setGamepadConnected(bool connected);
    bool updateKeyboardKeys(const QStringList &pressedKeys);
    bool updateGamepadState(const ControllerState &state, bool connected);
    void setLatestGamepadSample(const ControllerState &state);
    void clear();

    Communication::OperatorInputState buildSnapshot(const QStringList &liveKeyboardKeys,
                                                    bool gamepadConnected) const;

    static QString modeNameForProtocol(ControlMode mode);
    static QString displayNameForControlMode(ControlMode mode);
    static bool parseControlMode(const QString &modeText, ControlMode *mode);
    static Communication::GamepadInputState makeGamepadInputState(const ControllerState &state,
                                                                  bool connected);

signals:
    void controlModeChanged(ControlMode mode);
    void emergencyStopTriggered(const QString &source);

private:
    ControlMode m_controlMode = ControlMode::Vehicle;
    Communication::OperatorInputState::Source m_inputSource =
        Communication::OperatorInputState::Source::Keyboard;
    QStringList m_keyboardPressedKeys;
    ControllerState m_latestGamepadState = {};
    bool m_gamepadConnected = false;
    bool m_gamepadStickEmergencyHeld = false;
};

#endif // OPERATOR_INPUT_MANAGER_H
