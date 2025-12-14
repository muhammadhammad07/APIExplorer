#include "ImagesWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QListWidget>
#include <QLabel>
#include <QScrollArea>
#include <QTabWidget>
#include <QTextEdit>
#include <QCheckBox>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QPixmap>
#include <QBuffer>
#include <QListWidgetItem>
#include <QApplication>
#include <QClipboard>
#include <QMenu>
#include <QAction>
#include <QGroupBox>
#include <QRadioButton>
#include <QSettings>

ImagesWidget::ImagesWidget(QWidget *parent) : QWidget(parent), 
    currentPage(1), currentCollectionsPage(1), isBrowsingCollection(false)
{
    networkManager = new QNetworkAccessManager(this);
    imageDownloadManager = new QNetworkAccessManager(this);
    
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &ImagesWidget::onNetworkReply);
    connect(imageDownloadManager, &QNetworkAccessManager::finished,
            this, &ImagesWidget::onImageDownloaded);
    
    setupUI();
}

void ImagesWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    
    // Header
    QLabel *header = new QLabel("🪐 Unsplash Image Explorer");
    header->setStyleSheet("font-size: 20px; font-weight: bold; color: #FF9800; padding: 10px;");
    mainLayout->addWidget(header);
    
    // API Key section
    QGroupBox *apiGroup = new QGroupBox("API Configuration");
    apiGroup->setStyleSheet("QGroupBox { color: white; border: 1px solid #444; border-radius: 5px; padding: 10px; }");
    QHBoxLayout *apiLayout = new QHBoxLayout(apiGroup);
    
    QLabel *apiKeyLabel = new QLabel("API Key:");
    apiKeyLabel->setStyleSheet("color: white;");
    
    apiKeyEdit = new QLineEdit();
    apiKeyEdit->setPlaceholderText("Enter your Unsplash API key (get from unsplash.com/developers)");
    apiKeyEdit->setEchoMode(QLineEdit::Password);
    apiKeyEdit->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    // Load saved API key
    QSettings settings;
    QString savedKey = settings.value("unsplashApiKey", "").toString();
    if (!savedKey.isEmpty()) {
        apiKeyEdit->setText(savedKey);
    }
    
    QPushButton *saveKeyBtn = new QPushButton("💾 Save");
    saveKeyBtn->setStyleSheet(
        "QPushButton { background: #4CAF50; color: white; border: none; padding: 8px 15px; border-radius: 5px; }"
        "QPushButton:hover { background: #45a049; }"
    );
    
    apiLayout->addWidget(apiKeyLabel);
    apiLayout->addWidget(apiKeyEdit, 1);
    apiLayout->addWidget(saveKeyBtn);
    
    mainLayout->addWidget(apiGroup);
    
    // Connect save button
    connect(saveKeyBtn, &QPushButton::clicked, [this]() {
        QString key = apiKeyEdit->text().trimmed();
        if (!key.isEmpty()) {
            QSettings settings;
            settings.setValue("unsplashApiKey", key);
            QMessageBox::information(this, "Saved", "API key saved successfully!");
        }
    });
    
    // Tab widget for Search/Collections
    tabWidget = new QTabWidget();
    tabWidget->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #444; background: #1e1e1e; }"
        "QTabBar::tab { background: #2d2d2d; color: white; padding: 8px 16px; }"
        "QTabBar::tab:selected { background: #FF9800; color: white; }"
        "QTabBar::tab:hover { background: #3d3d3d; }"
    );
    
    // Search Tab
    QWidget *searchTab = new QWidget();
    QVBoxLayout *searchTabLayout = new QVBoxLayout(searchTab);
    
    // Search controls
    QWidget *searchControls = new QWidget();
    searchControls->setStyleSheet("background: #2d2d2d; border-radius: 8px; padding: 15px;");
    QVBoxLayout *searchControlsLayout = new QVBoxLayout(searchControls);
    
    // Search bar
    QHBoxLayout *searchBarLayout = new QHBoxLayout();
    searchEdit = new QLineEdit();
    searchEdit->setPlaceholderText("Search for images (e.g., 'nature landscape', 'city night')");
    searchEdit->setStyleSheet("padding: 10px; border-radius: 5px; background: white; color: black; font-size: 14px;");
    
    searchBtn = new QPushButton("🔍 Search Images");
    searchBtn->setStyleSheet(
        "QPushButton { background: #FF9800; color: white; border: none; padding: 10px 20px; border-radius: 5px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background: #e68900; }"
    );
    
    searchBarLayout->addWidget(searchEdit);
    searchBarLayout->addWidget(searchBtn);
    
    // Search filters
    QGridLayout *filtersLayout = new QGridLayout();
    
    QLabel *orientationLabel = new QLabel("Orientation:");
    orientationLabel->setStyleSheet("color: white;");
    orientationCombo = new QComboBox();
    orientationCombo->addItems({"Any", "Landscape", "Portrait", "Squarish"});
    orientationCombo->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    QLabel *colorLabel = new QLabel("Color:");
    colorLabel->setStyleSheet("color: white;");
    colorCombo = new QComboBox();
    colorCombo->addItems({"Any", "Black & White", "Black", "White", "Yellow", "Orange", 
                         "Red", "Purple", "Magenta", "Green", "Teal", "Blue"});
    colorCombo->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    QLabel *sortLabel = new QLabel("Sort by:");
    sortLabel->setStyleSheet("color: white;");
    sortCombo = new QComboBox();
    sortCombo->addItems({"Relevant", "Latest", "Popular"});
    sortCombo->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    filtersLayout->addWidget(orientationLabel, 0, 0);
    filtersLayout->addWidget(orientationCombo, 0, 1);
    filtersLayout->addWidget(colorLabel, 0, 2);
    filtersLayout->addWidget(colorCombo, 0, 3);
    filtersLayout->addWidget(sortLabel, 1, 0);
    filtersLayout->addWidget(sortCombo, 1, 1);
    
    searchControlsLayout->addLayout(searchBarLayout);
    searchControlsLayout->addLayout(filtersLayout);
    
    // Image list for search results
    imageList = new QListWidget();
    imageList->setViewMode(QListWidget::IconMode);
    imageList->setIconSize(QSize(200, 150));
    imageList->setResizeMode(QListWidget::Adjust);
    imageList->setMovement(QListWidget::Static);
    imageList->setStyleSheet(
        "QListWidget { border: none; background: #1e1e1e; }"
        "QListWidget::item { border: 2px solid transparent; border-radius: 5px; background: #2d2d2d; margin: 5px; }"
        "QListWidget::item:hover { border-color: #FF9800; background: #3d3d3d; }"
        "QListWidget::item:selected { border-color: #4CAF50; background: #3d3d3d; }"
    );
    
    loadMoreBtn = new QPushButton("⬇️ Load More Images");
    loadMoreBtn->setStyleSheet(
        "QPushButton { background: #9C27B0; color: white; border: none; padding: 10px; border-radius: 5px; margin-top: 5px; }"
        "QPushButton:hover { background: #7B1FA2; }"
        "QPushButton:disabled { background: #666; color: #999; }"
    );
    loadMoreBtn->setVisible(false);
    
    searchTabLayout->addWidget(searchControls);
    searchTabLayout->addWidget(imageList, 1);
    searchTabLayout->addWidget(loadMoreBtn);
    
    // Collections Tab
    QWidget *collectionsTab = new QWidget();
    QVBoxLayout *collectionsTabLayout = new QVBoxLayout(collectionsTab);
    
    // Collections controls
    QWidget *collectionsControls = new QWidget();
    collectionsControls->setStyleSheet("background: #2d2d2d; border-radius: 8px; padding: 15px;");
    QVBoxLayout *collectionsControlsLayout = new QVBoxLayout(collectionsControls);
    
    QHBoxLayout *collectionsBarLayout = new QHBoxLayout();
    
    collectionsBtn = new QPushButton("📚 Browse Collections");
    collectionsBtn->setStyleSheet(
        "QPushButton { background: #2196F3; color: white; border: none; padding: 10px 20px; border-radius: 5px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background: #1976D2; }"
    );
    
    QLabel *collectionSortLabel = new QLabel("Sort by:");
    collectionSortLabel->setStyleSheet("color: white;");
    collectionSortCombo = new QComboBox();
    collectionSortCombo->addItems({"Featured", "Newest", "Popular"});
    collectionSortCombo->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    collectionsBarLayout->addWidget(collectionsBtn);
    collectionsBarLayout->addWidget(collectionSortLabel);
    collectionsBarLayout->addWidget(collectionSortCombo);
    collectionsBarLayout->addStretch();
    
    collectionsControlsLayout->addLayout(collectionsBarLayout);
    
    // Collections list
    collectionsList = new QListWidget();
    collectionsList->setStyleSheet(
        "QListWidget { border: none; background: #1e1e1e; color: white; }"
        "QListWidget::item { padding: 12px; border-bottom: 1px solid #444; }"
        "QListWidget::item:selected { background: #2196F3; border-radius: 5px; }"
        "QListWidget::item:hover { background: #2d2d2d; }"
    );
    
    // Collection photos list
    collectionPhotosList = new QListWidget();
    collectionPhotosList->setViewMode(QListWidget::IconMode);
    collectionPhotosList->setIconSize(QSize(150, 100));
    collectionPhotosList->setResizeMode(QListWidget::Adjust);
    collectionPhotosList->setStyleSheet(
        "QListWidget { border: none; background: #1e1e1e; }"
        "QListWidget::item { border: 1px solid #444; border-radius: 5px; background: #2d2d2d; margin: 3px; }"
        "QListWidget::item:hover { border-color: #2196F3; }"
    );
    collectionPhotosList->setVisible(false);
    
    loadMoreCollectionsBtn = new QPushButton("⬇️ Load More Collections");
    loadMoreCollectionsBtn->setStyleSheet(
        "QPushButton { background: #9C27B0; color: white; border: none; padding: 10px; border-radius: 5px; margin-top: 5px; }"
        "QPushButton:hover { background: #7B1FA2; }"
        "QPushButton:disabled { background: #666; color: #999; }"
    );
    loadMoreCollectionsBtn->setVisible(false);
    
    collectionsTabLayout->addWidget(collectionsControls);
    collectionsTabLayout->addWidget(collectionsList, 1);
    collectionsTabLayout->addWidget(collectionPhotosList);
    collectionsTabLayout->addWidget(loadMoreCollectionsBtn);
    
    tabWidget->addTab(searchTab, "🔍 Search Images");
    tabWidget->addTab(collectionsTab, "📚 Collections");
    
    mainLayout->addWidget(tabWidget);
    
    // Details area
    QGroupBox *detailsGroup = new QGroupBox("📋 Details");
    detailsGroup->setStyleSheet("QGroupBox { color: white; border: 1px solid #444; border-radius: 5px; padding: 10px; }");
    QVBoxLayout *detailsLayout = new QVBoxLayout(detailsGroup);
    
    detailsArea = new QScrollArea();
    detailsArea->setWidgetResizable(true);
    detailsArea->setStyleSheet("background: #2d2d2d; border: none;");
    detailsArea->setMinimumHeight(200);
    
    QWidget *detailsContainer = new QWidget();
    QVBoxLayout *detailsContainerLayout = new QVBoxLayout(detailsContainer);
    
    detailsLabel = new QLabel("Select an image or collection to view details");
    detailsLabel->setStyleSheet("color: white; padding: 15px; font-size: 14px;");
    detailsLabel->setWordWrap(true);
    
    QPushButton *openBrowserBtn = new QPushButton("🌐 Open in Browser");
    openBrowserBtn->setStyleSheet(
        "QPushButton { background: #007acc; color: white; border: none; padding: 10px; border-radius: 5px; margin: 5px; }"
        "QPushButton:hover { background: #005a9e; }"
        "QPushButton:disabled { background: #666; color: #999; }"
    );
    openBrowserBtn->setEnabled(false);
    
    QPushButton *copyUrlBtn = new QPushButton("📋 Copy URL");
    copyUrlBtn->setStyleSheet(
        "QPushButton { background: #4CAF50; color: white; border: none; padding: 10px; border-radius: 5px; margin: 5px; }"
        "QPushButton:hover { background: #45a049; }"
        "QPushButton:disabled { background: #666; color: #999; }"
    );
    copyUrlBtn->setEnabled(false);
    
    clearBtn = new QPushButton("🗑️ Clear Results");
    clearBtn->setStyleSheet(
        "QPushButton { background: #f44336; color: white; border: none; padding: 10px; border-radius: 5px; margin: 5px; }"
        "QPushButton:hover { background: #d32f2f; }"
    );
    
    detailsContainerLayout->addWidget(detailsLabel);
    detailsContainerLayout->addWidget(openBrowserBtn);
    detailsContainerLayout->addWidget(copyUrlBtn);
    detailsContainerLayout->addWidget(clearBtn);
    detailsContainerLayout->addStretch();
    
    detailsArea->setWidget(detailsContainer);
    detailsLayout->addWidget(detailsArea);
    
    mainLayout->addWidget(detailsGroup);
    
    // Status label
    statusLabel = new QLabel("Ready");
    statusLabel->setStyleSheet("color: #4CAF50; padding: 5px; font-size: 12px;");
    mainLayout->addWidget(statusLabel);
    
    // Connect signals
    connect(searchBtn, &QPushButton::clicked, this, &ImagesWidget::searchImages);
    connect(collectionsBtn, &QPushButton::clicked, this, &ImagesWidget::browseCollections);
    connect(clearBtn, &QPushButton::clicked, this, &ImagesWidget::clearResults);
    connect(loadMoreBtn, &QPushButton::clicked, this, &ImagesWidget::loadMoreImages);
    connect(loadMoreCollectionsBtn, &QPushButton::clicked, this, &ImagesWidget::loadMoreCollections);
    connect(imageList, &QListWidget::itemDoubleClicked, this, &ImagesWidget::imageDoubleClicked);
    connect(collectionsList, &QListWidget::itemDoubleClicked, this, &ImagesWidget::collectionDoubleClicked);
    connect(collectionPhotosList, &QListWidget::itemDoubleClicked, this, &ImagesWidget::imageDoubleClicked);
    connect(openBrowserBtn, &QPushButton::clicked, this, &ImagesWidget::openImageInBrowser);
    connect(copyUrlBtn, &QPushButton::clicked, [this]() {
        if (!selectedImageUrl.isEmpty()) {
            QApplication::clipboard()->setText(selectedImageUrl);
            QMessageBox::information(this, "Copied", "URL copied to clipboard!");
        }
    });
    connect(tabWidget, &QTabWidget::currentChanged, [this](int index) {
        if (index == 0) showSearchTab();
        else if (index == 1) showCollectionsTab();
    });
    
    // Context menus
    imageList->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(imageList, &QListWidget::customContextMenuRequested, [this, openBrowserBtn, copyUrlBtn](const QPoint &pos) {
        QListWidgetItem *item = imageList->itemAt(pos);
        if (item) {
            QMenu menu;
            menu.addAction("👁️ View Details", [this, item]() { imageDoubleClicked(item); });
            menu.addAction("🌐 Open in Browser", openBrowserBtn, &QPushButton::click);
            menu.addAction("📋 Copy URL", copyUrlBtn, &QPushButton::click);
            menu.exec(imageList->viewport()->mapToGlobal(pos));
        }
    });
}

QString ImagesWidget::getApiKey()
{
    QString key = apiKeyEdit->text().trimmed();
    if (key.isEmpty()) {
        QSettings settings;
        key = settings.value("unsplashApiKey", "").toString();
    }
    return key;
}

void ImagesWidget::searchImages()
{
    QString key = getApiKey();
    if (key.isEmpty()) {
        showError("Please enter your Unsplash API key first.\n\nGet one from: unsplash.com/developers");
        return;
    }
    
    QString query = searchEdit->text().trimmed();
    if (query.isEmpty()) {
        showError("Please enter search terms");
        return;
    }
    
    currentQuery = query;
    currentPage = 1;
    imageList->clear();
    showMessage("Searching for images...");
    isBrowsingCollection = false;
    
    // Build API URL
    QString encodedQuery = QUrl::toPercentEncoding(query);
    QString urlStr = QString("https://api.unsplash.com/search/photos?query=%1&page=%2&per_page=20")
                     .arg(encodedQuery).arg(currentPage);
    
    // Add filters
    QString orientation = orientationCombo->currentText().toLower();
    if (orientation != "any") {
        urlStr += "&orientation=" + orientation;
    }
    
    QString color = colorCombo->currentText().toLower().replace(" & ", "_").replace(" ", "_");
    if (color != "any") {
        urlStr += "&color=" + color;
    }
    
    QString sort = sortCombo->currentText().toLower();
    if (sort != "relevant") {
        urlStr += "&order_by=" + sort;
    }
    
    QUrl url(urlStr);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", QString("Client-ID %1").arg(key).toUtf8());
    request.setRawHeader("Accept-Version", "v1");
    
    networkManager->get(request);
}

void ImagesWidget::browseCollections()
{
    QString key = getApiKey();
    if (key.isEmpty()) {
        showError("Please enter your Unsplash API key first.\n\nGet one from: unsplash.com/developers");
        return;
    }
    
    currentCollectionsPage = 1;
    collectionsList->clear();
    collectionPhotosList->clear();
    collectionPhotosList->setVisible(false);
    showMessage("Loading collections...");
    
    QString urlStr = QString("https://api.unsplash.com/collections?page=%1&per_page=20")
                     .arg(currentCollectionsPage);
    
    // Add sorting
    QString sort = collectionSortCombo->currentText().toLower();
    urlStr += "&order_by=" + sort;
    
    QUrl url(urlStr);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", QString("Client-ID %1").arg(key).toUtf8());
    request.setRawHeader("Accept-Version", "v1");
    
    networkManager->get(request);
}

void ImagesWidget::loadMoreImages()
{
    QString key = getApiKey();
    if (key.isEmpty()) return;
    
    currentPage++;
    showMessage(QString("Loading page %1...").arg(currentPage));
    
    QString encodedQuery = QUrl::toPercentEncoding(currentQuery);
    QString urlStr = QString("https://api.unsplash.com/search/photos?query=%1&page=%2&per_page=20")
                     .arg(encodedQuery).arg(currentPage);
    
    QUrl url(urlStr);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", QString("Client-ID %1").arg(key).toUtf8());
    request.setRawHeader("Accept-Version", "v1");
    
    networkManager->get(request);
}

void ImagesWidget::loadMoreCollections()
{
    QString key = getApiKey();
    if (key.isEmpty()) return;
    
    currentCollectionsPage++;
    showMessage(QString("Loading collections page %1...").arg(currentCollectionsPage));
    
    QString urlStr = QString("https://api.unsplash.com/collections?page=%1&per_page=20")
                     .arg(currentCollectionsPage);
    
    QString sort = collectionSortCombo->currentText().toLower();
    urlStr += "&order_by=" + sort;
    
    QUrl url(urlStr);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", QString("Client-ID %1").arg(key).toUtf8());
    request.setRawHeader("Accept-Version", "v1");
    
    networkManager->get(request);
}

void ImagesWidget::onNetworkReply(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        showError("Network error: " + reply->errorString());
        reply->deleteLater();
        return;
    }
    
    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    
    if (doc.isNull()) {
        showError("Invalid response from server");
        reply->deleteLater();
        return;
    }
    
    QString url = reply->url().toString();
    
    if (url.contains("/search/photos")) {
        // Search results
        QJsonObject obj = doc.object();
        QJsonArray images = obj["results"].toArray();
        int total = obj["total"].toInt();
        int totalPages = obj["total_pages"].toInt();
        
        displayImages(images);
        
        showMessage(QString("Found %1 images (Page %2/%3)")
                    .arg(total).arg(currentPage).arg(totalPages));
        
        loadMoreBtn->setVisible(currentPage < totalPages);
        
    } else if (url.contains("/collections?") && !url.contains("/photos")) {
        // Collections list
        QJsonArray collections = doc.array();
        
        if (collections.isEmpty() && currentCollectionsPage == 1) {
            showMessage("No collections found", true);
        } else {
            displayCollections(collections);
            
            int count = collectionsList->count();
            showMessage(QString("Loaded %1 collections").arg(count));
            loadMoreCollectionsBtn->setVisible(collections.size() == 20); // If we got 20, there might be more
        }
        
    } else if (url.contains("/collections/") && url.contains("/photos")) {
        // Collection photos
        QJsonArray photos = doc.array();
        displayCollectionPhotos(photos);
        
        showMessage(QString("Loaded %1 photos from collection").arg(photos.size()));
        
    } else if (url.contains("/photos/")) {
        // Single photo details
        QJsonObject photo = doc.object();
        QString imageUrl = photo["urls"].toObject()["full"].toString();
        QString title = photo["description"].toString();
        if (title.isEmpty()) title = photo["alt_description"].toString();
        QString author = photo["user"].toObject()["name"].toString();
        int likes = photo["likes"].toInt();
        int downloads = photo["downloads"].toInt();
        int views = photo["views"].toInt();
        QString description = photo["description"].toString();
        
        showImageDetails(imageUrl, title, description, author, likes, downloads, views);
    }
    
    reply->deleteLater();
}

void ImagesWidget::displayImages(const QJsonArray &images)
{
    for (const QJsonValue &imageValue : images) {
        QJsonObject image = imageValue.toObject();
        
        QJsonObject urls = image["urls"].toObject();
        QString imageUrl = urls["small"].toString();
        QString fullImageUrl = urls["full"].toString();
        
        QString title = image["description"].toString();
        if (title.isEmpty()) title = image["alt_description"].toString();
        if (title.isEmpty()) title = "Untitled";
        
        QJsonObject user = image["user"].toObject();
        QString author = user["name"].toString();
        if (author.isEmpty()) author = user["username"].toString();
        
        int likes = image["likes"].toInt();
        int width = image["width"].toInt();
        int height = image["height"].toInt();
        
        // Download thumbnail
        QNetworkRequest request(imageUrl);
        request.setAttribute(QNetworkRequest::User, 
                           QVariant::fromValue(QStringList() << fullImageUrl << title << author 
                                           << QString::number(likes) << QString::number(width) 
                                           << QString::number(height)));
        imageDownloadManager->get(request);
    }
}

void ImagesWidget::displayCollections(const QJsonArray &collections)
{
    for (const QJsonValue &collectionValue : collections) {
        QJsonObject collection = collectionValue.toObject();
        addCollectionToList(collection);
    }
}

void ImagesWidget::displayCollectionPhotos(const QJsonArray &photos)
{
    collectionPhotosList->clear();
    collectionPhotosList->setVisible(true);
    
    for (const QJsonValue &photoValue : photos) {
        QJsonObject photo = photoValue.toObject();
        
        QJsonObject urls = photo["urls"].toObject();
        QString imageUrl = urls["small"].toString();
        QString fullImageUrl = urls["full"].toString();
        
        QString title = photo["description"].toString();
        if (title.isEmpty()) title = photo["alt_description"].toString();
        if (title.isEmpty()) title = "Untitled";
        
        QJsonObject user = photo["user"].toObject();
        QString author = user["name"].toString();
        
        int likes = photo["likes"].toInt();
        int width = photo["width"].toInt();
        int height = photo["height"].toInt();
        
        // Download thumbnail
        QNetworkRequest request(imageUrl);
        request.setAttribute(QNetworkRequest::User, 
                           QVariant::fromValue(QStringList() << fullImageUrl << title << author 
                                           << QString::number(likes) << QString::number(width) 
                                           << QString::number(height) << "collection"));
        imageDownloadManager->get(request);
    }
}

void ImagesWidget::addCollectionToList(const QJsonObject &collection)
{
    QString id = QString::number(collection["id"].toInt());
    QString title = collection["title"].toString();
    QString description = collection["description"].toString();
    int totalPhotos = collection["total_photos"].toInt();
    
    QString displayText = QString("📁 %1\n").arg(title);
    if (!description.isEmpty()) {
        displayText += QString("   %1\n").arg(description.left(50));
        if (description.length() > 50) displayText += "...";
    }
    displayText += QString("   📸 %1 photos").arg(totalPhotos);
    
    QListWidgetItem *item = new QListWidgetItem(displayText);
    item->setData(Qt::UserRole, QVariant::fromValue(collection));
    item->setData(Qt::UserRole + 1, id);
    item->setToolTip(title + "\n\n" + description);
    
    collectionsList->addItem(item);
}

void ImagesWidget::onImageDownloaded(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        reply->deleteLater();
        return;
    }
    
    QByteArray data = reply->readAll();
    QPixmap pixmap;
    if (!pixmap.loadFromData(data)) {
        reply->deleteLater();
        return;
    }
    
    QStringList metadata = reply->request().attribute(QNetworkRequest::User).toStringList();
    if (metadata.size() < 6) {
        reply->deleteLater();
        return;
    }
    
    QString fullImageUrl = metadata[0];
    QString title = metadata[1];
    QString author = metadata[2];
    int likes = metadata[3].toInt();
    int width = metadata[4].toInt();
    int height = metadata[5].toInt();
    bool isCollectionPhoto = metadata.size() > 6 && metadata[6] == "collection";
    
    QListWidgetItem *item = new QListWidgetItem();
    
    QPixmap scaledPixmap = pixmap.scaled(isCollectionPhoto ? QSize(150, 100) : QSize(200, 150), 
                                         Qt::KeepAspectRatio, Qt::SmoothTransformation);
    item->setIcon(QIcon(scaledPixmap));
    
    QString displayText = QString("%1\n👤 %2 | ❤️ %3")
                         .arg(title.left(isCollectionPhoto ? 20 : 30) + 
                              (title.length() > (isCollectionPhoto ? 20 : 30) ? "..." : ""))
                         .arg(author.left(15) + (author.length() > 15 ? "..." : ""))
                         .arg(likes);
    
    item->setText(displayText);
    item->setData(Qt::UserRole, fullImageUrl);
    item->setData(Qt::UserRole + 1, title);
    item->setData(Qt::UserRole + 2, author);
    item->setData(Qt::UserRole + 3, likes);
    item->setData(Qt::UserRole + 4, width);
    item->setData(Qt::UserRole + 5, height);
    
    if (isCollectionPhoto) {
        collectionPhotosList->addItem(item);
    } else {
        imageList->addItem(item);
    }
    
    reply->deleteLater();
}

void ImagesWidget::imageDoubleClicked(QListWidgetItem *item)
{
    if (!item) return;
    
    selectedImageUrl = item->data(Qt::UserRole).toString();
    QString title = item->data(Qt::UserRole + 1).toString();
    QString author = item->data(Qt::UserRole + 2).toString();
    int likes = item->data(Qt::UserRole + 3).toInt();
    int width = item->data(Qt::UserRole + 4).toInt();
    int height = item->data(Qt::UserRole + 5).toInt();
    
    // Show basic info first
    showImageDetails(selectedImageUrl, title, "", author, likes, 0, 0);
    
    // Fetch detailed photo info if we have API key
    QString key = getApiKey();
    if (!key.isEmpty()) {
        QString photoId = selectedImageUrl.split("/").last().split("?").first();
        if (!photoId.isEmpty()) {
            QString urlStr = QString("https://api.unsplash.com/photos/%1").arg(photoId);
            QUrl url(urlStr);
            QNetworkRequest request(url);
            request.setRawHeader("Authorization", QString("Client-ID %1").arg(key).toUtf8());
            request.setRawHeader("Accept-Version", "v1");
            networkManager->get(request);
        }
    }
}

void ImagesWidget::collectionDoubleClicked(QListWidgetItem *item)
{
    if (!item) return;
    
    QJsonObject collection = item->data(Qt::UserRole).toJsonValue().toObject();
    currentCollectionId = item->data(Qt::UserRole + 1).toString();
    
    showCollectionDetails(collection);
    
    // Load collection photos
    QString key = getApiKey();
    if (!key.isEmpty()) {
        QString urlStr = QString("https://api.unsplash.com/collections/%1/photos?per_page=30")
                         .arg(currentCollectionId);
        
        QUrl url(urlStr);
        QNetworkRequest request(url);
        request.setRawHeader("Authorization", QString("Client-ID %1").arg(key).toUtf8());
        request.setRawHeader("Accept-Version", "v1");
        
        showMessage("Loading collection photos...");
        networkManager->get(request);
    }
}

void ImagesWidget::showImageDetails(const QString &imageUrl, const QString &title,
                                   const QString &description, const QString &author,
                                   int likes, int downloads, int views)
{
    QString details = QString(
        "<div style='color: white; font-family: Arial;'>"
        "<h2 style='color: #FF9800; margin-bottom: 10px;'>%1</h2>"
        "<p><b>👤 Photographer:</b> %2</p>"
        "<p><b>❤️ Likes:</b> %3</p>"
    ).arg(title.toHtmlEscaped(),
          author.toHtmlEscaped(),
          QString::number(likes));
    
    if (downloads > 0) {
        details += QString("<p><b>💾 Downloads:</b> %1</p>").arg(downloads);
    }
    if (views > 0) {
        details += QString("<p><b>👁️ Views:</b> %1</p>").arg(views);
    }
    
    if (!description.isEmpty()) {
        details += QString("<p><b>📝 Description:</b><br>%1</p>").arg(description.toHtmlEscaped());
    }
    
    details += QString("<p><b>🔗 URL:</b><br>"
                      "<a href='%1' style='color: #4CAF50;'>%1</a></p>"
                      "</div>").arg(imageUrl.toHtmlEscaped());
    
    detailsLabel->setText(details);
}

void ImagesWidget::showCollectionDetails(const QJsonObject &collection)
{
    QString title = collection["title"].toString();
    QString description = collection["description"].toString();
    int totalPhotos = collection["total_photos"].toInt();
    QString publishedAt = collection["published_at"].toString();
    
    QString details = QString(
        "<div style='color: white; font-family: Arial;'>"
        "<h2 style='color: #2196F3; margin-bottom: 10px;'>%1</h2>"
        "<p><b>📸 Total Photos:</b> %2</p>"
    ).arg(title.toHtmlEscaped(),
          QString::number(totalPhotos));
    
    if (!publishedAt.isEmpty()) {
        details += QString("<p><b>📅 Published:</b> %1</p>").arg(publishedAt);
    }
    
    if (!description.isEmpty()) {
        details += QString("<p><b>📝 Description:</b><br>%1</p>").arg(description.toHtmlEscaped());
    }
    
    details += "</div>";
    
    detailsLabel->setText(details);
}

void ImagesWidget::clearResults()
{
    if (tabWidget->currentIndex() == 0) {
        // Search tab
        imageList->clear();
        searchEdit->clear();
        loadMoreBtn->setVisible(false);
        showMessage("Ready to search images");
    } else {
        // Collections tab
        collectionsList->clear();
        collectionPhotosList->clear();
        collectionPhotosList->setVisible(false);
        loadMoreCollectionsBtn->setVisible(false);
        showMessage("Ready to browse collections");
    }
    
    detailsLabel->setText("Select an image or collection to view details");
    selectedImageUrl.clear();
    currentCollectionId.clear();
}

void ImagesWidget::openImageInBrowser()
{
    if (!selectedImageUrl.isEmpty()) {
        QDesktopServices::openUrl(QUrl(selectedImageUrl));
    } else {
        QMessageBox::warning(this, "No Image", "Please select an image first");
    }
}

void ImagesWidget::showSearchTab()
{
    clearBtn->setText("🗑️ Clear Search Results");
}

void ImagesWidget::showCollectionsTab()
{
    clearBtn->setText("🗑️ Clear Collections");
}

void ImagesWidget::showMessage(const QString &message, bool isError)
{
    statusLabel->setText(message);
    statusLabel->setStyleSheet(isError ? "color: #f44336;" : "color: #4CAF50;");
}

void ImagesWidget::showError(const QString &error)
{
    showMessage("Error: " + error, true);
    QMessageBox::critical(this, "Error", error);
}