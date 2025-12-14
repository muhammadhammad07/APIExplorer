#include "AIWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QListWidget>
#include <QLabel>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QKeyEvent>
#include <QShortcut>
#include <QApplication>
#include <QClipboard>
#include <QTimer>

AIWidget::AIWidget(QWidget *parent) : QWidget(parent)
{
    networkManager = new QNetworkAccessManager(this);
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &AIWidget::onNetworkReply);
    
    setupUI();
}

void AIWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    
    // Header
    QLabel *header = new QLabel("💬 AI Chat Assistant");
    header->setStyleSheet("font-size: 20px; font-weight: bold; color: #9C27B0; padding: 10px;");
    mainLayout->addWidget(header);
    
    // Control panel
    QWidget *controlWidget = new QWidget();
    controlWidget->setStyleSheet("background: #2d2d2d; border-radius: 8px; padding: 15px;");
    QGridLayout *controlLayout = new QGridLayout(controlWidget);
    
    // API selection
    QLabel *apiLabel = new QLabel("AI Provider:");
    apiLabel->setStyleSheet("color: white; font-weight: bold;");
    apiCombo = new QComboBox();
    apiCombo->addItems({"OpenAI GPT", "Google Gemini", "Anthropic Claude", "Local AI (Ollama)"});
    apiCombo->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    // Model selection
    QLabel *modelLabel = new QLabel("Model:");
    modelLabel->setStyleSheet("color: white; font-weight: bold;");
    modelCombo = new QComboBox();
    modelCombo->addItems({"gpt-3.5-turbo", "gpt-4", "gpt-4-turbo"});
    modelCombo->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    // API Key input
    QLabel *keyLabel = new QLabel("API Key:");
    keyLabel->setStyleSheet("color: white; font-weight: bold;");
    apiKeyEdit = new QLineEdit();
    apiKeyEdit->setPlaceholderText("Enter your API key (optional for demo)");
    apiKeyEdit->setEchoMode(QLineEdit::Password);
    apiKeyEdit->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    controlLayout->addWidget(apiLabel, 0, 0);
    controlLayout->addWidget(apiCombo, 0, 1);
    controlLayout->addWidget(modelLabel, 0, 2);
    controlLayout->addWidget(modelCombo, 0, 3);
    controlLayout->addWidget(keyLabel, 1, 0);
    controlLayout->addWidget(apiKeyEdit, 1, 1, 1, 3);
    
    mainLayout->addWidget(controlWidget);
    
    // Chat area
    QHBoxLayout *chatLayout = new QHBoxLayout();
    
    // Chat history (sidebar)
    QWidget *historyWidget = new QWidget();
    historyWidget->setFixedWidth(200);
    historyWidget->setStyleSheet("background: #252526; border-radius: 8px; padding: 10px;");
    QVBoxLayout *historyLayout = new QVBoxLayout(historyWidget);
    
    QLabel *historyLabel = new QLabel("💾 Chat History");
    historyLabel->setStyleSheet("color: #4CAF50; font-weight: bold; padding: 5px;");
    
    historyList = new QListWidget();
    historyList->setStyleSheet(
        "QListWidget { border: none; background: #252526; color: white; }"
        "QListWidget::item { padding: 8px; border-bottom: 1px solid #333; }"
        "QListWidget::item:selected { background: #4CAF50; border-radius: 5px; }"
    );
    
    QPushButton *loadHistoryBtn = new QPushButton("📂 Load Chat");
    loadHistoryBtn->setStyleSheet(
        "QPushButton { background: #007acc; color: white; border: none; padding: 8px; border-radius: 5px; margin-top: 5px; }"
        "QPushButton:hover { background: #005a9e; }"
    );
    
    historyLayout->addWidget(historyLabel);
    historyLayout->addWidget(historyList);
    historyLayout->addWidget(loadHistoryBtn);
    
    // Main chat display
    QWidget *chatWidget = new QWidget();
    chatWidget->setStyleSheet("background: #1e1e1e; border-radius: 8px;");
    QVBoxLayout *chatWidgetLayout = new QVBoxLayout(chatWidget);
    
    chatDisplay = new QTextEdit();
    chatDisplay->setReadOnly(true);
    chatDisplay->setStyleSheet(
        "QTextEdit { background: #1e1e1e; color: white; border: none; padding: 15px; font-size: 14px; line-height: 1.5; }"
    );
    chatDisplay->setHtml(
        "<div style='text-align: center; color: #9C27B0; font-size: 16px; padding: 20px;'>"
        "🤖 Welcome to AI Chat Assistant!<br>"
        "Select an AI provider and start chatting.<br><br>"
        "💡 <b>Examples:</b><br>"
        "- Explain quantum computing simply<br>"
        "- Write a Python function to sort a list<br>"
        "- Help me plan a healthy meal<br>"
        "- Tell me a joke"
        "</div>"
    );
    
    // Input area
    QWidget *inputWidget = new QWidget();
    inputWidget->setStyleSheet("background: #2d2d2d; border-radius: 0 0 8px 8px; padding: 10px;");
    QHBoxLayout *inputLayout = new QHBoxLayout(inputWidget);
    
    messageInput = new QLineEdit();
    messageInput->setPlaceholderText("Type your message here... (Press Enter to send)");
    messageInput->setStyleSheet("padding: 12px; border-radius: 5px; background: white; color: black; font-size: 14px;");
    
    sendButton = new QPushButton("🚀 Send");
    sendButton->setStyleSheet(
        "QPushButton { background: #9C27B0; color: white; border: none; padding: 12px 24px; border-radius: 5px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background: #7B1FA2; }"
        "QPushButton:disabled { background: #666; color: #999; }"
    );
    
    inputLayout->addWidget(messageInput);
    inputLayout->addWidget(sendButton);
    
    chatWidgetLayout->addWidget(chatDisplay);
    chatWidgetLayout->addWidget(inputWidget);
    
    chatLayout->addWidget(historyWidget);
    chatLayout->addWidget(chatWidget, 1);
    
    mainLayout->addLayout(chatLayout);
    
    // Action buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    
    clearButton = new QPushButton("🗑️ Clear Chat");
    clearButton->setStyleSheet(
        "QPushButton { background: #f44336; color: white; border: none; padding: 10px 20px; border-radius: 5px; font-weight: bold; }"
        "QPushButton:hover { background: #d32f2f; }"
    );
    
    saveButton = new QPushButton("💾 Save Chat");
    saveButton->setStyleSheet(
        "QPushButton { background: #4CAF50; color: white; border: none; padding: 10px 20px; border-radius: 5px; font-weight: bold; }"
        "QPushButton:hover { background: #45a049; }"
    );
    
    QPushButton *copyButton = new QPushButton("📋 Copy Chat");
    copyButton->setStyleSheet(
        "QPushButton { background: #2196F3; color: white; border: none; padding: 10px 20px; border-radius: 5px; font-weight: bold; }"
        "QPushButton:hover { background: #1976D2; }"
    );
    
    buttonLayout->addWidget(clearButton);
    buttonLayout->addWidget(saveButton);
    buttonLayout->addWidget(copyButton);
    buttonLayout->addStretch();
    
    // Status label
    statusLabel = new QLabel("Ready to chat. Select AI provider and model.");
    statusLabel->setStyleSheet("color: #FF9800; padding: 5px; font-size: 12px;");
    
    mainLayout->addLayout(buttonLayout);
    mainLayout->addWidget(statusLabel);
    
    // Connect signals
    connect(sendButton, &QPushButton::clicked, this, &AIWidget::sendMessage);
    connect(clearButton, &QPushButton::clicked, this, &AIWidget::clearChat);
    connect(saveButton, &QPushButton::clicked, this, &AIWidget::saveChat);
    connect(loadHistoryBtn, &QPushButton::clicked, this, &AIWidget::loadChat);
    connect(apiCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &AIWidget::changeAIModel);
    connect(messageInput, &QLineEdit::returnPressed, this, &AIWidget::sendMessage);
    connect(copyButton, &QPushButton::clicked, [this]() {
        QApplication::clipboard()->setText(chatDisplay->toPlainText());
        QMessageBox::information(this, "Copied", "Chat copied to clipboard!");
    });
    
    // Shortcuts
    QShortcut *clearShortcut = new QShortcut(QKeySequence("Ctrl+W"), this);
    connect(clearShortcut, &QShortcut::activated, this, &AIWidget::clearChat);
    
    QShortcut *saveShortcut = new QShortcut(QKeySequence("Ctrl+S"), this);
    connect(saveShortcut, &QShortcut::activated, this, &AIWidget::saveChat);
}

void AIWidget::sendMessage()
{
    QString message = messageInput->text().trimmed();
    if (message.isEmpty()) {
        QMessageBox::warning(this, "Empty Message", "Please enter a message");
        return;
    }
    
    // Add user message to chat
    addMessage("You", message, true);
    messageInput->clear();
    
    // Get selected API
    QString api = apiCombo->currentText();
    currentApiKey = apiKeyEdit->text().trimmed();
    currentModel = modelCombo->currentText();
    
    // Call appropriate AI API
    if (api == "OpenAI GPT") {
        callOpenAI(message);
    } else if (api == "Google Gemini") {
        callGemini(message);
    } else if (api == "Anthropic Claude") {
        callClaude(message);
    } else if (api == "Local AI (Ollama)") {
        callLocalAI(message);
    }
    
    statusLabel->setText("Thinking...");
    statusLabel->setStyleSheet("color: orange;");
    sendButton->setEnabled(false);
}

void AIWidget::addMessage(const QString &sender, const QString &message, bool isUser)
{
    QString color = isUser ? "#4CAF50" : "#2196F3";
    QString align = isUser ? "right" : "left";
    QString bgColor = isUser ? "#2d2d2d" : "#1e1e1e";
    
    QString html = QString(
        "<div style='margin: 10px; padding: 12px; border-radius: 10px; background: %1; text-align: %2;'>"
        "<div style='color: %3; font-weight: bold; margin-bottom: 5px;'>%4</div>"
        "<div style='color: white;'>%5</div>"
        "<div style='color: #aaa; font-size: 10px; margin-top: 5px;'>%6</div>"
        "</div>"
    ).arg(bgColor).arg(align).arg(color).arg(sender).arg(message.toHtmlEscaped())
     .arg(QDateTime::currentDateTime().toString("hh:mm:ss"));
    
    // Append to chat display
    QString currentHtml = chatDisplay->toHtml();
    chatDisplay->setHtml(currentHtml + html);
    
    // Scroll to bottom
    QTextCursor cursor = chatDisplay->textCursor();
    cursor.movePosition(QTextCursor::End);
    chatDisplay->setTextCursor(cursor);
    
    // Add to history
    chatHistory.append(qMakePair(sender, message));
}

void AIWidget::callOpenAI(const QString &prompt)
{
        if (currentApiKey.isEmpty()) {
        // Demo mode - simulate response
        QTimer::singleShot(1500, this, [this, prompt]() {
            QString response = "I'm a simulated GPT response. To use real OpenAI GPT, please enter your API key.\n\n"
                              "You can get one from: https://platform.openai.com/api-keys";
            addMessage("AI Assistant", response, false);
            statusLabel->setText("Ready (Demo Mode)");
            statusLabel->setStyleSheet("color: #4CAF50;");
            sendButton->setEnabled(true);
        });
        return;
    }

    
    QUrl url("https://api.openai.com/v1/chat/completions");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", QString("Bearer %1").arg(currentApiKey).toUtf8());
    
    QJsonObject messageObj;
    messageObj["role"] = "user";
    messageObj["content"] = prompt;
    
    QJsonArray messagesArray;
    messagesArray.append(messageObj);
    
    QJsonObject json;
    json["model"] = currentModel;
    json["messages"] = messagesArray;
    json["max_tokens"] = 1000;
    json["temperature"] = 0.7;
    
    QJsonDocument doc(json);
    QByteArray data = doc.toJson();
    
    networkManager->post(request, data);
}

void AIWidget::callGemini(const QString &prompt)
{
    // Similar implementation for Gemini
    QTimer::singleShot(1500, this, [this]() {
        QString response = "Gemini API integration would go here.\n\n"
                          "Get API key: https://makersuite.google.com/app/apikey";
        addMessage("AI Assistant", response, false);
        statusLabel->setText("Ready (Demo Mode)");
        sendButton->setEnabled(true);
    });
}

void AIWidget::callClaude(const QString &prompt)
{
    // Similar implementation for Claude
    QTimer::singleShot(1500, this, [this]() {
        QString response = "Claude API integration would go here.\n\n"
                          "Get API key: https://console.anthropic.com/";
        addMessage("AI Assistant", response, false);
        statusLabel->setText("Ready (Demo Mode)");
        sendButton->setEnabled(true);
    });
}

void AIWidget::callLocalAI(const QString &prompt)
{
    // For local Ollama
    QUrl url("http://localhost:11434/api/generate");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    
    QJsonObject json;
    json["model"] = currentModel;
    json["prompt"] = prompt;
    json["stream"] = false;
    
    QJsonDocument doc(json);
    QByteArray data = doc.toJson();
    
    networkManager->post(request, data);
}

void AIWidget::onNetworkReply(QNetworkReply *reply)
{
    sendButton->setEnabled(true);
    
    if (reply->error() != QNetworkReply::NoError) {
        showError(reply->errorString());
        reply->deleteLater();
        return;
    }
    
    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    
    if (!doc.isObject()) {
        showError("Invalid response format");
        reply->deleteLater();
        return;
    }
    
    QJsonObject obj = doc.object();
    QString response;
    
    // Parse response based on API
    if (obj.contains("choices")) {
        // OpenAI format
        QJsonArray choices = obj["choices"].toArray();
        if (!choices.isEmpty()) {
            QJsonObject choice = choices[0].toObject();
            QJsonObject message = choice["message"].toObject();
            response = message["content"].toString();
        }
    } else if (obj.contains("candidates")) {
        // Gemini format
        QJsonArray candidates = obj["candidates"].toArray();
        if (!candidates.isEmpty()) {
            QJsonObject candidate = candidates[0].toObject();
            QJsonObject content = candidate["content"].toObject();
            QJsonArray parts = content["parts"].toArray();
            if (!parts.isEmpty()) {
                response = parts[0].toObject()["text"].toString();
            }
        }
    } else if (obj.contains("completion")) {
        // Claude format
        response = obj["completion"].toString();
    } else if (obj.contains("response")) {
        // Ollama format
        response = obj["response"].toString();
    } else {
        response = "Response received but format not recognized.";
    }
    
    addMessage("AI Assistant", response, false);
    statusLabel->setText("Ready");
    statusLabel->setStyleSheet("color: #4CAF50;");
    
    reply->deleteLater();
}

void AIWidget::showError(const QString &error)
{
    addMessage("System", "Error: " + error, false);
    statusLabel->setText("Error occurred");
    statusLabel->setStyleSheet("color: red;");
}

void AIWidget::clearChat()
{
    chatDisplay->clear();
    chatHistory.clear();
    
    chatDisplay->setHtml(
        "<div style='text-align: center; color: #9C27B0; font-size: 16px; padding: 20px;'>"
        "🤖 Chat cleared. Ready for new conversation!"
        "</div>"
    );
    
    statusLabel->setText("Chat cleared. Ready to start new conversation.");
}

void AIWidget::saveChat()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Save Chat", 
                                                   QString("chat_%1.html")
                                                   .arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss")),
                                                   "HTML Files (*.html);;Text Files (*.txt)");
    if (fileName.isEmpty()) return;
    
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << "<!DOCTYPE html><html><head><title>AI Chat Export</title>"
               << "<style>body { font-family: Arial; background: #1e1e1e; color: white; padding: 20px; }"
               << ".user { background: #2d2d2d; padding: 10px; margin: 10px; border-radius: 5px; }"
               << ".ai { background: #1e1e1e; padding: 10px; margin: 10px; border-radius: 5px; border-left: 4px solid #2196F3; }"
               << ".timestamp { color: #aaa; font-size: 12px; }</style></head><body>";
        stream << "<h1>AI Chat Export</h1>";
        stream << "<p>Exported: " << QDateTime::currentDateTime().toString() << "</p>";
        
        for (const auto &message : chatHistory) {
            QString className = message.first == "You" ? "user" : "ai";
            stream << QString("<div class='%1'><b>%2:</b> %3</div>")
                          .arg(className).arg(message.first).arg(message.second.toHtmlEscaped());
        }
        
        stream << "</body></html>";
        file.close();
        
        QMessageBox::information(this, "Saved", "Chat exported successfully!");
    }
}

void AIWidget::loadChat()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Load Chat", "", "HTML Files (*.html);;Text Files (*.txt)");
    if (fileName.isEmpty()) return;
    
    QFile file(fileName);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString content = file.readAll();
        chatDisplay->setHtml(content);
        file.close();
        statusLabel->setText("Chat loaded from file");
    }
}

void AIWidget::changeAIModel()
{
    QString api = apiCombo->currentText();
    modelCombo->clear();
    
    if (api == "OpenAI GPT") {
        modelCombo->addItems({"gpt-3.5-turbo", "gpt-4", "gpt-4-turbo"});
        apiKeyEdit->setPlaceholderText("Enter OpenAI API key (sk-...)");
    } else if (api == "Google Gemini") {
        modelCombo->addItems({"gemini-pro", "gemini-pro-vision"});
        apiKeyEdit->setPlaceholderText("Enter Google AI Studio API key");
    } else if (api == "Anthropic Claude") {
        modelCombo->addItems({"claude-3-opus", "claude-3-sonnet", "claude-3-haiku"});
        apiKeyEdit->setPlaceholderText("Enter Anthropic API key");
    } else if (api == "Local AI (Ollama)") {
        modelCombo->addItems({"llama2", "mistral", "codellama", "phi"});
        apiKeyEdit->setPlaceholderText("Local API - no key needed");
        apiKeyEdit->clear();
    }
}