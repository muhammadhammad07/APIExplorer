#ifndef APIEXPLORERPRO_H
#define APIEXPLORERPRO_H

#include <QDialog>
#include <QListWidget>
#include <QTabWidget>
#include <QLineEdit>
#include <QProgressBar>
#include <QLabel>
#include <QSystemTrayIcon>

QT_BEGIN_NAMESPACE
class QMenu;
class QAction;
class QShortcut;
QT_END_NAMESPACE

class APIExplorerPro : public QDialog
{
    Q_OBJECT

public:
    explicit APIExplorerPro(QWidget *parent = nullptr);
    ~APIExplorerPro();

protected:
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void showSelectedAPI();
    void filterAPIList(const QString &filter);
    void toggleDarkMode();
    void showAbout();
    void showSettings();
    void exportConfig();
    void importConfig();
    void showAPIInfo();
    void showWelcomeScreen();
    void minimizeToTray();
    void restoreFromTray();
    void quitApplication();
    void clearStatus();

private:
    void setupUI();
    void setupAPIList();
    void setupTrayIcon();
    void setupShortcuts();
    void loadSettings();
    void saveSettings();
    void updateStatus(const QString &message, bool isError = false);
    
    void createWelcomeTab();
    void createAPIInfoTab();

    // UI Components
    QListWidget *apiList;
    QTabWidget *tabWidget;
    QLineEdit *searchBox;
    QProgressBar *progressBar;
    QLabel *statusLabel;
    
    // Buttons
    QPushButton *darkModeBtn;
    
    // System tray
    QSystemTrayIcon *trayIcon;
    QMenu *trayMenu;
    
    // Data
    QMap<QString, QString> apiInfo;
    bool darkMode;
    QString lastUsedAPI;
};

#endif // APIEXPLORERPRO_H