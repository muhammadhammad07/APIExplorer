#include "GeocodingWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QGroupBox>

GeocodingWidget::GeocodingWidget(QWidget *parent) : QWidget(parent)
{
    networkManager = new QNetworkAccessManager(this);
    connect(networkManager, &QNetworkAccessManager::finished, this, &GeocodingWidget::onGeocodeReceived);
    
    QVBoxLayout *layout = new QVBoxLayout(this);
    
    // Title
    QLabel *titleLabel = new QLabel("🗺️ PositionStack Geocoding API");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #FF9800; padding: 10px;");
    
    // Forward geocoding
    QGroupBox *forwardGroup = new QGroupBox("Address to Coordinates");
    QVBoxLayout *forwardLayout = new QVBoxLayout(forwardGroup);
    
    QHBoxLayout *addressLayout = new QHBoxLayout();
    addressInput = new QLineEdit();
    addressInput->setPlaceholderText("Enter address (e.g., 1600 Pennsylvania Avenue NW, Washington DC)");
    QPushButton *btnGeocode = new QPushButton("Geocode");
    btnGeocode->setStyleSheet("background: #FF9800; color: white; padding: 8px;");
    
    addressLayout->addWidget(addressInput);
    addressLayout->addWidget(btnGeocode);
    
    // Reverse geocoding
    QGroupBox *reverseGroup = new QGroupBox("Coordinates to Address");
    QGridLayout *reverseLayout = new QGridLayout(reverseGroup);
    
    reverseLayout->addWidget(new QLabel("Latitude:"), 0, 0);
    reverseLayout->addWidget(new QLabel("Longitude:"), 1, 0);
    
    latInput = new QLineEdit();
    lonInput = new QLineEdit();
    latInput->setPlaceholderText("e.g., 40.7128");
    lonInput->setPlaceholderText("e.g., -74.0060");
    
    QPushButton *btnReverse = new QPushButton("Reverse Geocode");
    btnReverse->setStyleSheet("background: #FF9800; color: white; padding: 8px;");
    
    reverseLayout->addWidget(latInput, 0, 1);
    reverseLayout->addWidget(lonInput, 1, 1);
    reverseLayout->addWidget(btnReverse, 2, 0, 1, 2);
    
    forwardLayout->addLayout(addressLayout);
    
    // Results
    resultsDisplay = new QTextEdit();
    resultsDisplay->setPlaceholderText("Geocoding results will appear here...");
    resultsDisplay->setStyleSheet("background: #252526; color: white; border: 1px solid #444; padding: 10px;");
    
    layout->addWidget(titleLabel);
    layout->addWidget(forwardGroup);
    layout->addWidget(reverseGroup);
    layout->addWidget(resultsDisplay);
    
    connect(btnGeocode, &QPushButton::clicked, this, &GeocodingWidget::geocodeAddress);
    connect(btnReverse, &QPushButton::clicked, this, &GeocodingWidget::reverseGeocode);
}

void GeocodingWidget::geocodeAddress()
{
    QString address = addressInput->text().trimmed();
    if (address.isEmpty()) {
        resultsDisplay->setText("❌ Please enter an address");
        return;
    }
    
    // Note: You need to get a free API key from positionstack.com
    QString accessKey = "YOUR_ACCESS_KEY_HERE"; // Replace with actual key
    QString encodedAddress = QUrl::toPercentEncoding(address);
    QString url = QString("http://api.positionstack.com/v1/forward?access_key=%1&query=%2").arg(accessKey, encodedAddress);
    
    resultsDisplay->setText("🗺️ Geocoding address...");
    networkManager->get(QNetworkRequest(QUrl(url)));
}

void GeocodingWidget::reverseGeocode()
{
    QString lat = latInput->text().trimmed();
    QString lon = lonInput->text().trimmed();
    
    if (lat.isEmpty() || lon.isEmpty()) {
        resultsDisplay->setText("❌ Please enter both latitude and longitude");
        return;
    }
    
    QString accessKey = "YOUR_ACCESS_KEY_HERE"; // Replace with actual key
    QString url = QString("http://api.positionstack.com/v1/reverse?access_key=%1&query=%2,%3").arg(accessKey, lat, lon);
    
    resultsDisplay->setText("🗺️ Reverse geocoding...");
    networkManager->get(QNetworkRequest(QUrl(url)));
}

void GeocodingWidget::onGeocodeReceived()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    
    if (reply->error() == QNetworkReply::NoError) {
        QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);
        
        if (!doc.isNull()) {
            QJsonObject root = doc.object();
            QJsonArray results = root["data"].toArray();
            
            QString resultText;
            if (results.isEmpty()) {
                resultText = "❌ No results found";
            } else {
                resultText = "📍 Found " + QString::number(results.size()) + " result(s):\n\n";
                
                for (int i = 0; i < results.size() && i < 5; ++i) {
                    QJsonObject location = results[i].toObject();
                    QString label = location["label"].toString();
                    QString type = location["type"].toString();
                    double lat = location["latitude"].toDouble();
                    double lon = location["longitude"].toDouble();
                    
                    resultText += QString("%1. %2\n   📍 %3, %4\n   🏷️ %5\n\n")
                                 .arg(i+1).arg(label).arg(lat).arg(lon).arg(type);
                }
                
                resultText += "📊 Raw JSON:\n" + QString::fromUtf8(doc.toJson(QJsonDocument::Indented));
            }
            
            resultsDisplay->setText(resultText);
        } else {
            resultsDisplay->setText("❌ Failed to parse geocoding data");
        }
    } else {
        resultsDisplay->setText("❌ Network error: " + reply->errorString());
    }
    
    reply->deleteLater();
}