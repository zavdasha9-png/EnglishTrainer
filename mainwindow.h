#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include <QString>

class QStackedWidget;
class QTabWidget;
class QLineEdit;
class QTextEdit;
class QPushButton;
class QTableWidget;
class QLabel;
class QListWidget;
class QTextToSpeech;

struct WordItem
{
    QString english;
    QString russian;
    QString hint;
    QString example;
};

struct Deck
{
    QString name;
    QVector<WordItem> words;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    QVector<Deck> m_decks;
    int m_currentDeckIndex;

    QStackedWidget *m_pages;
    QWidget *m_deckWorkspace;
    QTabWidget *m_tabs;

    QListWidget *m_deckList;
    QLineEdit *m_deckNameInput;

    QLabel *m_deckTitle;
    QTableWidget *m_dictionaryTable;

    QLineEdit *m_englishInput;
    QLineEdit *m_russianInput;
    QLineEdit *m_hintInput;
    QLineEdit *m_exampleInput;

    QLabel *m_cardWordLabel;
    QLabel *m_cardTranslationLabel;
    QPushButton *m_flipButton;
    QPushButton *m_nextCardButton;
    QPushButton *m_cardSpeakButton;

    QLabel *m_spellingQuestionLabel;
    QLineEdit *m_spellingInput;
    QLabel *m_spellingResultLabel;
    QPushButton *m_spellingSpeakButton;

    QLabel *m_sentenceQuestionLabel;
    QTextEdit *m_sentenceInput;
    QLabel *m_sentenceResultLabel;
    QPushButton *m_sentenceSpeakButton;

    QTextToSpeech *m_speech;

    int m_currentCardIndex;
    int m_spellingWordIndex;
    int m_sentenceWordIndex;
    bool m_cardFlipped;

    QString dataFilePath();
    QString oldDataFilePath();

    void setupUi();
    void setupStyle();
    void setupSpeech();

    QWidget *createDecksPage();
    QWidget *createDictionaryTab();
    QWidget *createCardsTab();
    QWidget *createSpellingTab();
    QWidget *createSentencesTab();
    QWidget *createAboutTab();

    void loadData();
    void saveData();

    QVector<WordItem> &currentWords();

    void updateDeckList();
    void updateDeckPage();

    void createDeck();
    void openDeck(int index);
    void closeDeck();
    void renameDeck();
    void deleteDeck();
    void addWord();

    void startCardSession();
    void showCurrentCard();
    void flipCard();
    void nextCard();
    void speakCurrentCard();

    void pickRandomSpellingWord();
    void checkSpelling();
    void speakSpellingWord();

    void pickRandomSentencePrompt();
    void checkSentence();
    void speakSentenceWord();

    void speakWord();
    void speakText(const QString &text);
};

#endif