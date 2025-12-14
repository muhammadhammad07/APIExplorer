#ifndef CURRENCYWIDGET_H
#define CURRENCYWIDGET_H

#include <QWidget>
#include <QNetworkAccessManager>
#include <QDateTime>
#include <QMap>

QT_BEGIN_NAMESPACE
class QComboBox;
class QLineEdit;
class QPushButton;
class QLabel;
class QListWidget;
class QNetworkReply;
QT_END_NAMESPACE

class CurrencyWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CurrencyWidget(QWidget* parent = nullptr);
    ~CurrencyWidget();

private slots:
    void onConvertButtonClicked();
    void onSwapCurrencies();
    void onNetworkReply(QNetworkReply* reply);
    void onApiKeyChanged();
    void refreshExchangeRates();
    void clearHistory();

private:
    enum class RequestType {
        LatestRates,
        Conversion
    };

    struct ConversionRequest {
        RequestType type;
        QString from;
        QString to;
        double amount;
    };

    void setupUI();
    void loadCurrencies();
    void requestConversion(const QString& from, const QString& to, double amount);
    void handleLatestRatesResponse(const QJsonObject& obj);
    void convertWithCachedRates(const QString& from, const QString& to, double amount);
    void useFallbackAPI();
    void addHistory(const QString& record);
    QString getCurrencySymbol(const QString& currencyCode);
    void loadSettings();
    void saveSettings();

    QNetworkAccessManager* networkManager;
    
    // UI Elements
    QComboBox* fromCurrencyCombo;
    QComboBox* toCurrencyCombo;
    QLineEdit* amountEdit;
    QLineEdit* apiKeyEdit;
    QPushButton* convertButton;
    QPushButton* swapButton;
    QPushButton* refreshButton;
    QLabel* resultLabel;
    QLabel* rateLabel;
    QLabel* statusLabel;
    QLabel* apiKeyLabel;
    QListWidget* conversionHistory;
    
    // Data
    QString m_apiKey;
    QMap<QString, double> m_rates;
    QDateTime m_lastUpdate;
    ConversionRequest m_currentRequest;
};

#endif // CURRENCYWIDGET_H