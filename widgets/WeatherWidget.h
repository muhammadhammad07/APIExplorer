#ifndef WEATHERWIDGET_H
#define WEATHERWIDGET_H

#include <QWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class QLineEdit;
class QTextEdit;
class QPushButton;
class QLabel;

class WeatherWidget : public QWidget
{
    Q_OBJECT
public:
    explicit WeatherWidget(QWidget *parent = nullptr);

private slots:
    void fetchWeather();
    void onGeocodeReceived(QNetworkReply *reply);
    void onWeatherReceived(QNetworkReply *reply);

private:
    void setupUI();

    QNetworkAccessManager *networkManager;
    QLineEdit *cityInput;
    QTextEdit *weatherDisplay;
    QLabel *statusLabel;
};

#endif // WEATHERWIDGET_H
