#pragma once

#include <QObject>
#include <QString>
#include <QList>
#include <QPointF>
#include <vector>

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable: 5040)
#endif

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
    bool captureSampleSpectrum();

    double measureTransmittance(int *outValidPoints = nullptr);

    const std::vector<double>& getWavelengths() const { return wavelengths; }
    const QList<QPointF>& getDarkSpectrum() const { return darkSpectrum; }
    const QList<QPointF>& getReferenceSpectrum() const { return refSpectrum; }
    const QList<QPointF>& getLastSampleSpectrum() const { return sampleSpectrum; }
    const QList<QPointF>& getTransmittanceSpectrum() const { return transmittanceSpectrum; }

signals:
    void statusMessage(const QString &message);
    void errorOccurred(const QString &error);

private:
    void fillPointsY(QList<QPointF> &target, const std::vector<double> &source);

    SeaBreezeAPI *api = nullptr;
    long devID = 0;
    long specID = 0;
    bool connected = false;

    int pixels = 0;

    bool hasDark = false;
    bool hasReference = false;

    std::vector<double> wavelengths;
    std::vector<double> rawBuffer;

    QList<QPointF> darkSpectrum;
    QList<QPointF> refSpectrum;
    QList<QPointF> sampleSpectrum;
    QList<QPointF> transmittanceSpectrum;
};
