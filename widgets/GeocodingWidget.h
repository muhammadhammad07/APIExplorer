#ifndef GEOCODINGWIDGET_H
#define GEOCODINGWIDGET_H

#include <QWidget>

class QNetworkAccessManager;
class QLineEdit;
class QTextEdit;
class QPushButton;

class GeocodingWidget : public QWidget
{
    Q_OBJECT
public:
    GeocodingWidget(QWidget *parent = nullptr);
    
private slots:
    void geocodeAddress();
    void reverseGeocode();
    void onGeocodeReceived();
    
private:
    QNetworkAccessManager *networkManager;
    QLineEdit *addressInput, *latInput, *lonInput;
    QTextEdit *resultsDisplay;
};

#endif // GEOCODINGWIDGET_H