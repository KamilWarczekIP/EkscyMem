#pragma once

#include <QObject>
#include <QMetaType>
#include <string>
#include <vector>
#include <chrono>
#include <windows.h>

struct Sample {
    int id = 0;
    double timeMs = 0.0;
    double X = 0.0;
    double L = 0.0;
    double C = 0.0;
    bool valid = false;
};

Q_DECLARE_METATYPE(std::vector<Sample>)

class LCRHandler : public QObject {
    Q_OBJECT

public:
    explicit LCRHandler(const std::string& comPort = "\\\\.\\COM5", QObject* parent = nullptr);
    ~LCRHandler() override;

    bool connectDevice();
    void disconnectDevice();
    bool isConnected() const;

    std::string getDeviceId() const { return m_deviceId; }
    double getTestFrequencyHz() const { return m_testFreqHz; }
    std::string getLastError() const { return m_lastError; }

public slots:
    // Slot można wywołać sygnałem z GUI lub bezpośrednio z QThread
    void runMeasurement(double samplingFreqHz, double durationSec);

signals:
    // Sygnał emitowany po zakończeniu serii pomiarowej
    void measurementFinished(const std::vector<Sample>& samples);

    // Opcjonalny sygnał o błędzie
    void errorOccurred(const QString& errorMessage);

private:
    std::string m_comPort;
    HANDLE m_hSerial = INVALID_HANDLE_VALUE;
    std::string m_deviceId;
    double m_testFreqHz = 1000.0;
    std::string m_lastError;

    static constexpr double PI = 3.14159265358979323846;

    std::string querySCPI(const std::string& command);
    void sendSCPI(const std::string& command);
    bool parseReactance(const std::string& raw, double& outX) const;
    void preciseSleepUntil(std::chrono::steady_clock::time_point targetTime) const;
};