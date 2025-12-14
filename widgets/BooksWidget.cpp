#include "BooksWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QTextEdit>
#include <QComboBox>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QCheckBox>
#include <QProgressBar>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QClipboard>
#include <QApplication>
#include <QScrollArea>
#include <QGroupBox>
#include <QFrame>
#include <QRegularExpression>

BooksWidget::BooksWidget(QWidget *parent) : QWidget(parent), currentStartIndex(0)
{
    networkManager = new QNetworkAccessManager(this);
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &BooksWidget::onBooksReceived);
    
    setupUI();
}

void BooksWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    
    // Header
    QLabel *header = new QLabel("📚 Google Books Explorer");
    header->setStyleSheet("font-size: 20px; font-weight: bold; color: #4285F4; padding: 10px;");
    mainLayout->addWidget(header);
    
    // Search controls
    QWidget *controlsWidget = new QWidget();
    controlsWidget->setStyleSheet("background: #2d2d2d; border-radius: 8px; padding: 15px;");
    QVBoxLayout *controlsLayout = new QVBoxLayout(controlsWidget);
    
    // Search bar
    QHBoxLayout *searchLayout = new QHBoxLayout();
    searchInput = new QLineEdit();
    searchInput->setPlaceholderText("Search for books, authors, ISBN...");
    searchInput->setStyleSheet("padding: 10px; border-radius: 5px; background: white; color: black; font-size: 14px;");
    searchInput->setMinimumWidth(300);
    
    searchBtn = new QPushButton("🔍 Search");
    searchBtn->setStyleSheet(
        "QPushButton { background: #4285F4; color: white; border: none; padding: 10px 20px; border-radius: 5px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background: #3367D6; }"
    );
    
    clearBtn = new QPushButton("🗑️ Clear");
    clearBtn->setStyleSheet(
        "QPushButton { background: #757575; color: white; border: none; padding: 10px 20px; border-radius: 5px; font-weight: bold; }"
        "QPushButton:hover { background: #616161; }"
    );
    
    searchLayout->addWidget(searchInput);
    searchLayout->addWidget(searchBtn);
    searchLayout->addWidget(clearBtn);
    
    // Filters
    QGridLayout *filtersLayout = new QGridLayout();
    
    QLabel *categoryLabel = new QLabel("Category:");
    categoryLabel->setStyleSheet("color: white;");
    categoryCombo = new QComboBox();
    categoryCombo->addItems({"All", "Fiction", "Nonfiction", "Biography", "Science", 
                           "Technology", "History", "Art", "Business", "Health", 
                           "Travel", "Cookbooks", "Children"});
    categoryCombo->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    QLabel *sortLabel = new QLabel("Sort by:");
    sortLabel->setStyleSheet("color: white;");
    sortCombo = new QComboBox();
    sortCombo->addItems({"Relevance", "Newest", "Popularity"});
    sortCombo->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    QLabel *langLabel = new QLabel("Language:");
    langLabel->setStyleSheet("color: white;");
    langCombo = new QComboBox();
    langCombo->addItems({"All", "English", "Spanish", "French", "German", "Chinese", "Japanese"});
    langCombo->setStyleSheet("padding: 8px; border-radius: 5px; background: white; color: black;");
    
    ebookCheck = new QCheckBox("E-books only");
    ebookCheck->setStyleSheet("color: white;");
    
    filtersLayout->addWidget(categoryLabel, 0, 0);
    filtersLayout->addWidget(categoryCombo, 0, 1);
    filtersLayout->addWidget(sortLabel, 0, 2);
    filtersLayout->addWidget(sortCombo, 0, 3);
    filtersLayout->addWidget(langLabel, 1, 0);
    filtersLayout->addWidget(langCombo, 1, 1);
    filtersLayout->addWidget(ebookCheck, 1, 2, 1, 2);
    
    // Status label
    statusLabel = new QLabel("Enter search terms to find books");
    statusLabel->setStyleSheet("color: #4CAF50; padding: 5px;");
    
    controlsLayout->addLayout(searchLayout);
    controlsLayout->addLayout(filtersLayout);
    controlsLayout->addWidget(statusLabel);
    
    mainLayout->addWidget(controlsWidget);
    
    // Content area
    QHBoxLayout *contentLayout = new QHBoxLayout();
    
    // Left panel - Book list
    QWidget *leftPanel = new QWidget();
    leftPanel->setMinimumWidth(350);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    
    QLabel *listLabel = new QLabel("📖 Search Results");
    listLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: white; padding: 5px;");
    
    booksList = new QListWidget();
    booksList->setStyleSheet(
        "QListWidget { border: none; background: #252526; color: white; }"
        "QListWidget::item { padding: 12px; border-bottom: 1px solid #444; }"
        "QListWidget::item:selected { background: #4285F4; border-radius: 5px; }"
        "QListWidget::item:hover { background: #2d2d2d; }"
    );
    
    loadMoreBtn = new QPushButton("⬇️ Load More Books");
    loadMoreBtn->setStyleSheet(
        "QPushButton { background: #9C27B0; color: white; border: none; padding: 10px; border-radius: 5px; margin-top: 5px; }"
        "QPushButton:hover { background: #7B1FA2; }"
        "QPushButton:disabled { background: #666; color: #999; }"
    );
    loadMoreBtn->setVisible(false);
    
    leftLayout->addWidget(listLabel);
    leftLayout->addWidget(booksList);
    leftLayout->addWidget(loadMoreBtn);
    
    // Right panel - Book details
    QWidget *rightPanel = new QWidget();
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);
    
    QLabel *detailsLabel = new QLabel("📋 Book Details");
    detailsLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: white; padding: 5px;");
    
    bookDetails = new QTextEdit();
    bookDetails->setReadOnly(true);
    bookDetails->setStyleSheet(
        "QTextEdit { background: #252526; color: white; border: none; padding: 15px; font-size: 14px; line-height: 1.5; }"
    );
    bookDetails->setHtml(
        "<div style='text-align: center; color: #aaa; padding: 20px;'>"
        "Select a book from the list to see details here.<br>"
        "You'll see information about the book, author, description, and more."
        "</div>"
    );
    
    // Action buttons
    QHBoxLayout *actionLayout = new QHBoxLayout();
    previewBtn = new QPushButton("👁️ Preview Book");
    previewBtn->setStyleSheet(
        "QPushButton { background: #FF9800; color: white; border: none; padding: 8px 15px; border-radius: 5px; }"
        "QPushButton:hover { background: #e68900; }"
        "QPushButton:disabled { background: #666; color: #999; }"
    );
    previewBtn->setEnabled(false);
    
    saveBtn = new QPushButton("💾 Save Info");
    saveBtn->setStyleSheet(
        "QPushButton { background: #4CAF50; color: white; border: none; padding: 8px 15px; border-radius: 5px; }"
        "QPushButton:hover { background: #45a049; }"
        "QPushButton:disabled { background: #666; color: #999; }"
    );
    saveBtn->setEnabled(false);
    
    QPushButton *copyBtn = new QPushButton("📋 Copy Info");
    copyBtn->setStyleSheet(
        "QPushButton { background: #2196F3; color: white; border: none; padding: 8px 15px; border-radius: 5px; }"
        "QPushButton:hover { background: #1976D2; }"
    );
    
    actionLayout->addWidget(previewBtn);
    actionLayout->addWidget(saveBtn);
    actionLayout->addWidget(copyBtn);
    actionLayout->addStretch();
    
    rightLayout->addWidget(detailsLabel);
    rightLayout->addWidget(bookDetails, 1);
    rightLayout->addLayout(actionLayout);
    
    contentLayout->addWidget(leftPanel);
    contentLayout->addWidget(rightPanel, 1);
    
    mainLayout->addLayout(contentLayout);
    
    // Progress bar
    progressBar = new QProgressBar();
    progressBar->setVisible(false);
    progressBar->setStyleSheet(
        "QProgressBar { border: 1px solid #444; border-radius: 3px; text-align: center; background: #252526; }"
        "QProgressBar::chunk { background: #4285F4; }"
    );
    mainLayout->addWidget(progressBar);
    
    // Connect signals
    connect(searchBtn, &QPushButton::clicked, this, &BooksWidget::searchBooks);
    connect(clearBtn, &QPushButton::clicked, this, &BooksWidget::clearResults);
    connect(loadMoreBtn, &QPushButton::clicked, this, &BooksWidget::loadMoreBooks);
    connect(booksList, &QListWidget::itemClicked, this, &BooksWidget::onBookSelected);
    connect(previewBtn, &QPushButton::clicked, this, &BooksWidget::openBookPreview);
    connect(saveBtn, &QPushButton::clicked, this, &BooksWidget::saveBookInfo);
    connect(searchInput, &QLineEdit::returnPressed, this, &BooksWidget::searchBooks);
    connect(copyBtn, &QPushButton::clicked, [this]() {
        QApplication::clipboard()->setText(bookDetails->toPlainText());
        QMessageBox::information(this, "Copied", "Book information copied to clipboard!");
    });
    
    // Connect filter changes
    connect(categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BooksWidget::updateSearchCriteria);
    connect(sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BooksWidget::updateSearchCriteria);
    connect(langCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BooksWidget::updateSearchCriteria);
    connect(ebookCheck, &QCheckBox::stateChanged,
            this, &BooksWidget::updateSearchCriteria);
}

void BooksWidget::searchBooks()
{
    QString query = searchInput->text().trimmed();
    if (query.isEmpty()) {
        showMessage("Please enter search terms", true);
        return;
    }
    
    currentQuery = query;
    currentStartIndex = 0;
    booksList->clear();
    bookDetails->clear();
    previewBtn->setEnabled(false);
    saveBtn->setEnabled(false);
    
    showMessage("Searching for books...");
    progressBar->setVisible(true);
    progressBar->setRange(0, 0); // Indeterminate progress
    
    // Build Google Books API URL
    QString urlStr = QString("https://www.googleapis.com/books/v1/volumes?q=%1&maxResults=20&startIndex=%2")
                     .arg(QUrl::toPercentEncoding(query))
                     .arg(currentStartIndex);
    
    // Add filters
    QString category = categoryCombo->currentText();
    if (category != "All") {
        urlStr += "&subject:" + QUrl::toPercentEncoding(category);
    }
    
    QString lang = langCombo->currentText();
    if (lang != "All") {
        urlStr += "&langRestrict=" + lang.toLower();
    }
    
    if (ebookCheck->isChecked()) {
        urlStr += "&filter=ebooks";
    }
    
    // Add sorting
    QString sort = sortCombo->currentText().toLower();
    if (sort != "relevance") {
        urlStr += "&orderBy=" + sort;
    }
    
    // Add API key (optional but recommended)
    // urlStr += "&key=YOUR_API_KEY_HERE";
    
    QUrl url(urlStr);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    
    networkManager->get(request);
}

void BooksWidget::loadMoreBooks()
{
    currentStartIndex += 20;
    showMessage(QString("Loading more books (starting from %1)...").arg(currentStartIndex));
    
    QString urlStr = QString("https://www.googleapis.com/books/v1/volumes?q=%1&maxResults=20&startIndex=%2")
                     .arg(QUrl::toPercentEncoding(currentQuery))
                     .arg(currentStartIndex);
    
    QUrl url(urlStr);
    QNetworkRequest request(url);
    
    networkManager->get(request);
}

void BooksWidget::onBooksReceived(QNetworkReply *reply)
{
    progressBar->setVisible(false);
    
    if (reply->error() != QNetworkReply::NoError) {
        showError("Network error: " + reply->errorString());
        reply->deleteLater();
        return;
    }
    
    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    
    if (doc.isNull() || !doc.isObject()) {
        showError("Failed to parse response from Google Books API");
        reply->deleteLater();
        return;
    }
    
    QJsonObject root = doc.object();
    int totalItems = root["totalItems"].toInt();
    QJsonArray items = root["items"].toArray();
    
    if (items.isEmpty()) {
        showMessage("No books found for your search", true);
        reply->deleteLater();
        return;
    }
    
    // Parse and display books
    for (int i = 0; i < items.size(); ++i) {
        QJsonObject book = items[i].toObject();
        addBookToList(book, currentStartIndex + i + 1);
    }
    
    showMessage(QString("Found %1 books. Showing %2 results")
                .arg(totalItems).arg(booksList->count()));
    
    // Show/Hide load more button
    loadMoreBtn->setVisible(booksList->count() < totalItems);
    
    reply->deleteLater();
}

void BooksWidget::addBookToList(const QJsonObject &book, int index)
{
    QJsonObject volumeInfo = book["volumeInfo"].toObject();
    QString title = volumeInfo["title"].toString();
    QStringList authors;
    QJsonArray authorsArray = volumeInfo["authors"].toArray();
    for (const QJsonValue &author : authorsArray) {
        authors.append(author.toString());
    }
    QString authorStr = authors.join(", ");
    QString publishedDate = volumeInfo["publishedDate"].toString().left(4); // Just year
    
    // Create display text
    QString displayText = QString("%1. %2").arg(index);
    if (!title.isEmpty()) {
        displayText += QString(" 📖 %1").arg(title.left(40));
        if (title.length() > 40) displayText += "...";
    }
    if (!authorStr.isEmpty()) {
        displayText += QString("\n   👤 %1").arg(authorStr.left(30));
        if (authorStr.length() > 30) displayText += "...";
    }
    if (!publishedDate.isEmpty()) {
        displayText += QString(" | 📅 %1").arg(publishedDate);
    }
    
    // Add to list
    QListWidgetItem *item = new QListWidgetItem(displayText);
    item->setData(Qt::UserRole, QVariant::fromValue(book));
    item->setData(Qt::UserRole + 1, book["id"].toString());
    
    // Check if preview is available
    QJsonObject accessInfo = book["accessInfo"].toObject();
    if (accessInfo["viewability"].toString() == "ALL_PAGES" ||
        accessInfo["viewability"].toString() == "PARTIAL") {
        item->setData(Qt::UserRole + 2, true);
        item->setForeground(QColor("#4CAF50")); // Green for preview available
    }
    
    booksList->addItem(item);
}

void BooksWidget::onBookSelected()
{
    QListWidgetItem *item = booksList->currentItem();
    if (!item) return;
    
    QJsonObject book = item->data(Qt::UserRole).toJsonValue().toObject();
    currentBookId = item->data(Qt::UserRole + 1).toString();
    
    // Check if preview is available
    bool hasPreview = item->data(Qt::UserRole + 2).toBool();
    previewBtn->setEnabled(hasPreview);
    
    // Get preview link
    QJsonObject volumeInfo = book["volumeInfo"].toObject();
    QJsonObject accessInfo = book["accessInfo"].toObject();
    currentPreviewLink = accessInfo["webReaderLink"].toString();
    if (currentPreviewLink.isEmpty()) {
        currentPreviewLink = volumeInfo["previewLink"].toString();
    }
    
    // Display book details
    displayBookDetails(book);
    
    // Enable save button
    saveBtn->setEnabled(true);
}

void BooksWidget::displayBookDetails(const QJsonObject &book)
{
    QJsonObject volumeInfo = book["volumeInfo"].toObject();
    
    QString title = volumeInfo["title"].toString();
    QString subtitle = volumeInfo["subtitle"].toString();
    
    // Authors
    QStringList authors;
    QJsonArray authorsArray = volumeInfo["authors"].toArray();
    for (const QJsonValue &author : authorsArray) {
        authors.append(author.toString());
    }
    QString authorStr = authors.join(", ");
    
    // Categories
    QStringList categories;
    QJsonArray categoriesArray = volumeInfo["categories"].toArray();
    for (const QJsonValue &category : categoriesArray) {
        categories.append(category.toString());
    }
    QString categoryStr = categories.join(", ");
    
    // Description
    QString description = volumeInfo["description"].toString();
    QString formattedDescription = formatDescription(description);
    
    // Other details
    QString publisher = volumeInfo["publisher"].toString();
    QString publishedDate = volumeInfo["publishedDate"].toString();
    int pageCount = volumeInfo["pageCount"].toInt();
    QString language = volumeInfo["language"].toString().toUpper();
    
    // ISBN
    QString isbn10, isbn13;
    QJsonArray industryIdentifiers = volumeInfo["industryIdentifiers"].toArray();
    for (const QJsonValue &identifier : industryIdentifiers) {
        QJsonObject idObj = identifier.toObject();
        QString type = idObj["type"].toString();
        QString identifierStr = idObj["identifier"].toString();
        
        if (type == "ISBN_10") isbn10 = identifierStr;
        else if (type == "ISBN_13") isbn13 = identifierStr;
    }
    
    // Rating
    double averageRating = volumeInfo["averageRating"].toDouble();
    int ratingsCount = volumeInfo["ratingsCount"].toInt();
    
    // Preview availability
    QJsonObject accessInfo = book["accessInfo"].toObject();
    QString viewability = accessInfo["viewability"].toString();
    bool isEbook = accessInfo["isEbook"].toBool();
    
    // Create HTML display
    QString html = QString(
        "<div style='font-family: Arial, sans-serif;'>"
        "<h1 style='color: #4285F4; margin-bottom: 5px;'>%1</h1>"
    ).arg(title.toHtmlEscaped());
    
    if (!subtitle.isEmpty()) {
        html += QString("<h3 style='color: #666; margin-top: 0; margin-bottom: 15px;'>%1</h3>")
                .arg(subtitle.toHtmlEscaped());
    }
    
    if (!authorStr.isEmpty()) {
        html += QString("<p><b style='color: #333;'>👤 Authors:</b> %1</p>")
                .arg(authorStr.toHtmlEscaped());
    }
    
    if (!publisher.isEmpty()) {
        html += QString("<p><b style='color: #333;'>🏢 Publisher:</b> %1</p>")
                .arg(publisher.toHtmlEscaped());
    }
    
    if (!publishedDate.isEmpty()) {
        html += QString("<p><b style='color: #333;'>📅 Published:</b> %1</p>")
                .arg(publishedDate.toHtmlEscaped());
    }
    
    if (pageCount > 0) {
        html += QString("<p><b style='color: #333;'>📄 Pages:</b> %1</p>")
                .arg(pageCount);
    }
    
    if (!language.isEmpty()) {
        html += QString("<p><b style='color: #333;'>🌐 Language:</b> %1</p>")
                .arg(language);
    }
    
    if (!isbn10.isEmpty() || !isbn13.isEmpty()) {
        html += QString("<p><b style='color: #333;'>🔢 ISBN:</b> %1%2</p>")
                .arg(isbn10.isEmpty() ? "" : isbn10 + " (10)")
                .arg(isbn13.isEmpty() ? "" : (isbn10.isEmpty() ? "" : ", ") + isbn13 + " (13)");
    }
    
    if (!categoryStr.isEmpty()) {
        html += QString("<p><b style='color: #333;'>📚 Categories:</b> %1</p>")
                .arg(categoryStr.toHtmlEscaped());
    }
    
    if (averageRating > 0) {
        html += QString("<p><b style='color: #333;'>⭐ Rating:</b> %1/5 (%2 ratings)</p>")
                .arg(averageRating, 0, 'f', 1).arg(ratingsCount);
    }
    
    // Preview info
    html += QString("<p><b style='color: #333;'>🔍 Preview:</b> %1 | 📖 E-book: %2</p>")
            .arg(viewability).arg(isEbook ? "Yes" : "No");
    
    if (!formattedDescription.isEmpty()) {
        html += QString(
            "<div style='margin-top: 20px; padding: 15px; background: #f5f5f5; border-radius: 5px;'>"
            "<h3 style='color: #333; margin-top: 0;'>📝 Description</h3>"
            "<p style='color: #444; line-height: 1.6;'>%1</p>"
            "</div>"
        ).arg(formattedDescription.toHtmlEscaped());
    }
    
    html += "</div>";
    
    bookDetails->setHtml(html);
}

QString BooksWidget::formatDescription(const QString &description)
{
    if (description.isEmpty()) {
        return "<i>No description available</i>";
    }
    
    // Clean up HTML tags if present
    QString cleanDesc = description;
    cleanDesc.replace(QRegularExpression("<[^>]*>"), "");
    cleanDesc.replace("&quot;", "\"");
    cleanDesc.replace("&amp;", "&");
    cleanDesc.replace("&lt;", "<");
    cleanDesc.replace("&gt;", ">");
    
    // Limit length
    const int maxLength = 1500;
    if (cleanDesc.length() > maxLength) {
        cleanDesc = cleanDesc.left(maxLength) + "... [truncated]";
    }
    
    return cleanDesc;
}

void BooksWidget::openBookPreview()
{
    if (currentPreviewLink.isEmpty()) {
        QMessageBox::information(this, "No Preview", 
                               "Preview is not available for this book.");
        return;
    }
    
    QDesktopServices::openUrl(QUrl(currentPreviewLink));
}

void BooksWidget::saveBookInfo()
{
    if (booksList->currentItem() == nullptr) {
        QMessageBox::warning(this, "No Selection", 
                           "Please select a book first.");
        return;
    }
    
    QString fileName = QFileDialog::getSaveFileName(this, "Save Book Information",
                                                   QString("book_%1.txt").arg(currentBookId),
                                                   "Text Files (*.txt);;HTML Files (*.html)");
    if (fileName.isEmpty()) return;
    
    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        
        if (fileName.endsWith(".html", Qt::CaseInsensitive)) {
            stream << bookDetails->toHtml();
        } else {
            stream << bookDetails->toPlainText();
        }
        
        file.close();
        QMessageBox::information(this, "Saved", "Book information saved successfully!");
    } else {
        QMessageBox::critical(this, "Error", 
                            "Could not save file: " + file.errorString());
    }
}

void BooksWidget::clearResults()
{
    searchInput->clear();
    booksList->clear();
    bookDetails->clear();
    previewBtn->setEnabled(false);
    saveBtn->setEnabled(false);
    loadMoreBtn->setVisible(false);
    showMessage("Ready to search books");
    currentBookId.clear();
    currentPreviewLink.clear();
    currentQuery.clear();
    currentStartIndex = 0;
}

void BooksWidget::updateSearchCriteria()
{
    // You could add auto-search or other behavior here
    // For now, just update status
    QString filters;
    if (categoryCombo->currentText() != "All") {
        filters += "Category: " + categoryCombo->currentText() + " ";
    }
    if (langCombo->currentText() != "All") {
        filters += "Language: " + langCombo->currentText() + " ";
    }
    if (ebookCheck->isChecked()) {
        filters += "E-books only ";
    }
    
    if (!filters.isEmpty()) {
        statusLabel->setText("Filters: " + filters);
    }
}

void BooksWidget::showMessage(const QString &message, bool isError)
{
    statusLabel->setText(message);
    statusLabel->setStyleSheet(isError ? "color: #f44336;" : "color: #4CAF50;");
}

void BooksWidget::showError(const QString &error)
{
    showMessage("Error: " + error, true);
    QMessageBox::critical(this, "Error", error);
}