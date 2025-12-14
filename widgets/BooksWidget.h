#ifndef BOOKSWIDGET_H
#define BOOKSWIDGET_H

#include <QWidget>
#include <QNetworkAccessManager>
#include <QJsonObject>

QT_BEGIN_NAMESPACE
class QLineEdit;
class QTextEdit;
class QPushButton;
class QListWidget;
class QComboBox;
class QLabel;
class QTableWidget;
class QCheckBox;
class QProgressBar;
QT_END_NAMESPACE

class BooksWidget : public QWidget
{
    Q_OBJECT

public:
    explicit BooksWidget(QWidget *parent = nullptr);

private slots:
    void searchBooks();
    void loadMoreBooks();
    void onBooksReceived(QNetworkReply *reply);
    void onBookSelected();
    void openBookPreview();
    void saveBookInfo();
    void clearResults();
    void updateSearchCriteria();
    
private:
    void setupUI();
    void parseBookData(const QJsonObject &book);
    void displayBookDetails(const QJsonObject &book);
    void addBookToList(const QJsonObject &book, int index);
    void showError(const QString &error);
    void showMessage(const QString &message, bool isError = false);
    QString formatDescription(const QString &description);
    
    QNetworkAccessManager *networkManager;
    
    // UI Elements
    QLineEdit *searchInput;
    QComboBox *categoryCombo;
    QComboBox *sortCombo;
    QComboBox *langCombo;
    QCheckBox *ebookCheck;
    QPushButton *searchBtn;
    QPushButton *clearBtn;
    QPushButton *loadMoreBtn;
    QPushButton *previewBtn;
    QPushButton *saveBtn;
    QListWidget *booksList;
    QTextEdit *bookDetails;
    QLabel *statusLabel;
    QProgressBar *progressBar;
    QTableWidget *booksTable;
    
    // Data
    int currentStartIndex;
    QString currentQuery;
    QString currentBookId;
    QString currentPreviewLink;
};

#endif // BOOKSWIDGET_H