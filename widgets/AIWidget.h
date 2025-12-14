#ifndef AIWIDGET_H
#define AIWIDGET_H

#include <QWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>

QT_BEGIN_NAMESPACE
class QTextEdit;
class QLineEdit;
class QPushButton;
class QComboBox;
class QListWidget;
class QLabel;
class QTimer;
QT_END_NAMESPACE

class AIWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AIWidget(QWidget *parent = nullptr);

private slots:
    void sendMessage();
    void clearChat();
    void saveChat();
    void loadChat();
    void changeAIModel();
    void onNetworkReply(QNetworkReply *reply);

private:
    void setupUI();
    void addMessage(const QString &sender, const QString &message, bool isUser = true);
    void callOpenAI(const QString &prompt);
    void callGemini(const QString &prompt);
    void callClaude(const QString &prompt);
    void callLocalAI(const QString &prompt);
    void showError(const QString &error);
    
    QNetworkAccessManager *networkManager;
    
    QComboBox *modelCombo;
    QComboBox *apiCombo;
    QLineEdit *apiKeyEdit;
    QTextEdit *chatDisplay;
    QLineEdit *messageInput;
    QPushButton *sendButton;
    QPushButton *clearButton;
    QPushButton *saveButton;
    QPushButton *loadButton;
    QLabel *statusLabel;
    
    QListWidget *historyList;
    
    QString currentApiKey;
    QString currentModel;
    QList<QPair<QString, QString>> chatHistory;
};

#endif // AIWIDGET_H