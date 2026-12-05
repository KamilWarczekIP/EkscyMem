#pragma once

#include <QObject>
#include <QString>
#include <vector>

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable: 5040)
#endif

// niby wywala błąd ale się kompiluje
#include "api/seabreezeapi/SeaBreezeAPI.h"

#ifdef _MSC_VER
#pragma warning(pop)
#endif

class SpectrometerHandler : public QObject
{
    Q_OBJECT

public:
    explicit SpectrometerHandler(QObject *parent = nullptr);
    ~SpectrometerHandler() override;

    bool connectDevice(unsigned long integrationTimeMicros = 100000);
    void disconnectDevice();
    bool isConnected() const { return connected; }
    void setIntegrationTime(unsigned long micros);

    bool captureDarkSpectrum();
    bool captureReferenceSpectrum();

    double measureTransmittance(int *outValidPoints = nullptr);

    const std::vector<double>& getWavelengths() const { return wavelengths; }
    const std::vector<double>& getDarkSpectrum() const { return darkSpectrum; }
    const std::vector<double>& getReferenceSpectrum() const { return refSpectrum; }
    const std::vector<double>& getLastSampleSpectrum() const { return sampleSpectrum; }
    const std::vector<double>& getTransmittanceSpectrum() const { return transmittanceSpectrum; }

signals:
    void statusMessage(const QString &message);
    void errorOccurred(const QString &error);

private:
    SeaBreezeAPI *api = nullptr;
    long devID = 0;
    long specID = 0;
    bool connected = false;

    int pixels = 0;

    bool hasDark = false;
    bool hasReference = false;

    std::vector<double> wavelengths;
    std::vector<double> darkSpectrum;
    std::vector<double> refSpectrum;
    std::vector<double> sampleSpectrum;
    std::vector<double> transmittanceSpectrum;
};