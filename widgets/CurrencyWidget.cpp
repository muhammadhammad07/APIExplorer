#include "CurrencyWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QUrl>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QJsonArray>
#include <QTimer>
#include <QDateTime>
#include <QSettings>

CurrencyWidget::CurrencyWidget(QWidget* parent)
    : QWidget(parent), m_apiKey(""), m_lastUpdate(QDateTime::currentDateTime())
{
    networkManager = new QNetworkAccessManager(this);
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &CurrencyWidget::onNetworkReply);

    setupUI();
    loadCurrencies();
    loadSettings();
}

CurrencyWidget::~CurrencyWidget()
{
    saveSettings();
}

void CurrencyWidget::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // API Key input (optional - you might want to remove this in production)
    QHBoxLayout* apiLayout = new QHBoxLayout();
    apiKeyLabel = new QLabel("API Key:", this);
    apiKeyEdit = new QLineEdit(this);
    apiKeyEdit->setPlaceholderText("Enter your ExchangeRate-API key (optional for free tier)");
    apiKeyEdit->setEchoMode(QLineEdit::Password);
    apiKeyEdit->setText(m_apiKey);
    connect(apiKeyEdit, &QLineEdit::editingFinished, this, &CurrencyWidget::onApiKeyChanged);
    apiLayout->addWidget(apiKeyLabel);
    apiLayout->addWidget(apiKeyEdit);
    mainLayout->addLayout(apiLayout);

    // Status label
    statusLabel = new QLabel("Ready", this);
    statusLabel->setStyleSheet("color: gray;");
    mainLayout->addWidget(statusLabel);

    // Horizontal layout for conversion input
    QHBoxLayout* inputLayout = new QHBoxLayout();

    fromCurrencyCombo = new QComboBox(this);
    toCurrencyCombo = new QComboBox(this);

    amountEdit = new QLineEdit(this);
    amountEdit->setPlaceholderText("Amount");
    amountEdit->setValidator(new QDoubleValidator(0, 1000000000, 2, this));

    swapButton = new QPushButton("⇄", this);
    swapButton->setFixedWidth(30);
    connect(swapButton, &QPushButton::clicked, this, &CurrencyWidget::onSwapCurrencies);

    convertButton = new QPushButton("Convert", this);
    convertButton->setDefault(true);
    connect(convertButton, &QPushButton::clicked, this, &CurrencyWidget::onConvertButtonClicked);

    refreshButton = new QPushButton("🔄", this);
    refreshButton->setToolTip("Refresh exchange rates");
    refreshButton->setFixedWidth(30);
    connect(refreshButton, &QPushButton::clicked, this, &CurrencyWidget::refreshExchangeRates);

    inputLayout->addWidget(fromCurrencyCombo);
    inputLayout->addWidget(swapButton);
    inputLayout->addWidget(toCurrencyCombo);
    inputLayout->addWidget(amountEdit);
    inputLayout->addWidget(convertButton);
    inputLayout->addWidget(refreshButton);

    resultLabel = new QLabel("Result: ", this);
    resultLabel->setStyleSheet("font-size: 16px; font-weight: bold;");

    rateLabel = new QLabel("", this);
    rateLabel->setStyleSheet("color: white;");

    conversionHistory = new QListWidget(this);
    conversionHistory->setMaximumHeight(150);

    mainLayout->addLayout(inputLayout);
    mainLayout->addWidget(resultLabel);
    mainLayout->addWidget(rateLabel);
    mainLayout->addWidget(new QLabel("History:", this));
    mainLayout->addWidget(conversionHistory);

    // Clear history button
    QPushButton* clearHistoryButton = new QPushButton("Clear History", this);
    connect(clearHistoryButton, &QPushButton::clicked, this, &CurrencyWidget::clearHistory);
    mainLayout->addWidget(clearHistoryButton);
}

void CurrencyWidget::loadCurrencies()
{
    // Common currencies with symbols
    QMap<QString, QString> currencies = {
        {"USD", "US Dollar ($)"},
        {"EUR", "Euro (€)"},
        {"GBP", "British Pound (£)"},
        {"JPY", "Japanese Yen (¥)"},
        {"CAD", "Canadian Dollar (C$)"},
        {"AUD", "Australian Dollar (A$)"},
        {"CNY", "Chinese Yuan (¥)"},
        {"INR", "Indian Rupee (₹)"},
        {"PKR", "Pakistani Rupee (Rs)"},
        {"CHF", "Swiss Franc (CHF)"},
        {"NZD", "New Zealand Dollar (NZ$)"},
        {"SGD", "Singapore Dollar (S$)"},
        {"HKD", "Hong Kong Dollar (HK$)"},
        {"KRW", "South Korean Won (₩)"},
        {"BRL", "Brazilian Real (R$)"},
        {"RUB", "Russian Ruble (₽)"},
        {"ZAR", "South African Rand (R)"},
        {"MXN", "Mexican Peso (Mex$)"},
        {"TRY", "Turkish Lira (₺)"},
        {"AED", "UAE Dirham (د.إ)"}
    };

    fromCurrencyCombo->clear();
    toCurrencyCombo->clear();

    for (auto it = currencies.begin(); it != currencies.end(); ++it) {
        QString itemText = QString("%1 - %2").arg(it.key()).arg(it.value());
        fromCurrencyCombo->addItem(itemText, it.key());
        toCurrencyCombo->addItem(itemText, it.key());
    }

    // Set defaults
    fromCurrencyCombo->setCurrentIndex(0); // USD
    toCurrencyCombo->setCurrentIndex(1);   // EUR
}

void CurrencyWidget::onConvertButtonClicked()
{
    QString from = fromCurrencyCombo->currentData().toString();
    QString to = toCurrencyCombo->currentData().toString();
    
    bool ok;
    double amount = amountEdit->text().toDouble(&ok);
    
    if (!ok || amount <= 0) {
        QMessageBox::warning(this, "Invalid Amount", 
                           "Please enter a valid positive amount.");
        return;
    }
    
    if (from == to) {
        resultLabel->setText(QString("Result: %1 %2").arg(amount).arg(from));
        return;
    }
    
    requestConversion(from, to, amount);
}

void CurrencyWidget::requestConversion(const QString& from, const QString& to, double amount)
{
    statusLabel->setText("Converting...");
    statusLabel->setStyleSheet("color: orange;");
    
    // Free API key from ExchangeRate-API (limited to 1500 requests/month)
    // You should get your own free key from https://www.exchangerate-api.com/
    QString apiKey = m_apiKey.isEmpty() ? "2b42b4c074e4e10f54a82dcc" : m_apiKey;
    
    QString urlStr;
    if (m_rates.isEmpty() || m_lastUpdate.secsTo(QDateTime::currentDateTime()) > 3600) {
        // Fetch latest rates
        urlStr = QString("https://v6.exchangerate-api.com/v6/%1/latest/%2")
                 .arg(apiKey).arg(from);
    } else {
        // Use cached rates
        convertWithCachedRates(from, to, amount);
        return;
    }
    
    QUrl url(urlStr);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    
    m_currentRequest.type = RequestType::LatestRates;
    m_currentRequest.from = from;
    m_currentRequest.to = to;
    m_currentRequest.amount = amount;
    
    networkManager->get(request);
}

void CurrencyWidget::onNetworkReply(QNetworkReply* reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        statusLabel->setText("Error: " + reply->errorString());
        statusLabel->setStyleSheet("color: red;");
        
        // Try fallback API
        if (reply->error() == QNetworkReply::ContentAccessDenied || 
            reply->error() == QNetworkReply::AuthenticationRequiredError) {
            useFallbackAPI();
        }
        
        reply->deleteLater();
        return;
    }

    QByteArray responseData = reply->readAll();
    QJsonDocument jsonDoc = QJsonDocument::fromJson(responseData);

    if (!jsonDoc.isObject()) {
        statusLabel->setText("Error: Invalid response");
        statusLabel->setStyleSheet("color: red;");
        reply->deleteLater();
        return;
    }

    QJsonObject obj = jsonDoc.object();
    QString result = obj.value("result").toString();
    
    if (result != "success") {
        QString errorType = obj.value("error-type").toString();
        statusLabel->setText("API Error: " + errorType);
        statusLabel->setStyleSheet("color: red;");
        reply->deleteLater();
        return;
    }

    if (m_currentRequest.type == RequestType::LatestRates) {
        handleLatestRatesResponse(obj);
    }

    reply->deleteLater();
}

void CurrencyWidget::handleLatestRatesResponse(const QJsonObject& obj)
{
    QJsonObject ratesObj = obj.value("conversion_rates").toObject();
    m_rates.clear();
    
    for (auto it = ratesObj.begin(); it != ratesObj.end(); ++it) {
        m_rates[it.key()] = it.value().toDouble();
    }
    
    m_lastUpdate = QDateTime::currentDateTime();
    
    // Now convert using the fetched rates
    convertWithCachedRates(m_currentRequest.from, m_currentRequest.to, m_currentRequest.amount);
    
    statusLabel->setText(QString("Rates updated: %1")
                        .arg(m_lastUpdate.toString("hh:mm")));
    statusLabel->setStyleSheet("color: green;");
}

void CurrencyWidget::convertWithCachedRates(const QString& from, const QString& to, double amount)
{
    if (!m_rates.contains(to)) {
        statusLabel->setText("Error: Currency not available");
        statusLabel->setStyleSheet("color: red;");
        return;
    }
    
    double rate = m_rates.value(to);
    double convertedAmount = amount * rate;
    
    // Update UI
    QString fromSymbol = getCurrencySymbol(from);
    QString toSymbol = getCurrencySymbol(to);
    
    resultLabel->setText(QString("Result: %1%2 %3")
                        .arg(toSymbol)
                        .arg(QString::number(convertedAmount, 'f', 2))
                        .arg(to));
    
    rateLabel->setText(QString("1 %1 = %2 %3 (Updated: %4)")
                      .arg(from)
                      .arg(QString::number(rate, 'f', 4))
                      .arg(to)
                      .arg(m_lastUpdate.toString("hh:mm")));
    
    // Add to history
    QString record = QString("%1 %2 = %3 %4 (%5)")
                    .arg(QString::number(amount, 'f', 2))
                    .arg(from)
                    .arg(QString::number(convertedAmount, 'f', 2))
                    .arg(to)
                    .arg(QDateTime::currentDateTime().toString("hh:mm"));
    
    addHistory(record);
}

QString CurrencyWidget::getCurrencySymbol(const QString& currencyCode)
{
    static QMap<QString, QString> symbols = {
        {"USD", "$"}, {"EUR", "€"}, {"GBP", "£"}, {"JPY", "¥"},
        {"CNY", "¥"}, {"INR", "₹"}, {"PKR", "Rs"}, {"KRW", "₩"},
        {"RUB", "₽"}, {"TRY", "₺"}, {"AED", "د.إ"}, {"BRL", "R$"}
    };
    
    return symbols.value(currencyCode, currencyCode + " ");
}

void CurrencyWidget::onSwapCurrencies()
{
    int fromIndex = fromCurrencyCombo->currentIndex();
    int toIndex = toCurrencyCombo->currentIndex();
    
    fromCurrencyCombo->setCurrentIndex(toIndex);
    toCurrencyCombo->setCurrentIndex(fromIndex);
}

void CurrencyWidget::refreshExchangeRates()
{
    QString from = fromCurrencyCombo->currentData().toString();
    requestConversion(from, "", 0); // Just refresh rates
}

void CurrencyWidget::useFallbackAPI()
{
    statusLabel->setText("Using fallback API...");
    
    // Fallback to free API without key (very limited)
    QString urlStr = QString("https://api.exchangerate-api.com/v4/latest/USD");
    QUrl url(urlStr);
    QNetworkRequest request(url);
    
    m_currentRequest.type = RequestType::LatestRates;
    m_currentRequest.from = "USD";
    
    networkManager->get(request);
}

void CurrencyWidget::onApiKeyChanged()
{
    m_apiKey = apiKeyEdit->text().trimmed();
    saveSettings();
}

void CurrencyWidget::addHistory(const QString& record)
{
    conversionHistory->insertItem(0, record);
    if (conversionHistory->count() > 50) {
        delete conversionHistory->item(50);
    }
}

void CurrencyWidget::clearHistory()
{
    conversionHistory->clear();
}

void CurrencyWidget::loadSettings()
{
    QSettings settings("MyCompany", "CurrencyConverter");
    m_apiKey = settings.value("apiKey", "").toString();
    
    int historySize = settings.beginReadArray("history");
    for (int i = 0; i < historySize; ++i) {
        settings.setArrayIndex(i);
        conversionHistory->addItem(settings.value("record").toString());
    }
    settings.endArray();
}

void CurrencyWidget::saveSettings()
{
    QSettings settings("MyCompany", "CurrencyConverter");
    settings.setValue("apiKey", m_apiKey);
    
    settings.beginWriteArray("history", conversionHistory->count());
    for (int i = 0; i < conversionHistory->count(); ++i) {
        settings.setArrayIndex(i);
        settings.setValue("record", conversionHistory->item(i)->text());
    }
    settings.endArray();
}