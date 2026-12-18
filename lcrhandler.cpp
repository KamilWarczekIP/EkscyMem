#include "LCRHandler.h"
#include <thread>
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

LCRHandler::LCRHandler(const std::string& comPort, QObject* parent)
    : QObject(parent), m_comPort(comPort) {
    // Rejestracja typu w czasie wykonania dla połączeń QueuedConnection między wątkami
    qRegisterMetaType<std::vector<Sample>>("std::vector<Sample>");
}

LCRHandler::~LCRHandler() {
    disconnectDevice();
}

bool LCRHandler::connectDevice() {
    disconnectDevice();

    m_hSerial = CreateFileA(
        m_comPort.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
        );

    if (m_hSerial == INVALID_HANDLE_VALUE) {
        m_lastError = "Nie udalo sie otworzyc portu " + m_comPort;
        emit errorOccurred(QString::fromStdString(m_lastError));
        return false;
    }

    DCB dcbSerialParams = { 0 };
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    if (!GetCommState(m_hSerial, &dcbSerialParams)) {
        m_lastError = "Blad pobierania stanu portu.";
        emit errorOccurred(QString::fromStdString(m_lastError));
        disconnectDevice();
        return false;
    }

    dcbSerialParams.BaudRate = CBR_115200;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity   = NOPARITY;

    if (!SetCommState(m_hSerial, &dcbSerialParams)) {
        m_lastError = "Blad ustawiania parametrow portu.";
        emit errorOccurred(QString::fromStdString(m_lastError));
        disconnectDevice();
        return false;
    }

    COMMTIMEOUTS timeouts = { 20, 5, 500, 5, 500 };
    if (!SetCommTimeouts(m_hSerial, &timeouts)) {
        m_lastError = "Blad ustawiania timeoutow.";
        emit errorOccurred(QString::fromStdString(m_lastError));
        disconnectDevice();
        return false;
    }

    m_deviceId = querySCPI("*IDN?");
    if (m_deviceId.find("ERR") != std::string::npos) {
        m_lastError = "Brak odpowiedzi od miernika na *IDN?.";
        emit errorOccurred(QString::fromStdString(m_lastError));
        disconnectDevice();
        return false;
    }

    sendSCPI(":FUNC:IMP RX");
    Sleep(200);

    std::string freqStr = querySCPI(":FREQ?");
    try {
        m_testFreqHz = std::stod(freqStr);
    } catch (...) {
        m_testFreqHz = 1000.0;
    }

    m_lastError.clear();
    return true;
}

void LCRHandler::disconnectDevice() {
    if (m_hSerial != INVALID_HANDLE_VALUE) {
        CloseHandle(m_hSerial);
        m_hSerial = INVALID_HANDLE_VALUE;
    }
}

bool LCRHandler::isConnected() const {
    return m_hSerial != INVALID_HANDLE_VALUE;
}

void LCRHandler::runMeasurement(double samplingFreqHz, double durationSec) {
    if (!isConnected()) {
        m_lastError = "Miernik nie jest polaczony.";
        emit errorOccurred(QString::fromStdString(m_lastError));
        return;
    }

    if (samplingFreqHz <= 0.0 || durationSec <= 0.0) {
        m_lastError = "Czestotliwosc i czas trwania musza byc wieksze od zera.";
        emit errorOccurred(QString::fromStdString(m_lastError));
        return;
    }

    std::vector<Sample> samples;

    timeBeginPeriod(1);
    DWORD oldPriority = GetPriorityClass(GetCurrentProcess());
    SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);

    long long intervalUs = static_cast<long long>(1'000'000.0 / samplingFreqHz);
    long long totalDurationUs = static_cast<long long>(durationSec * 1'000'000.0);

    size_t expectedSamples = static_cast<size_t>(samplingFreqHz * durationSec) + 10;
    samples.reserve(expectedSamples);

    double omega = 2.0 * PI * m_testFreqHz;

    auto startTime = std::chrono::steady_clock::now();
    auto nextSampleTime = startTime;
    int sampleCount = 0;

    while (true) {
        auto now = std::chrono::steady_clock::now();
        auto elapsedUs = std::chrono::duration_cast<std::chrono::microseconds>(now - startTime).count();
        if (elapsedUs > totalDurationUs) break;

        if (now < nextSampleTime) {
            preciseSleepUntil(nextSampleTime);
        }

        auto measureTimestamp = std::chrono::steady_clock::now();
        double elapsedMs = std::chrono::duration_cast<std::chrono::microseconds>(measureTimestamp - startTime).count() / 1000.0;

        std::string raw = querySCPI("FETC?");
        sampleCount++;

        Sample s;
        s.id = sampleCount;
        s.timeMs = elapsedMs;
        s.valid = parseReactance(raw, s.X);

        if (s.valid && s.X != 0.0) {
            s.L = s.X / omega;
            s.C = -1.0 / (omega * s.X);
        } else {
            s.L = 0.0;
            s.C = 0.0;
        }

        samples.push_back(s);
        nextSampleTime += std::chrono::microseconds(intervalUs);
    }

    SetPriorityClass(GetCurrentProcess(), oldPriority);
    timeEndPeriod(1);

    m_lastError.clear();
    // Wysłanie gotowego wektora sygnałem do GUI
    emit measurementFinished(samples);
}

std::string LCRHandler::querySCPI(const std::string& command) {
    std::string cmdWithTerm = command + "\n";
    DWORD bytesWritten = 0;

    PurgeComm(m_hSerial, PURGE_RXCLEAR | PURGE_TXCLEAR);

    if (!WriteFile(m_hSerial, cmdWithTerm.c_str(), static_cast<DWORD>(cmdWithTerm.length()), &bytesWritten, NULL)) {
        return "ERR_WRITE";
    }

    std::string response;
    char ch = 0;
    DWORD bytesRead = 0;

    while (true) {
        if (!ReadFile(m_hSerial, &ch, 1, &bytesRead, NULL)) {
            return "ERR_READ";
        }
        if (bytesRead == 0) {
            if (response.empty()) return "ERR_TIMEOUT";
            break;
        }
        if (ch == '\n') break;
        if (ch != '\r') response += ch;
    }
    return response;
}

void LCRHandler::sendSCPI(const std::string& command) {
    std::string cmdWithTerm = command + "\n";
    DWORD bytesWritten = 0;
    WriteFile(m_hSerial, cmdWithTerm.c_str(), static_cast<DWORD>(cmdWithTerm.length()), &bytesWritten, NULL);
    Sleep(50);
}

bool LCRHandler::parseReactance(const std::string& raw, double& outX) const {
    size_t commaPos = raw.find(',');
    if (commaPos == std::string::npos) return false;
    try {
        outX = std::stod(raw.substr(commaPos + 1));
        return true;
    } catch (...) {
        return false;
    }
}

void LCRHandler::preciseSleepUntil(std::chrono::steady_clock::time_point targetTime) const {
    using namespace std::chrono;
    auto margin = milliseconds(15);

    while (steady_clock::now() + margin < targetTime) {
        std::this_thread::sleep_for(milliseconds(1));
    }
    while (steady_clock::now() < targetTime) {
        _mm_pause();
    }
}