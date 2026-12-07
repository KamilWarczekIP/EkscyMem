#include "spectrometerhandler.h"
#include <qdebug.h>

SpectrometerHandler::SpectrometerHandler(QObject *parent)
    : QObject(parent)
{
    api = SeaBreezeAPI::getInstance();
}

SpectrometerHandler::~SpectrometerHandler()
{
    disconnectDevice();
    SeaBreezeAPI::shutdown();
}

bool SpectrometerHandler::connectDevice(unsigned long integrationTimeMicros)
{
    if (connected) {
        return true;
    }

    if (!api) {
        api = SeaBreezeAPI::getInstance();
    }

    if (api->probeDevices() <= 0) {
        emit errorOccurred("BŁĄD: Nie znaleziono spektrometru!");
        return false;
    }

    int error = 0;
    api->getDeviceIDs(&devID, 1);
    if (api->openDevice(devID, &error) != 0 || error != 0) {
        emit errorOccurred(QString("BŁĄD otwarcia urządzenia (kod: %1)").arg(error));
        return false;
    }

    api->getSpectrometerFeatures(devID, &error, &specID, 1);
    if (error != 0) {
        emit errorOccurred(QString("BŁĄD pobierania funkcji spektrometru (kod: %1)").arg(error));
        api->closeDevice(devID, &error);
        return false;
    }

    api->spectrometerSetIntegrationTimeMicros(devID, specID, &error, integrationTimeMicros);

    pixels = api->spectrometerGetFormattedSpectrumLength(devID, specID, &error);
    qDebug() << "pixels: " << pixels << "\n";
    if (pixels <= 0 || error != 0) {
        emit errorOccurred("BŁĄD: Nieprawidłowa liczba pikseli spektrometru.");
        api->closeDevice(devID, &error);
        return false;
    }

    wavelengths.resize(pixels);
    rawBuffer.resize(pixels);

    api->spectrometerGetWavelengths(devID, specID, &error, wavelengths.data(), pixels);

    darkSpectrum.resize(pixels);
    refSpectrum.resize(pixels);
    sampleSpectrum.resize(pixels);
    transmittanceSpectrum.resize(pixels);

    for (int i = 0; i < pixels; ++i) {
        const double wl = wavelengths[i];
        darkSpectrum[i] = QPointF(wl, 0.0);
        refSpectrum[i] = QPointF(wl, 0.0);
        sampleSpectrum[i] = QPointF(wl, 0.0);
        transmittanceSpectrum[i] = QPointF(wl, 0.0);
    }

    connected = true;
    hasDark = false;
    hasReference = false;

    emit statusMessage(QString("Połączono. Pełny zakres spektrum: %1 nm - %2 nm (%3 pikseli)")
                           .arg(wavelengths.front(), 0, 'f', 1)
                           .arg(wavelengths.back(), 0, 'f', 1)
                           .arg(pixels));
    return true;
}

void SpectrometerHandler::disconnectDevice()
{
    if (!connected) {
        return;
    }

    int error = 0;
    api->closeDevice(devID, &error);
    connected = false;
    hasDark = false;
    hasReference = false;
    emit statusMessage("Rozłączono spektrometr.");
}

void SpectrometerHandler::setIntegrationTime(unsigned long micros)
{
    if (!connected) return;

    int error = 0;
    api->spectrometerSetIntegrationTimeMicros(devID, specID, &error, micros);
    hasDark = false;
    hasReference = false;
}

void SpectrometerHandler::fillPointsY(QList<QPointF> &target, const std::vector<double> &source)
{
    for (int i = 0; i < pixels; ++i) {
        target[i].setY(source[i]);
    }
}

bool SpectrometerHandler::captureDarkSpectrum()
{
    if (!connected) {
        emit errorOccurred("Najpierw połącz się ze spektrometrem.");
        return false;
    }

    int error = 0;
    api->spectrometerGetFormattedSpectrum(devID, specID, &error, rawBuffer.data(), pixels);
    if (error != 0) {
        emit errorOccurred(QString("Błąd pomiaru ciemnego tła (kod: %1)").arg(error));
        return false;
    }

    fillPointsY(darkSpectrum, rawBuffer);
    hasDark = true;
    emit statusMessage("Zapisano widmo ciemnego tła (całe spektrum).");
    return true;
}

bool SpectrometerHandler::captureReferenceSpectrum()
{
    if (!connected) {
        emit errorOccurred("Najpierw połącz się ze spektrometrem.");
        return false;
    }

    int error = 0;
    api->spectrometerGetFormattedSpectrum(devID, specID, &error, rawBuffer.data(), pixels);
    if (error != 0) {
        emit errorOccurred(QString("Błąd pomiaru referencyjnego (kod: %1)").arg(error));
        return false;
    }

    fillPointsY(refSpectrum, rawBuffer);
    hasReference = true;
    emit statusMessage("Zapisano widmo referencyjne (całe spektrum).");
    return true;
}

bool SpectrometerHandler::captureSampleSpectrum()
{
    if (!connected) {
        emit errorOccurred("Brak połączenia ze spektrometrem.");
        return false;
    }

    int error = 0;
    api->spectrometerGetFormattedSpectrum(devID, specID, &error, rawBuffer.data(), pixels);
    if (error != 0) {
        emit errorOccurred(QString("Błąd odczytu widma (kod: %1)").arg(error));
        return false;
    }

    fillPointsY(sampleSpectrum, rawBuffer);
    return true;
}

double SpectrometerHandler::measureTransmittance(int *outValidPoints)
{
    if (outValidPoints) *outValidPoints = 0;

    if (!connected) {
        emit errorOccurred("Brak połączenia ze spektrometrem.");
        return -1.0;
    }

    if (!hasDark || !hasReference) {
        emit errorOccurred("Wykonaj najpierw pomiar ciemnego tła oraz widma referencyjnego.");
        return -1.0;
    }

    int error = 0;
    api->spectrometerGetFormattedSpectrum(devID, specID, &error, rawBuffer.data(), pixels);
    if (error != 0) {
        emit errorOccurred(QString("Błąd odczytu widma (kod: %1)").arg(error));
        return -1.0;
    }

    fillPointsY(sampleSpectrum, rawBuffer);

    double sumTransmittance = 0.0;
    int validPoints = 0;

    for (int i = 0; i < pixels; ++i) {
        double denominator = refSpectrum[i].y() - darkSpectrum[i].y();
        if (denominator > 50.0) {
            double numerator = rawBuffer[i] - darkSpectrum[i].y();
            double T = (numerator / denominator) * 100.0;
            transmittanceSpectrum[i].setY(T);
            sumTransmittance += T;
            validPoints++;
        } else {
            transmittanceSpectrum[i].setY(0.0);
        }
    }

    if (outValidPoints) {
        *outValidPoints = validPoints;
    }

    if (validPoints > 0) {
        return sumTransmittance / validPoints;
    } else {
        emit statusMessage("UWAGA: Za słaby sygnał lampy w całym spektrum.");
        return -1.0;
    }
}
