#include "APIExplorerPro.h"
#include "widgets/WeatherWidget.h"
#include "widgets/GeocodingWidget.h"
#include "widgets/CurrencyWidget.h"
#include "widgets/BooksWidget.h"
#include "widgets/GitHubWidget.h"
#include "widgets/ImagesWidget.h"
#include "widgets/AIWidget.h"

#include <QMenu>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QFileDialog>
#include <QSettings>
#include <QDateTime>
#include <QTimer>
#include <QShortcut>
#include <QApplication>
#include <QGroupBox>
#include <QTextEdit>
#include <QRadioButton>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QCloseEvent>
#include <QKeyEvent>

APIExplorerPro::APIExplorerPro(QWidget *parent) 
    : QDialog(parent), darkMode(true)
{
    setWindowTitle("🌍 API Explorer Pro");
    setMinimumSize(1000, 700);
    
    loadSettings();
    setupUI();
    setupAPIList();
    setupTrayIcon();
    setupShortcuts();
    createWelcomeTab();
}

APIExplorerPro::~APIExplorerPro()
{
    saveSettings();
}

void APIExplorerPro::setupUI()
{
    setStyleSheet(darkMode 
        ? "background: #1e1e1e; color: white;"
        : "background: #f5f5f5; color: #333;");
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    
    // Header
    QWidget *header = new QWidget();
    header->setStyleSheet(
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
        "stop:0 #4CAF50, stop:0.5 #2196F3, stop:1 #9C27B0);"
        "padding: 10px 20px;"
    );
    
    QHBoxLayout *headerLayout = new QHBoxLayout(header);
    
    QLabel *title = new QLabel("🚀 API Explorer Pro v1.0.0");
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: white;");
    
    searchBox = new QLineEdit();
    searchBox->setPlaceholderText("🔍 Search APIs...");
    searchBox->setStyleSheet(
        "background: rgba(255,255,255,0.9);"
        "color: #333; border-radius: 15px;"
        "padding: 8px 15px; border: none;"
    );
    
    darkModeBtn = new QPushButton(darkMode ? "☀️ Light" : "🌙 Dark");
    darkModeBtn->setStyleSheet(
        "background: rgba(255,255,255,0.2);"
        "color: white; border-radius: 5px;"
        "padding: 8px 15px; border: 1px solid rgba(255,255,255,0.3);"
    );
    
    headerLayout->addWidget(title);
    headerLayout->addStretch();
    headerLayout->addWidget(searchBox);
    headerLayout->addWidget(darkModeBtn);
    
    // Main content
    QHBoxLayout *contentLayout = new QHBoxLayout();
    
    // Sidebar
    QWidget *sidebar = new QWidget();
    sidebar->setFixedWidth(250);
    sidebar->setStyleSheet(darkMode 
        ? "background: #252526; border-right: 1px solid #444;"
        : "background: white; border-right: 1px solid #ddd;");
    
    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(10, 10, 10, 10);
    
    QLabel *sidebarTitle = new QLabel("📡 APIs");
    sidebarTitle->setStyleSheet("font-weight: bold; font-size: 16px; margin-bottom: 10px;");
    
    apiList = new QListWidget();
    apiList->setStyleSheet(
        darkMode
        ? "QListWidget { background: #252526; border: none; color: white; }"
          "QListWidget::item { padding: 12px; border-bottom: 1px solid #333; }"
          "QListWidget::item:selected { background: #4CAF50; color: white; }"
        : "QListWidget { background: white; border: none; color: #333; }"
          "QListWidget::item { padding: 12px; border-bottom: 1px solid #eee; }"
          "QListWidget::item:selected { background: #4CAF50; color: white; }"
    );
    
    QPushButton *welcomeBtn = new QPushButton("🏠 Welcome");
    QPushButton *aboutBtn = new QPushButton("📖 About");
    QString btnStyle = darkModeBtn->styleSheet();
    welcomeBtn->setStyleSheet(btnStyle);
    aboutBtn->setStyleSheet(btnStyle);
    
    sidebarLayout->addWidget(sidebarTitle);
    sidebarLayout->addWidget(apiList, 1);
    sidebarLayout->addWidget(welcomeBtn);
    sidebarLayout->addWidget(aboutBtn);
    
    // Tab area
    tabWidget = new QTabWidget();
    tabWidget->setStyleSheet(
        darkMode
        ? "QTabWidget::pane { border: 1px solid #444; background: #1e1e1e; }"
          "QTabBar::tab { background: #2d2d2d; color: white; padding: 8px 16px; }"
          "QTabBar::tab:selected { background: #4CAF50; }"
        : "QTabWidget::pane { border: 1px solid #ddd; background: white; }"
          "QTabBar::tab { background: #f0f0f0; color: #333; padding: 8px 16px; }"
          "QTabBar::tab:selected { background: #4CAF50; color: white; }"
    );
    tabWidget->setTabsClosable(true);
    
    contentLayout->addWidget(sidebar);
    contentLayout->addWidget(tabWidget, 1);
    
    // Status bar
    QWidget *statusBar = new QWidget();
    statusBar->setStyleSheet(darkMode 
        ? "background: #2d2d2d; border-top: 1px solid #444;"
        : "background: #f0f0f0; border-top: 1px solid #ddd;");
    
    QHBoxLayout *statusLayout = new QHBoxLayout(statusBar);
    statusLabel = new QLabel("Ready");
    QLabel *timeLabel = new QLabel();
    
    statusLayout->addWidget(statusLabel);
    statusLayout->addStretch();
    statusLayout->addWidget(timeLabel);
    
    // Timer for clock
    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, [timeLabel]() {
        timeLabel->setText(QDateTime::currentDateTime().toString("hh:mm:ss"));
    });
    timer->start(1000);
    
    // Progress bar
    progressBar = new QProgressBar();
    progressBar->setVisible(false);
    progressBar->setStyleSheet(
        "QProgressBar { border: none; height: 3px; }"
        "QProgressBar::chunk { background: #4CAF50; }"
    );
    
    // Add to main layout
    mainLayout->addWidget(header);
    mainLayout->addLayout(contentLayout);
    mainLayout->addWidget(progressBar);
    mainLayout->addWidget(statusBar);
    
    // Connect signals
    connect(apiList, &QListWidget::itemClicked, this, &APIExplorerPro::showSelectedAPI);
    connect(darkModeBtn, &QPushButton::clicked, this, &APIExplorerPro::toggleDarkMode);
    connect(aboutBtn, &QPushButton::clicked, this, &APIExplorerPro::showAbout);
    connect(welcomeBtn, &QPushButton::clicked, this, &APIExplorerPro::showWelcomeScreen);
    connect(searchBox, &QLineEdit::textChanged, this, &APIExplorerPro::filterAPIList);
    connect(tabWidget, &QTabWidget::tabCloseRequested, [this](int index) {
        tabWidget->removeTab(index);
        if (tabWidget->count() == 0) createWelcomeTab();
    });
    
    searchBox->setFocus();
}

void APIExplorerPro::setupAPIList()
{
    apiList->clear();
    
    QStringList apis = {
        "🌤️ Weather API",
        "🗺️ Geocoding API", 
        "🪙 Currency API",
        "📚 Books API",
        "🧑‍💻 GitHub API",
        "🪐 Images API",
        "💬 AI Chat API"
    };
    
    for (const QString &api : apis) {
        QListWidgetItem *item = new QListWidgetItem(api);
        apiList->addItem(item);
    }
    
    updateStatus("API list loaded");
}

void APIExplorerPro::filterAPIList(const QString &filter)
{
    for (int i = 0; i < apiList->count(); ++i) {
        QListWidgetItem *item = apiList->item(i);
        item->setHidden(!item->text().contains(filter, Qt::CaseInsensitive));
    }
}

void APIExplorerPro::showSelectedAPI()
{
    QListWidgetItem *item = apiList->currentItem();
    if (!item) return;
    
    QString apiName = item->text();
    lastUsedAPI = apiName;
    
    progressBar->setVisible(true);
    updateStatus("Loading " + apiName + "...");
    
    // Close existing tabs except welcome
    for (int i = tabWidget->count() - 1; i >= 0; i--) {
        if (tabWidget->tabText(i) != "Welcome") {
            tabWidget->removeTab(i);
        }
    }
    
    // Create API widget
    QWidget *apiWidget = nullptr;
    QString tabName;
    
    if (apiName == "🌤️ Weather API") {
        apiWidget = new WeatherWidget();
        tabName = "Weather";
    }
    else if (apiName == "🗺️ Geocoding API") {
        apiWidget = new GeocodingWidget();
        tabName = "Geocoding";
    }
    else if (apiName == "🪙 Currency API") {
        apiWidget = new CurrencyWidget();
        tabName = "Currency";
    }
    else if (apiName == "📚 Books API") {
        apiWidget = new BooksWidget();
        tabName = "Books";
    }
    else if (apiName == "🧑‍💻 GitHub API") {
        apiWidget = new GitHubWidget();
        tabName = "GitHub";
    }
    else if (apiName == "🪐 Images API") {
        apiWidget = new ImagesWidget();
        tabName = "Images";
    }
    else if (apiName == "💬 AI Chat API") {
        apiWidget = new AIWidget();
        tabName = "AI Chat";
    }
    
    if (apiWidget) {
        tabWidget->addTab(apiWidget, tabName);
        updateStatus(apiName + " loaded");
    }
    
    QTimer::singleShot(500, [this]() { progressBar->setVisible(false); });
}

void APIExplorerPro::createWelcomeTab()
{
    QWidget *welcome = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(welcome);
    
    QLabel *title = new QLabel("🚀 Welcome to API Explorer Pro!");
    title->setStyleSheet("font-size: 24px; font-weight: bold; margin: 20px 0;");
    title->setAlignment(Qt::AlignCenter);
    
    QLabel *desc = new QLabel(
        "A powerful tool for exploring and testing various APIs.<br>"
        "Select an API from the sidebar to get started!"
    );
    desc->setAlignment(Qt::AlignCenter);
    desc->setWordWrap(true);
    
    layout->addWidget(title);
    layout->addWidget(desc);
    layout->addStretch();
    
    tabWidget->addTab(welcome, "Welcome");
}

void APIExplorerPro::toggleDarkMode()
{
    darkMode = !darkMode;
    setupUI();
    updateStatus(darkMode ? "Dark mode enabled" : "Light mode enabled");
}

void APIExplorerPro::showAbout()
{
    QMessageBox::about(this, "About",
        "<h2>API Explorer Pro v1.0.0</h2>"
        "<p>A comprehensive API testing tool built with Qt 6.</p>"
        "<p>Features multiple API integrations, theme support, and more.</p>"
        "<hr><p>© 2024 API Explorer Pro</p>"
    );
}

void APIExplorerPro::showSettings()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Settings");
    dialog.setMinimumSize(400, 300);
    
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    
    QGroupBox *themeGroup = new QGroupBox("Theme");
    QVBoxLayout *themeLayout = new QVBoxLayout(themeGroup);
    
    QRadioButton *darkRadio = new QRadioButton("Dark");
    QRadioButton *lightRadio = new QRadioButton("Light");
    darkRadio->setChecked(darkMode);
    lightRadio->setChecked(!darkMode);
    
    themeLayout->addWidget(darkRadio);
    themeLayout->addWidget(lightRadio);
    
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    
    layout->addWidget(themeGroup);
    layout->addStretch();
    layout->addWidget(buttons);
    
    connect(buttons, &QDialogButtonBox::accepted, [this, &dialog, darkRadio]() {
        bool newMode = darkRadio->isChecked();
        if (newMode != darkMode) {
            darkMode = newMode;
            setupUI();
        }
        dialog.accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    
    dialog.exec();
}

void APIExplorerPro::exportConfig()
{
    QString file = QFileDialog::getSaveFileName(this, "Export", "config.json", "JSON (*.json)");
    if (file.isEmpty()) return;
    
    QFile f(file);
    if (f.open(QIODevice::WriteOnly)) {
        QJsonObject config;
        config["darkMode"] = darkMode;
        config["lastAPI"] = lastUsedAPI;
        f.write(QJsonDocument(config).toJson());
        f.close();
        updateStatus("Configuration exported");
    }
}

void APIExplorerPro::importConfig()
{
    QString file = QFileDialog::getOpenFileName(this, "Import", "", "JSON (*.json)");
    if (file.isEmpty()) return;
    
    QFile f(file);
    if (f.open(QIODevice::ReadOnly)) {
        QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        if (doc.isObject()) {
            QJsonObject config = doc.object();
            darkMode = config["darkMode"].toBool(darkMode);
            lastUsedAPI = config["lastAPI"].toString();
            setupUI();
            updateStatus("Configuration imported");
        }
        f.close();
    }
}

void APIExplorerPro::showAPIInfo()
{
    QWidget *info = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(info);
    
    QTextEdit *text = new QTextEdit();
    text->setReadOnly(true);
    text->setHtml("<h2>API Information</h2><p>Details about available APIs...</p>");
    
    layout->addWidget(text);
    tabWidget->addTab(info, "API Info");
}

void APIExplorerPro::showWelcomeScreen()
{
    createWelcomeTab();
    tabWidget->setCurrentIndex(tabWidget->count() - 1);
}

void APIExplorerPro::setupTrayIcon()
{
    trayIcon = new QSystemTrayIcon(QIcon(":/icons/app_icon.png"), this);
    trayMenu = new QMenu(this);
    
    trayMenu->addAction("Restore", this, &APIExplorerPro::restoreFromTray);
    trayMenu->addAction("Minimize", this, &APIExplorerPro::minimizeToTray);
    trayMenu->addSeparator();
    trayMenu->addAction("Quit", this, &APIExplorerPro::quitApplication);
    
    trayIcon->setContextMenu(trayMenu);
    trayIcon->show();
    
    connect(trayIcon, &QSystemTrayIcon::activated, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::DoubleClick) restoreFromTray();
    });
}

void APIExplorerPro::setupShortcuts()
{
    // CORRECT Qt 6 way
    QShortcut *findShortcut = new QShortcut(QKeySequence::Find, this);
    connect(findShortcut, &QShortcut::activated, [this]() {
        searchBox->setFocus();
        searchBox->selectAll();
    });
    
    QShortcut *quitShortcut = new QShortcut(QKeySequence::Quit, this);
    connect(quitShortcut, &QShortcut::activated, this, &APIExplorerPro::quitApplication);
    
    QShortcut *closeShortcut = new QShortcut(QKeySequence::Close, this);
    connect(closeShortcut, &QShortcut::activated, [this]() {
        if (tabWidget->currentIndex() >= 0) {
            tabWidget->removeTab(tabWidget->currentIndex());
            if (tabWidget->count() == 0) createWelcomeTab();
        }
    });
    
    QShortcut *darkShortcut = new QShortcut(QKeySequence("Ctrl+D"), this);
    connect(darkShortcut, &QShortcut::activated, this, &APIExplorerPro::toggleDarkMode);
}

void APIExplorerPro::loadSettings()
{
    QSettings settings("APIExplorerPro", "Settings");
    darkMode = settings.value("darkMode", true).toBool();
    lastUsedAPI = settings.value("lastUsedAPI", "").toString();
}

void APIExplorerPro::saveSettings()
{
    QSettings settings("APIExplorerPro", "Settings");
    settings.setValue("darkMode", darkMode);
    settings.setValue("lastUsedAPI", lastUsedAPI);
    settings.setValue("geometry", saveGeometry());
}

void APIExplorerPro::closeEvent(QCloseEvent *event)
{
    saveSettings();
    event->accept();
}

void APIExplorerPro::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape && searchBox->hasFocus()) {
        searchBox->clear();
        filterAPIList("");
    }
    QDialog::keyPressEvent(event);
}

void APIExplorerPro::minimizeToTray()
{
    hide();
    trayIcon->showMessage("API Explorer Pro", "Minimized to tray", QSystemTrayIcon::Information, 2000);
}

void APIExplorerPro::restoreFromTray()
{
    show();
    raise();
    activateWindow();
}

void APIExplorerPro::quitApplication()
{
    saveSettings();
    QApplication::quit();
}

void APIExplorerPro::updateStatus(const QString &message, bool isError)
{
    statusLabel->setText(message);
    statusLabel->setStyleSheet(isError ? "color: #f44336;" : "color: #4CAF50;");
    QTimer::singleShot(5000, this, &APIExplorerPro::clearStatus);
}

void APIExplorerPro::clearStatus()
{
    statusLabel->setText("Ready");
    statusLabel->setStyleSheet(darkMode ? "color: #4CAF50;" : "color: #2196F3;");
}