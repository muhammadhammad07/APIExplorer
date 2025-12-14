#ifndef GITHUBWIDGET_H
#define GITHUBWIDGET_H

#include <QWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>
#include <QJsonArray>

QT_BEGIN_NAMESPACE
class QLineEdit;
class QPushButton;
class QListWidget;
class QTextEdit;
class QLabel;
class QComboBox;
class QTableWidget;
QT_END_NAMESPACE

class GitHubWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GitHubWidget(QWidget *parent = nullptr);

private slots:
    void searchUser();
    void searchRepositories();
    void viewUserProfile();
    void showTrendingRepos();
    void onNetworkReply(QNetworkReply *reply);
    void clearResults();  // Changed from onClearButtonClicked to match implementation

private:
    void setupUI();
    void parseUserData(const QJsonObject &user);
    void parseRepositories(const QJsonArray &repos);
    void parseTrendingRepos(const QByteArray &html);
    void displayError(const QString &error);
    
    QNetworkAccessManager *networkManager;
    
    // UI Elements
    QLineEdit *usernameEdit;
    QLineEdit *repoSearchEdit;
    QComboBox *languageCombo;
    QPushButton *searchUserBtn;
    QPushButton *searchRepoBtn;
    QPushButton *trendingBtn;
    QPushButton *clearBtn;
    
    QLabel *avatarLabel;
    QLabel *nameLabel;
    QLabel *bioLabel;
    QLabel *statsLabel;
    
    QListWidget *repoList;
    QTableWidget *repoTable;
    QTextEdit *readmeText;
    
    QString currentUsername;
};

#endif // GITHUBWIDGET_H