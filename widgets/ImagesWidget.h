#ifndef IMAGESWIDGET_H
#define IMAGESWIDGET_H

#include <QWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QListWidgetItem>  // Add this line

// Forward declarations
QT_BEGIN_NAMESPACE
class QLineEdit;
class QPushButton;
class QComboBox;
class QListWidget;
class QLabel;
class QScrollArea;
class QTabWidget;
class QTextEdit;
class QCheckBox;
class QGroupBox;
class QSettings;
QT_END_NAMESPACE

class ImagesWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ImagesWidget(QWidget *parent = nullptr);

private slots:
    void searchImages();
    void browseCollections();
    void loadMoreImages();
    void loadMoreCollections();
    void imageDoubleClicked(QListWidgetItem *item);
    void collectionDoubleClicked(QListWidgetItem *item);
    void onNetworkReply(QNetworkReply *reply);
    void onImageDownloaded(QNetworkReply *reply);
    void clearResults();
    void openImageInBrowser();
    void showSearchTab();
    void showCollectionsTab();
    
private:
    void setupUI();
    void displayImages(const QJsonArray &images);
    void displayCollections(const QJsonArray &collections);
    void displayCollectionPhotos(const QJsonArray &photos);
    void showImageDetails(const QString &imageUrl, const QString &title,
                         const QString &description, const QString &author,
                         int likes, int downloads, int views);
    void showCollectionDetails(const QJsonObject &collection);
    void addImageToGrid(const QString &imageUrl, const QString &title, 
                       const QString &author, int likes, int width, int height);
    void addCollectionToList(const QJsonObject &collection);
    QString getApiKey();
    void showError(const QString &error);
    void showMessage(const QString &message, bool isError = false);
    
    QNetworkAccessManager *networkManager;
    QNetworkAccessManager *imageDownloadManager;
    
    // UI Elements
    QLineEdit *searchEdit;
    QLineEdit *apiKeyEdit;
    QComboBox *orientationCombo;
    QComboBox *colorCombo;
    QComboBox *sortCombo;
    QComboBox *collectionSortCombo;
    QPushButton *searchBtn;
    QPushButton *collectionsBtn;
    QPushButton *clearBtn;
    QPushButton *loadMoreBtn;
    QPushButton *loadMoreCollectionsBtn;
    QLabel *statusLabel;
    
    QTabWidget *tabWidget;
    QListWidget *imageList;
    QListWidget *collectionsList;
    QListWidget *collectionPhotosList;
    QScrollArea *detailsArea;
    QLabel *detailsLabel;
    
    // Data
    int currentPage;
    int currentCollectionsPage;
    QString currentQuery;
    QString selectedImageUrl;
    QString currentCollectionId;
    bool isBrowsingCollection;
};

#endif // IMAGESWIDGET_H