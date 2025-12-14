#include "GitHubWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QTextEdit>
#include <QLabel>
#include <QComboBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QUrl>
#include <QPixmap>
#include <QBuffer>
#include <QNetworkRequest>
#include <QNetworkAccessManager>

GitHubWidget::GitHubWidget(QWidget *parent) : QWidget(parent)
{
    networkManager = new QNetworkAccessManager(this);
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &GitHubWidget::onNetworkReply);
    
    setupUI();
}

void GitHubWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    
    // Header
    QLabel *header = new QLabel("🧑‍💻 GitHub Explorer");
    header->setStyleSheet("font-size: 20px; font-weight: bold; color: #4CAF50; padding: 10px;");
    mainLayout->addWidget(header);
    
    // Search area
    QWidget *searchWidget = new QWidget();
    searchWidget->setStyleSheet("background: #2d2d2d; border-radius: 8px; padding: 15px;");
    QVBoxLayout *searchLayout = new QVBoxLayout(searchWidget);
    
    // User search
    QHBoxLayout *userSearchLayout = new QHBoxLayout();
    QLabel *userLabel = new QLabel("Search User:");
    userLabel->setStyleSheet("color: white; font-weight: bold;");
    usernameEdit = new QLineEdit();
    usernameEdit->setPlaceholderText("Enter GitHub username (e.g., torvalds)");
    usernameEdit->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    searchUserBtn = new QPushButton("🔍 Search");
    searchUserBtn->setStyleSheet(
        "QPushButton { background: #4CAF50; color: white; border: none; padding: 8px 15px; border-radius: 5px; font-weight: bold; }"
        "QPushButton:hover { background: #45a049; }"
    );
    QPushButton *viewProfileBtn = new QPushButton("🌐 View Profile");
    viewProfileBtn->setStyleSheet(
        "QPushButton { background: #007acc; color: white; border: none; padding: 8px 15px; border-radius: 5px; font-weight: bold; }"
        "QPushButton:hover { background: #005a9e; }"
    );
    
    userSearchLayout->addWidget(userLabel);
    userSearchLayout->addWidget(usernameEdit);
    userSearchLayout->addWidget(searchUserBtn);
    userSearchLayout->addWidget(viewProfileBtn);
    
    // Repository search
    QHBoxLayout *repoSearchLayout = new QHBoxLayout();
    QLabel *repoLabel = new QLabel("Search Repos:");
    repoLabel->setStyleSheet("color: white; font-weight: bold;");
    repoSearchEdit = new QLineEdit();
    repoSearchEdit->setPlaceholderText("Search repositories (e.g., 'machine learning python')");
    repoSearchEdit->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    languageCombo = new QComboBox();
    languageCombo->addItems({"All", "JavaScript", "Python", "Java", "C++", "Go", "Rust", "TypeScript", "C#", "PHP", "Ruby"});
    languageCombo->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    searchRepoBtn = new QPushButton("🔍 Search Repos");
    searchRepoBtn->setStyleSheet(
        "QPushButton { background: #FF9800; color: white; border: none; padding: 8px 15px; border-radius: 5px; font-weight: bold; }"
        "QPushButton:hover { background: #e68900; }"
    );
    
    repoSearchLayout->addWidget(repoLabel);
    repoSearchLayout->addWidget(repoSearchEdit);
    repoSearchLayout->addWidget(languageCombo);
    repoSearchLayout->addWidget(searchRepoBtn);
    
    // Trending button
    trendingBtn = new QPushButton("🔥 Trending Today");
    trendingBtn->setStyleSheet(
        "QPushButton { background: #f44336; color: white; border: none; padding: 8px 15px; border-radius: 5px; font-weight: bold; }"
        "QPushButton:hover { background: #d32f2f; }"
    );
    
    clearBtn = new QPushButton("🗑️ Clear");
    clearBtn->setStyleSheet(
        "QPushButton { background: #757575; color: white; border: none; padding: 8px 15px; border-radius: 5px; font-weight: bold; }"
        "QPushButton:hover { background: #616161; }"
    );
    
    searchLayout->addLayout(userSearchLayout);
    searchLayout->addLayout(repoSearchLayout);
    searchLayout->addWidget(trendingBtn);
    searchLayout->addWidget(clearBtn);
    
    // Results area
    QTabWidget *resultsTabs = new QTabWidget();
    resultsTabs->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #444; background: #1e1e1e; }"
        "QTabBar::tab { background: #2d2d2d; color: white; padding: 8px 16px; }"
        "QTabBar::tab:selected { background: #4CAF50; }"
    );
    
    // User info tab
    QWidget *userTab = new QWidget();
    QVBoxLayout *userLayout = new QVBoxLayout(userTab);
    
    QWidget *userInfoWidget = new QWidget();
    userInfoWidget->setStyleSheet("background: #2d2d2d; border-radius: 8px; padding: 15px;");
    QHBoxLayout *userInfoLayout = new QHBoxLayout(userInfoWidget);
    
    avatarLabel = new QLabel();
    avatarLabel->setFixedSize(120, 120);
    avatarLabel->setStyleSheet("border: 3px solid #4CAF50; border-radius: 60px;");
    
    QVBoxLayout *userDetailsLayout = new QVBoxLayout();
    nameLabel = new QLabel("No user selected");
    nameLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: white;");
    
    bioLabel = new QLabel();
    bioLabel->setStyleSheet("color: #b0b0b0; font-size: 14px;");
    bioLabel->setWordWrap(true);
    
    statsLabel = new QLabel();
    statsLabel->setStyleSheet("color: #4CAF50; font-size: 14px;");
    
    userDetailsLayout->addWidget(nameLabel);
    userDetailsLayout->addWidget(bioLabel);
    userDetailsLayout->addWidget(statsLabel);
    userDetailsLayout->addStretch();
    
    userInfoLayout->addWidget(avatarLabel);
    userInfoLayout->addLayout(userDetailsLayout);
    
    userLayout->addWidget(userInfoWidget);
    
    // Repository list
    repoList = new QListWidget();
    repoList->setStyleSheet(
        "QListWidget { border: none; background: #2d2d2d; color: white; }"
        "QListWidget::item { padding: 12px; border-bottom: 1px solid #444; }"
        "QListWidget::item:selected { background: #4CAF50; }"
    );
    userLayout->addWidget(new QLabel("Repositories:"));
    userLayout->addWidget(repoList);
    
    // Repositories tab
    QWidget *reposTab = new QWidget();
    QVBoxLayout *reposLayout = new QVBoxLayout(reposTab);
    
    repoTable = new QTableWidget();
    repoTable->setColumnCount(6);
    repoTable->setHorizontalHeaderLabels({"Name", "⭐ Stars", "🍴 Forks", "📅 Updated", "Language", "Description"});
    repoTable->setStyleSheet(
        "QTableWidget { background: #2d2d2d; color: white; border: none; }"
        "QHeaderView::section { background: #3d3d3d; color: white; padding: 8px; }"
        "QTableWidget::item { padding: 8px; border-bottom: 1px solid #444; }"
        "QTableWidget::item:selected { background: #4CAF50; }"
    );
    repoTable->horizontalHeader()->setStretchLastSection(true);
    repoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    
    reposLayout->addWidget(repoTable);
    
    // Readme tab
    QWidget *readmeTab = new QWidget();
    QVBoxLayout *readmeLayout = new QVBoxLayout(readmeTab);
    
    readmeText = new QTextEdit();
    readmeText->setReadOnly(true);
    readmeText->setStyleSheet(
        "QTextEdit { background: #2d2d2d; color: white; border: none; font-family: 'Courier New'; padding: 10px; }"
    );
    readmeLayout->addWidget(new QLabel("README.md:"));
    readmeLayout->addWidget(readmeText);
    
    resultsTabs->addTab(userTab, "👤 User Profile");
    resultsTabs->addTab(reposTab, "📦 Repositories");
    resultsTabs->addTab(readmeTab, "📄 README");
    
    mainLayout->addWidget(searchWidget);
    mainLayout->addWidget(resultsTabs);
    
    // Connect signals
    connect(searchUserBtn, &QPushButton::clicked, this, &GitHubWidget::searchUser);
    connect(searchRepoBtn, &QPushButton::clicked, this, &GitHubWidget::searchRepositories);
    connect(viewProfileBtn, &QPushButton::clicked, this, &GitHubWidget::viewUserProfile);
    connect(trendingBtn, &QPushButton::clicked, this, &GitHubWidget::showTrendingRepos);
    connect(clearBtn, &QPushButton::clicked, this, &GitHubWidget::clearResults);
    connect(repoList, &QListWidget::itemClicked, [this](QListWidgetItem *item) {
        QString repoName = item->text();
        // Here you could fetch README for the selected repo
        QMessageBox::information(this, "Repository", "Selected: " + repoName);
    });
}

void GitHubWidget::searchUser()
{
    QString username = usernameEdit->text().trimmed();
    if (username.isEmpty()) {
        QMessageBox::warning(this, "Input Error", "Please enter a GitHub username");
        return;
    }
    
    currentUsername = username;
    clearResults();
    
    // Fetch user data
    QUrl url("https://api.github.com/users/" + username);
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "APIExplorerPro/1.0");
    networkManager->get(request);
    
    // Also fetch user repositories
    QUrl reposUrl("https://api.github.com/users/" + username + "/repos?sort=updated&per_page=100");
    QNetworkRequest reposRequest(reposUrl);
    reposRequest.setRawHeader("User-Agent", "APIExplorerPro/1.0");
    networkManager->get(reposRequest);
}

void GitHubWidget::searchRepositories()
{
    QString query = repoSearchEdit->text().trimmed();
    QString language = languageCombo->currentText();
    
    if (query.isEmpty()) {
        QMessageBox::warning(this, "Input Error", "Please enter search keywords");
        return;
    }
    
    QString urlStr = "https://api.github.com/search/repositories?q=" + query;
    if (language != "All") {
        urlStr += "+language:" + language;
    }
    urlStr += "&sort=stars&order=desc&per_page=50";
    
    QUrl url(urlStr);
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "APIExplorerPro/1.0");
    networkManager->get(request);
}

void GitHubWidget::viewUserProfile()
{
    QString username = usernameEdit->text().trimmed();
    if (username.isEmpty()) {
        QMessageBox::warning(this, "Input Error", "Please enter a username first");
        return;
    }
    
    QDesktopServices::openUrl(QUrl("https://github.com/" + username));
}

void GitHubWidget::showTrendingRepos()
{
    // GitHub doesn't have an official trending API, so we'll use a web scrape approach
    QUrl url("https://github.com/trending");
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "APIExplorerPro/1.0");
    networkManager->get(request);
}

void GitHubWidget::onNetworkReply(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        displayError(reply->errorString());
        reply->deleteLater();
        return;
    }
    
    QByteArray data = reply->readAll();
    QString urlStr = reply->url().toString();
    
    if (urlStr.contains("api.github.com/users/") && !urlStr.contains("/repos")) {
        // User data
        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (doc.isObject()) {
            parseUserData(doc.object());
        }
    }
    else if (urlStr.contains("/repos")) {
        // User repositories
        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (doc.isArray()) {
            parseRepositories(doc.array());
        }
        else if (doc.isObject() && doc.object().contains("items")) {
            // Search results
            parseRepositories(doc.object()["items"].toArray());
        }
    }
    else if (urlStr.contains("github.com/trending")) {
        // Trending repos HTML
        parseTrendingRepos(data);
    }
    
    reply->deleteLater();
}

void GitHubWidget::parseUserData(const QJsonObject &user)
{
    QString name = user["name"].toString();
    QString login = user["login"].toString();
    QString bio = user["bio"].toString();
    QString avatarUrl = user["avatar_url"].toString();
    int followers = user["followers"].toInt();
    int following = user["following"].toInt();
    int publicRepos = user["public_repos"].toInt();
    
    // Update UI
    nameLabel->setText(name.isEmpty() ? login : name + " (@" + login + ")");
    bioLabel->setText(bio.isEmpty() ? "No bio available" : bio);
    statsLabel->setText(
        QString("👥 %1 followers · %2 following · 📦 %3 public repos")
            .arg(followers).arg(following).arg(publicRepos)
    );
    
    // Load avatar
    QNetworkRequest request(avatarUrl);
    networkManager->get(request);
}

void GitHubWidget::parseRepositories(const QJsonArray &repos)
{
    repoList->clear();
    repoTable->setRowCount(0);
    
    int row = 0;
    for (const QJsonValue &repoValue : repos) {
        QJsonObject repo = repoValue.toObject();
        
        QString name = repo["name"].toString();
        QString description = repo["description"].toString();
        QString language = repo["language"].toString();
        int stars = repo["stargazers_count"].toInt();
        int forks = repo["forks_count"].toInt();
        QString updated = repo["updated_at"].toString();
        QString htmlUrl = repo["html_url"].toString();
        
        // Add to list
        repoList->addItem(name);
        
        // Add to table
        repoTable->insertRow(row);
        repoTable->setItem(row, 0, new QTableWidgetItem(name));
        repoTable->setItem(row, 1, new QTableWidgetItem(QString::number(stars)));
        repoTable->setItem(row, 2, new QTableWidgetItem(QString::number(forks)));
        repoTable->setItem(row, 3, new QTableWidgetItem(QDateTime::fromString(updated, Qt::ISODate).toString("yyyy-MM-dd")));
        repoTable->setItem(row, 4, new QTableWidgetItem(language.isEmpty() ? "N/A" : language));
        repoTable->setItem(row, 5, new QTableWidgetItem(description.isEmpty() ? "No description" : description));
        
        row++;
    }
    
    repoTable->resizeColumnsToContents();
}

void GitHubWidget::parseTrendingRepos(const QByteArray &html)
{
    QString htmlStr = QString::fromUtf8(html);
    QTextStream stream(&htmlStr);
    QString line;
    
    repoTable->setRowCount(0);
    repoTable->setHorizontalHeaderLabels({"Repository", "Description", "Language", "⭐ Stars Today"});
    
    int row = 0;
    // This is a simplified parser - real implementation would need more robust HTML parsing
    while (!stream.atEnd()) {
        line = stream.readLine();
        
        if (line.contains("class=\"Box-row\"")) {
            // Parse repository info from HTML
            QString repoName, description, language, starsToday;
            
            // Read next lines to extract info
            for (int i = 0; i < 10 && !stream.atEnd(); i++) {
                QString nextLine = stream.readLine();
                
                if (nextLine.contains("href=\"/") && repoName.isEmpty()) {
                    int start = nextLine.indexOf("href=\"/") + 7;
                    int end = nextLine.indexOf("\"", start);
                    if (start > 6 && end > start) {
                        repoName = nextLine.mid(start, end - start);
                    }
                }
                else if (nextLine.contains("class=\"col-9 text-gray my-1 pr-4\"") && description.isEmpty()) {
                    int start = nextLine.indexOf(">") + 1;
                    int end = nextLine.lastIndexOf("<");
                    if (start > 0 && end > start) {
                        description = nextLine.mid(start, end - start).trimmed();
                    }
                }
                else if (nextLine.contains("programmingLanguage") && language.isEmpty()) {
                    int start = nextLine.lastIndexOf(">") + 1;
                    int end = nextLine.lastIndexOf("<");
                    if (start > 0 && end > start) {
                        language = nextLine.mid(start, end - start).trimmed();
                    }
                }
                else if (nextLine.contains("svg class=\"octicon octicon-star\"") && starsToday.isEmpty()) {
                    for (int j = 0; j < 3 && !stream.atEnd(); j++) {
                        QString starLine = stream.readLine();
                        if (starLine.contains("</svg>")) {
                            starLine = stream.readLine().trimmed();
                            if (!starLine.isEmpty()) {
                                starsToday = starLine;
                                break;
                            }
                        }
                    }
                }
            }
            
            if (!repoName.isEmpty()) {
                repoTable->insertRow(row);
                repoTable->setItem(row, 0, new QTableWidgetItem(repoName));
                repoTable->setItem(row, 1, new QTableWidgetItem(description));
                repoTable->setItem(row, 2, new QTableWidgetItem(language));
                repoTable->setItem(row, 3, new QTableWidgetItem(starsToday));
                row++;
            }
        }
    }
}

void GitHubWidget::displayError(const QString &error)
{
    QMessageBox::critical(this, "API Error", 
        QString("Failed to fetch data:\n%1\n\nPlease check your internet connection and try again.").arg(error));
}

void GitHubWidget::clearResults()
{
    nameLabel->setText("No user selected");
    bioLabel->clear();
    statsLabel->clear();
    avatarLabel->clear();
    repoList->clear();
    repoTable->setRowCount(0);
    readmeText->clear();
}