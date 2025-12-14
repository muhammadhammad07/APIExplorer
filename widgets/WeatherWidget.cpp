#include "WeatherWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>

WeatherWidget::WeatherWidget(QWidget *parent)
    : QWidget(parent)
{
    networkManager = new QNetworkAccessManager(this);
    setupUI();
}

void WeatherWidget::setupUI()
{
    QVBoxLayout *layout = new QVBoxLayout(this);

    QLabel *titleLabel = new QLabel("🌤️ Open-Meteo Weather API");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #4CAF50; padding: 10px;");

    QHBoxLayout *inputLayout = new QHBoxLayout();
    cityInput = new QLineEdit();
    cityInput->setPlaceholderText("Enter city name...");
    QPushButton *btnFetch = new QPushButton("Get Weather");
    btnFetch->setStyleSheet("background: #4CAF50; color: white; padding: 8px; border: none; border-radius: 4px;");

    inputLayout->addWidget(cityInput);
    inputLayout->addWidget(btnFetch);

    statusLabel = new QLabel("Enter city name and click Get Weather");
    statusLabel->setStyleSheet("padding: 5px; background: #2d2d2d; border-radius: 4px; color: white;");

    weatherDisplay = new QTextEdit();
    weatherDisplay->setReadOnly(true);
    weatherDisplay->setStyleSheet("background: #252526; color: white; border: 1px solid #444; padding: 10px;");

    layout->addWidget(titleLabel);
    layout->addLayout(inputLayout);
    layout->addWidget(statusLabel);
    layout->addWidget(weatherDisplay);

    connect(btnFetch, &QPushButton::clicked, this, &WeatherWidget::fetchWeather);
}

void WeatherWidget::fetchWeather()
{
    QString city = cityInput->text().trimmed();
    if (city.isEmpty()) {
        statusLabel->setText("❌ Please enter a city name");
        return;
    }

    statusLabel->setText("🔍 Fetching coordinates for " + city + "...");
    weatherDisplay->setText("Loading...");

    QString urlStr = QString("https://geocoding-api.open-meteo.com/v1/search?name=%1").arg(city);
    QUrl url(urlStr);
    QNetworkRequest request(url);

    connect(networkManager, &QNetworkAccessManager::finished, this, &WeatherWidget::onGeocodeReceived);
    networkManager->get(request);
}

void WeatherWidget::onGeocodeReceived(QNetworkReply *reply)
{
    disconnect(networkManager, &QNetworkAccessManager::finished, this, &WeatherWidget::onGeocodeReceived);

    if (!reply) return;

    if (reply->error() == QNetworkReply::NoError) {
        QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);

        if (!doc.isNull() && doc.isObject()) {
            QJsonArray results = doc.object()["results"].toArray();
            if (results.isEmpty()) {
                weatherDisplay->setText("❌ City not found");
                statusLabel->setText("❌ Invalid city name");
            } else {
                QJsonObject cityData = results.first().toObject();
                double lat = cityData["latitude"].toDouble();
                double lon = cityData["longitude"].toDouble();

                QString urlStr = QString("https://api.open-meteo.com/v1/forecast?latitude=%1&longitude=%2&current_weather=true")
                                 .arg(lat).arg(lon);
                QUrl url(urlStr);                     // ✅ explicitly create QUrl
                QNetworkRequest weatherRequest(url);  // ✅ construct QNetworkRequest
                statusLabel->setText("🌤️ Fetching weather data...");

                connect(networkManager, &QNetworkAccessManager::finished,
                        this, &WeatherWidget::onWeatherReceived);

                networkManager->get(weatherRequest);  // ✅ now it works
            }
        }
    } else {
        weatherDisplay->setText("❌ Network error: " + reply->errorString());
        statusLabel->setText("❌ Error fetching coordinates");
    }

    reply->deleteLater();
}


void WeatherWidget::onWeatherReceived(QNetworkReply *reply)
{
    disconnect(networkManager, &QNetworkAccessManager::finished, this, &WeatherWidget::onWeatherReceived);

    if (!reply) return;

    if (reply->error() == QNetworkReply::NoError) {
        QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);

        if (!doc.isNull() && doc.isObject()) {
            QJsonObject current = doc.object()["current_weather"].toObject();

            double temp = current["temperature"].toDouble();
            double wind = current["windspeed"].toDouble();
            int windDir = current["winddirection"].toInt();
            int weatherCode = current["weathercode"].toInt();

            QString weatherDesc;
            switch(weatherCode) {
                case 0: weatherDesc = "☀️ Clear sky"; break;
                case 1: case 2: case 3: weatherDesc = "🌤️ Partly cloudy"; break;
                case 45: case 48: weatherDesc = "🌫️ Fog"; break;
                case 51: case 53: case 55: weatherDesc = "🌧️ Drizzle"; break;
                case 61: case 63: case 65: weatherDesc = "🌧️ Rain"; break;
                case 80: case 81: case 82: weatherDesc = "⛈️ Heavy rain"; break;
                default: weatherDesc = "❓ Unknown";
            }

            QString info = QString(
                "🌆 City: %1\n"
                "🌡️ Temperature: %2°C\n"
                "💨 Wind Speed: %3 km/h\n"
                "🧭 Wind Direction: %4°\n"
                "📝 Conditions: %5\n\n"
                "📊 Raw Data:\n%6"
            ).arg(cityInput->text())
             .arg(temp).arg(wind).arg(windDir).arg(weatherDesc)
             .arg(QString::fromUtf8(doc.toJson(QJsonDocument::Indented)));

            weatherDisplay->setText(info);
            statusLabel->setText("✅ Weather data loaded successfully");
        } else {
            weatherDisplay->setText("❌ Failed to parse weather data");
            statusLabel->setText("❌ Error parsing response");
        }
    } else {
        weatherDisplay->setText("❌ Network error: " + reply->errorString());
        statusLabel->setText("❌ Network error occurred");
    }

    reply->deleteLater();
}
