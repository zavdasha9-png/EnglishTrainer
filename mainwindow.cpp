#include "mainwindow.h"

#include <QApplication>
#include <QStackedWidget>
#include <QTabWidget>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QLabel>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRandomGenerator>
#include <QTextToSpeech>
#include <QVoice>
#include <QLocale>
#include <QAbstractItemView>
#include <QFont>
#include <QtGlobal>
#include <QScrollArea>

// ==================== CONSTRUCTOR ====================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    m_currentDeckIndex(-1),
    m_pages(nullptr),
    m_deckWorkspace(nullptr),
    m_tabs(nullptr),
    m_deckList(nullptr),
    m_deckNameInput(nullptr),
    m_deckTitle(nullptr),
    m_dictionaryTable(nullptr),
    m_englishInput(nullptr),
    m_russianInput(nullptr),
    m_hintInput(nullptr),
    m_exampleInput(nullptr),
    m_cardWordLabel(nullptr),
    m_cardTranslationLabel(nullptr),
    m_flipButton(nullptr),
    m_nextCardButton(nullptr),
    m_cardSpeakButton(nullptr),
    m_spellingQuestionLabel(nullptr),
    m_spellingInput(nullptr),
    m_spellingResultLabel(nullptr),
    m_spellingSpeakButton(nullptr),
    m_sentenceQuestionLabel(nullptr),
    m_sentenceInput(nullptr),
    m_sentenceResultLabel(nullptr),
    m_sentenceSpeakButton(nullptr),
    m_speech(nullptr),
    m_currentCardIndex(0),
    m_spellingWordIndex(-1),
    m_sentenceWordIndex(-1),
    m_cardFlipped(false)
{
    setWindowTitle("English Trainer");

    // Обычный оконный режим Windows
    setWindowFlags(Qt::Window);

    // Начальный размер окна
    resize(1050, 720);

    // Минимальный размер окна
    setMinimumSize(800, 600);

    // Не запускать приложение на весь экран
    showNormal();

    setupSpeech();
    loadData();
    setupUi();
    setupStyle();
    updateDeckList();

    if (m_pages)
        m_pages->setCurrentIndex(0);
}

// ==================== DESTRUCTOR ====================

MainWindow::~MainWindow()
{
    saveData();
}

// ==================== FILE PATHS ====================

QString MainWindow::dataFilePath()
{
    const QString folder =
        QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation);

    QDir().mkpath(folder);

    return folder + "/decks.json";
}

QString MainWindow::oldDataFilePath()
{
    const QString folder =
        QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation);

    return folder + "/words.json";
}

// ==================== TEXT TO SPEECH ====================

void MainWindow::setupSpeech()
{
    if (!m_speech)
        m_speech = new QTextToSpeech(this);

    if (!m_speech)
        return;

    m_speech->setLocale(
        QLocale(QLocale::English, QLocale::UnitedStates));

    const QList<QVoice> voices = m_speech->availableVoices();

    for (const QVoice &voice : qAsConst(voices))
    {
        if (voice.locale().language() == QLocale::English &&
            voice.locale().territory() == QLocale::UnitedStates)
        {
            m_speech->setVoice(voice);
            break;
        }
    }
}

void MainWindow::speakText(const QString &text)
{
    if (!m_speech || text.trimmed().isEmpty())
        return;

    m_speech->stop();
    m_speech->say(text);
}

void MainWindow::speakWord()
{
    if (!m_dictionaryTable)
        return;

    const int row = m_dictionaryTable->currentRow();

    const QVector<WordItem> &words = currentWords();

    if (row < 0 || row >= words.size())
        return;

    speakText(words[row].english);
}

// ==================== CURRENT DECK ====================

QVector<WordItem> &MainWindow::currentWords()
{
    static QVector<WordItem> emptyWords;

    if (m_currentDeckIndex < 0 ||
        m_currentDeckIndex >= m_decks.size())
    {
        return emptyWords;
    }

    return m_decks[m_currentDeckIndex].words;
}

// ==================== MAIN INTERFACE ====================

void MainWindow::setupUi()
{
    m_pages = new QStackedWidget(this);
    setCentralWidget(m_pages);

    QWidget *decksPage = createDecksPage();
    m_pages->addWidget(decksPage);

    m_deckWorkspace = new QWidget(this);

    QVBoxLayout *workspaceLayout =
        new QVBoxLayout(m_deckWorkspace);

    QHBoxLayout *topLayout = new QHBoxLayout();

    QPushButton *backButton =
        new QPushButton("← Back to Decks");

    m_deckTitle = new QLabel("Deck");

    QFont titleFont;
    titleFont.setPointSize(18);
    titleFont.setBold(true);

    m_deckTitle->setFont(titleFont);

    topLayout->addWidget(backButton);
    topLayout->addStretch();
    topLayout->addWidget(m_deckTitle);

    workspaceLayout->addLayout(topLayout);

    m_tabs = new QTabWidget(m_deckWorkspace);

    m_tabs->addTab(createDictionaryTab(), "Dictionary");
    m_tabs->addTab(createCardsTab(), "Flashcards");
    m_tabs->addTab(createSpellingTab(), "Spelling");
    m_tabs->addTab(createSentencesTab(), "Sentences");
    m_tabs->addTab(createAboutTab(), "About Us");

    workspaceLayout->addWidget(m_tabs);

    connect(backButton, &QPushButton::clicked,
            this, &MainWindow::closeDeck);

    m_pages->addWidget(m_deckWorkspace);
}

// ==================== DECKS PAGE ====================

QWidget *MainWindow::createDecksPage()
{
    QWidget *page = new QWidget(this);

    QVBoxLayout *mainLayout = new QVBoxLayout(page);
    mainLayout->setContentsMargins(35, 30, 35, 30);
    mainLayout->setSpacing(18);

    QLabel *title = new QLabel("English Trainer");

    QFont titleFont;
    titleFont.setPointSize(25);
    titleFont.setBold(true);

    title->setFont(titleFont);

    QLabel *subtitle = new QLabel(
        "Create decks and learn new words");

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);

    QHBoxLayout *createLayout = new QHBoxLayout();

    m_deckNameInput = new QLineEdit();
    m_deckNameInput->setPlaceholderText(
        "Enter a new deck name...");

    QPushButton *createButton =
        new QPushButton("+ Create Deck");

    createLayout->addWidget(m_deckNameInput);
    createLayout->addWidget(createButton);

    mainLayout->addLayout(createLayout);

    QLabel *decksLabel = new QLabel("My Decks");

    QFont sectionFont;
    sectionFont.setPointSize(15);
    sectionFont.setBold(true);

    decksLabel->setFont(sectionFont);

    mainLayout->addWidget(decksLabel);

    m_deckList = new QListWidget();
    m_deckList->setMinimumHeight(300);
    m_deckList->setSelectionMode(
        QAbstractItemView::SingleSelection);

    mainLayout->addWidget(m_deckList);

    QHBoxLayout *buttonsLayout = new QHBoxLayout();

    QPushButton *openButton =
        new QPushButton("Open Deck");

    QPushButton *renameButton =
        new QPushButton("Rename");

    QPushButton *deleteButton =
        new QPushButton("Delete");

    buttonsLayout->addWidget(openButton);
    buttonsLayout->addWidget(renameButton);
    buttonsLayout->addWidget(deleteButton);

    mainLayout->addLayout(buttonsLayout);
    mainLayout->addStretch();

    connect(createButton, &QPushButton::clicked,
            this, &MainWindow::createDeck);

    connect(m_deckNameInput, &QLineEdit::returnPressed,
            this, &MainWindow::createDeck);

    connect(openButton, &QPushButton::clicked, this, [this]()
            {
                if (!m_deckList)
                    return;

                const int row = m_deckList->currentRow();

                if (row >= 0)
                    openDeck(row);
            });

    connect(m_deckList, &QListWidget::itemDoubleClicked,
            this, [this](QListWidgetItem *item)
            {
                Q_UNUSED(item);

                if (!m_deckList)
                    return;

                const int row = m_deckList->currentRow();

                if (row >= 0)
                    openDeck(row);
            });

    connect(renameButton, &QPushButton::clicked,
            this, &MainWindow::renameDeck);

    connect(deleteButton, &QPushButton::clicked,
            this, &MainWindow::deleteDeck);

    return page;
}

// ==================== CREATE DECK ====================

void MainWindow::createDeck()
{
    if (!m_deckNameInput)
        return;

    const QString name =
        m_deckNameInput->text().trimmed();

    if (name.isEmpty())
    {
        QMessageBox::warning(
            this, "Error",
            "Enter a deck name.");

        return;
    }

    for (const Deck &deck : qAsConst(m_decks))
    {
        if (deck.name.compare(
                name, Qt::CaseInsensitive) == 0)
        {
            QMessageBox::warning(
                this, "Error",
                "A deck with this name already exists.");

            return;
        }
    }

    Deck newDeck;
    newDeck.name = name;

    m_decks.append(newDeck);

    saveData();
    updateDeckList();

    m_deckNameInput->clear();
}

// ==================== UPDATE DECK LIST ====================

void MainWindow::updateDeckList()
{
    if (!m_deckList)
        return;

    m_deckList->clear();

    for (const Deck &deck : qAsConst(m_decks))
    {
        const QString itemText =
            deck.name + " (" +
            QString::number(deck.words.size()) +
            " words)";

        m_deckList->addItem(itemText);
    }
}

// ==================== OPEN DECK ====================

void MainWindow::openDeck(int index)
{
    if (index < 0 || index >= m_decks.size())
        return;

    m_currentDeckIndex = index;

    updateDeckPage();

    if (m_pages)
        m_pages->setCurrentIndex(1);
}

// ==================== CLOSE DECK ====================

void MainWindow::closeDeck()
{
    saveData();
    updateDeckList();

    m_currentDeckIndex = -1;

    if (m_pages)
        m_pages->setCurrentIndex(0);
}

// ==================== RENAME DECK ====================

void MainWindow::renameDeck()
{
    if (!m_deckList || !m_deckNameInput)
        return;

    const int index = m_deckList->currentRow();

    if (index < 0 || index >= m_decks.size())
    {
        QMessageBox::warning(
            this, "Error",
            "Select a deck.");

        return;
    }

    const QString newName =
        m_deckNameInput->text().trimmed();

    if (newName.isEmpty())
    {
        QMessageBox::warning(
            this, "Error",
            "Enter a new name in the input field.");

        return;
    }

    for (int i = 0; i < m_decks.size(); ++i)
    {
        if (i != index &&
            m_decks[i].name.compare(
                newName, Qt::CaseInsensitive) == 0)
        {
            QMessageBox::warning(
                this, "Error",
                "A deck with this name already exists.");

            return;
        }
    }

    m_decks[index].name = newName;

    saveData();
    updateDeckList();

    m_deckNameInput->clear();
}

// ==================== DELETE DECK ====================

void MainWindow::deleteDeck()
{
    if (!m_deckList)
        return;

    const int index = m_deckList->currentRow();

    if (index < 0 || index >= m_decks.size())
    {
        QMessageBox::warning(
            this, "Error",
            "Select a deck.");

        return;
    }

    const QMessageBox::StandardButton answer =
        QMessageBox::question(
            this,
            "Delete Deck",
            "Are you sure you want to delete the deck \"" +
                m_decks[index].name +
                "\" and all its words?",
            QMessageBox::Yes | QMessageBox::No
            );

    if (answer != QMessageBox::Yes)
        return;

    m_decks.removeAt(index);

    if (m_currentDeckIndex == index)
        m_currentDeckIndex = -1;
    else if (m_currentDeckIndex > index)
        --m_currentDeckIndex;

    saveData();
    updateDeckList();
}

// ==================== DICTIONARY ====================

QWidget *MainWindow::createDictionaryTab()
{
    QWidget *page = new QWidget();

    QVBoxLayout *layout = new QVBoxLayout(page);

    QLabel *title = new QLabel("Add a New Word");

    QFont font;
    font.setPointSize(15);
    font.setBold(true);

    title->setFont(font);

    layout->addWidget(title);

    QFormLayout *form = new QFormLayout();

    m_englishInput = new QLineEdit();
    m_russianInput = new QLineEdit();
    m_hintInput = new QLineEdit();
    m_exampleInput = new QLineEdit();

    m_englishInput->setPlaceholderText(
        "For example: beautiful");

    m_russianInput->setPlaceholderText(
        "For example: красивый");

    m_hintInput->setPlaceholderText("Hint");
    m_exampleInput->setPlaceholderText(
        "Example sentence");

    form->addRow("English:", m_englishInput);
    form->addRow("Russian:", m_russianInput);
    form->addRow("Hint:", m_hintInput);
    form->addRow("Example:", m_exampleInput);

    layout->addLayout(form);

    QPushButton *addButton =
        new QPushButton("+ Add Word");

    layout->addWidget(addButton);

    QLabel *dictionaryTitle =
        new QLabel("Words in This Deck");

    dictionaryTitle->setFont(font);

    layout->addWidget(dictionaryTitle);

    m_dictionaryTable = new QTableWidget();

    m_dictionaryTable->setColumnCount(4);

    m_dictionaryTable->setHorizontalHeaderLabels(
        {"English", "Russian", "Hint", "Example"});

    m_dictionaryTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);

    m_dictionaryTable->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    m_dictionaryTable->setSelectionMode(
        QAbstractItemView::SingleSelection);

    m_dictionaryTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    layout->addWidget(m_dictionaryTable);

    QHBoxLayout *bottomLayout = new QHBoxLayout();

    QPushButton *speakButton =
        new QPushButton("Pronounce Word");

    QPushButton *deleteWordButton =
        new QPushButton("Delete Word");

    bottomLayout->addWidget(speakButton);
    bottomLayout->addWidget(deleteWordButton);

    layout->addLayout(bottomLayout);

    connect(addButton, &QPushButton::clicked,
            this, &MainWindow::addWord);

    connect(speakButton, &QPushButton::clicked,
            this, &MainWindow::speakWord);

    connect(m_dictionaryTable,
            &QTableWidget::itemDoubleClicked,
            this, [this](QTableWidgetItem *item)
            {
                Q_UNUSED(item);
                speakWord();
            });

    connect(deleteWordButton, &QPushButton::clicked,
            this, [this]()
            {
                if (!m_dictionaryTable)
                    return;

                const int row = m_dictionaryTable->currentRow();

                QVector<WordItem> &words = currentWords();

                if (row < 0 || row >= words.size())
                    return;

                words.removeAt(row);

                saveData();
                updateDeckPage();
            });

    return page;
}

// ==================== ADD WORD ====================

void MainWindow::addWord()
{
    if (m_currentDeckIndex < 0 ||
        m_currentDeckIndex >= m_decks.size())
    {
        QMessageBox::warning(
            this, "Error",
            "Open a deck first.");

        return;
    }

    if (!m_englishInput || !m_russianInput ||
        !m_hintInput || !m_exampleInput)
        return;

    const QString english =
        m_englishInput->text().trimmed();

    const QString russian =
        m_russianInput->text().trimmed();

    const QString hint =
        m_hintInput->text().trimmed();

    const QString example =
        m_exampleInput->text().trimmed();

    if (english.isEmpty() || russian.isEmpty())
    {
        QMessageBox::warning(
            this, "Error",
            "Enter the English word and its translation.");

        return;
    }

    WordItem word;

    word.english = english;
    word.russian = russian;
    word.hint = hint;
    word.example = example;

    // Add the word to the currently selected deck.
    m_decks[m_currentDeckIndex].words.append(word);

    saveData();
    updateDeckPage();

    m_englishInput->clear();
    m_russianInput->clear();
    m_hintInput->clear();
    m_exampleInput->clear();

    m_englishInput->setFocus();
}

// ==================== UPDATE DECK PAGE ====================

void MainWindow::updateDeckPage()
{
    if (m_currentDeckIndex < 0 ||
        m_currentDeckIndex >= m_decks.size())
        return;

    if (!m_deckTitle || !m_dictionaryTable)
        return;

    m_deckTitle->setText(
        m_decks[m_currentDeckIndex].name);

    const QVector<WordItem> &words = currentWords();

    m_dictionaryTable->setRowCount(words.size());

    for (int i = 0; i < words.size(); ++i)
    {
        m_dictionaryTable->setItem(
            i, 0,
            new QTableWidgetItem(words[i].english));

        m_dictionaryTable->setItem(
            i, 1,
            new QTableWidgetItem(words[i].russian));

        m_dictionaryTable->setItem(
            i, 2,
            new QTableWidgetItem(words[i].hint));

        m_dictionaryTable->setItem(
            i, 3,
            new QTableWidgetItem(words[i].example));
    }

    startCardSession();
    pickRandomSpellingWord();
    pickRandomSentencePrompt();

    updateDeckList();
}

// ==================== FLASHCARDS ====================

QWidget *MainWindow::createCardsTab()
{
    QWidget *page = new QWidget();

    QVBoxLayout *layout = new QVBoxLayout(page);

    QLabel *title = new QLabel("Flashcards");

    QFont font;
    font.setPointSize(16);
    font.setBold(true);

    title->setFont(font);

    layout->addWidget(title);
    layout->addStretch();

    m_cardWordLabel = new QLabel("English word");
    m_cardWordLabel->setAlignment(Qt::AlignCenter);

    QFont wordFont;
    wordFont.setPointSize(25);
    wordFont.setBold(true);

    m_cardWordLabel->setFont(wordFont);

    m_cardTranslationLabel = new QLabel("");
    m_cardTranslationLabel->setAlignment(Qt::AlignCenter);

    QFont translationFont;
    translationFont.setPointSize(19);

    m_cardTranslationLabel->setFont(translationFont);

    layout->addWidget(m_cardWordLabel);
    layout->addWidget(m_cardTranslationLabel);
    layout->addStretch();

    QHBoxLayout *buttons = new QHBoxLayout();

    m_flipButton =
        new QPushButton("Show Translation");

    m_nextCardButton =
        new QPushButton("Next Card");

    m_cardSpeakButton =
        new QPushButton("Pronounce");

    buttons->addWidget(m_flipButton);
    buttons->addWidget(m_nextCardButton);
    buttons->addWidget(m_cardSpeakButton);

    layout->addLayout(buttons);

    connect(m_flipButton, &QPushButton::clicked,
            this, &MainWindow::flipCard);

    connect(m_nextCardButton, &QPushButton::clicked,
            this, &MainWindow::nextCard);

    connect(m_cardSpeakButton, &QPushButton::clicked,
            this, &MainWindow::speakCurrentCard);

    return page;
}

void MainWindow::startCardSession()
{
    m_currentCardIndex = 0;
    m_cardFlipped = false;

    showCurrentCard();
}

void MainWindow::showCurrentCard()
{
    if (!m_cardWordLabel || !m_cardTranslationLabel)
        return;

    const QVector<WordItem> &words = currentWords();

    if (words.isEmpty())
    {
        m_cardWordLabel->setText("No words in this deck");
        m_cardTranslationLabel->clear();

        if (m_flipButton)
            m_flipButton->setEnabled(false);

        if (m_nextCardButton)
            m_nextCardButton->setEnabled(false);

        if (m_cardSpeakButton)
            m_cardSpeakButton->setEnabled(false);

        return;
    }

    m_currentCardIndex =
        qBound(0, m_currentCardIndex, words.size() - 1);

    if (m_flipButton)
        m_flipButton->setEnabled(true);

    if (m_nextCardButton)
        m_nextCardButton->setEnabled(true);

    if (m_cardSpeakButton)
        m_cardSpeakButton->setEnabled(true);

    m_cardWordLabel->setText(
        words[m_currentCardIndex].english);

    if (m_cardFlipped)
    {
        m_cardTranslationLabel->setText(
            words[m_currentCardIndex].russian);

        if (m_flipButton)
            m_flipButton->setText("Hide Translation");
    }
    else
    {
        m_cardTranslationLabel->clear();

        if (m_flipButton)
            m_flipButton->setText("Show Translation");
    }
}

void MainWindow::flipCard()
{
    m_cardFlipped = !m_cardFlipped;
    showCurrentCard();
}

void MainWindow::nextCard()
{
    const QVector<WordItem> &words = currentWords();

    if (words.isEmpty())
        return;

    ++m_currentCardIndex;

    if (m_currentCardIndex >= words.size())
        m_currentCardIndex = 0;

    m_cardFlipped = false;

    showCurrentCard();
}

void MainWindow::speakCurrentCard()
{
    const QVector<WordItem> &words = currentWords();

    if (words.isEmpty())
        return;

    if (m_currentCardIndex < 0 ||
        m_currentCardIndex >= words.size())
        return;

    speakText(words[m_currentCardIndex].english);
}

// ==================== SPELLING ====================

QWidget *MainWindow::createSpellingTab()
{
    QWidget *page = new QWidget();

    QVBoxLayout *layout = new QVBoxLayout(page);

    QLabel *title =
        new QLabel("Spelling Practice");

    QFont font;
    font.setPointSize(16);
    font.setBold(true);

    title->setFont(font);

    layout->addWidget(title);
    layout->addStretch();

    m_spellingQuestionLabel =
        new QLabel("Click \"New Word\" to start");

    m_spellingQuestionLabel->setAlignment(Qt::AlignCenter);

    QFont questionFont;
    questionFont.setPointSize(20);

    m_spellingQuestionLabel->setFont(questionFont);

    layout->addWidget(m_spellingQuestionLabel);

    m_spellingSpeakButton =
        new QPushButton("Listen to the Word");

    layout->addWidget(m_spellingSpeakButton);

    m_spellingInput = new QLineEdit();

    m_spellingInput->setPlaceholderText(
        "Type the word you hear...");

    layout->addWidget(m_spellingInput);

    QPushButton *checkButton =
        new QPushButton("Check Answer");

    QPushButton *newWordButton =
        new QPushButton("New Word");

    layout->addWidget(checkButton);
    layout->addWidget(newWordButton);

    m_spellingResultLabel = new QLabel("");
    m_spellingResultLabel->setAlignment(Qt::AlignCenter);

    layout->addWidget(m_spellingResultLabel);
    layout->addStretch();

    connect(checkButton, &QPushButton::clicked,
            this, &MainWindow::checkSpelling);

    connect(newWordButton, &QPushButton::clicked,
            this, &MainWindow::pickRandomSpellingWord);

    connect(m_spellingInput, &QLineEdit::returnPressed,
            this, &MainWindow::checkSpelling);

    connect(m_spellingSpeakButton, &QPushButton::clicked,
            this, &MainWindow::speakSpellingWord);

    return page;
}

void MainWindow::pickRandomSpellingWord()
{
    if (!m_spellingQuestionLabel ||
        !m_spellingInput ||
        !m_spellingResultLabel)
        return;

    const QVector<WordItem> &words = currentWords();

    if (words.isEmpty())
    {
        m_spellingQuestionLabel->setText(
            "No words in this deck");

        m_spellingInput->clear();
        m_spellingResultLabel->clear();

        m_spellingWordIndex = -1;

        return;
    }

    m_spellingWordIndex =
        QRandomGenerator::global()->bounded(words.size());

    m_spellingQuestionLabel->setText(
        "Translation: " +
        words[m_spellingWordIndex].russian);

    m_spellingInput->clear();
    m_spellingResultLabel->clear();
}

void MainWindow::checkSpelling()
{
    if (!m_spellingInput || !m_spellingResultLabel)
        return;

    const QVector<WordItem> &words = currentWords();

    if (m_spellingWordIndex < 0 ||
        m_spellingWordIndex >= words.size())
        return;

    const QString answer =
        m_spellingInput->text().trimmed();

    const QString correct =
        words[m_spellingWordIndex].english;

    if (answer.compare(
            correct, Qt::CaseInsensitive) == 0)
    {
        m_spellingResultLabel->setText("Correct!");

        m_spellingResultLabel->setStyleSheet(
            "color: #238636; font-weight: bold;");
    }
    else
    {
        m_spellingResultLabel->setText(
            "Incorrect. Correct answer: " + correct);

        m_spellingResultLabel->setStyleSheet(
            "color: #d64545; font-weight: bold;");
    }
}

void MainWindow::speakSpellingWord()
{
    const QVector<WordItem> &words = currentWords();

    if (m_spellingWordIndex < 0 ||
        m_spellingWordIndex >= words.size())
        return;

    speakText(words[m_spellingWordIndex].english);
}

// ==================== SENTENCES ====================

QWidget *MainWindow::createSentencesTab()
{
    QWidget *page = new QWidget();

    QVBoxLayout *layout = new QVBoxLayout(page);

    QLabel *title =
        new QLabel("Sentence Practice");

    QFont font;
    font.setPointSize(16);
    font.setBold(true);

    title->setFont(font);

    layout->addWidget(title);
    layout->addStretch();

    m_sentenceQuestionLabel =
        new QLabel("Click \"New Word\" to start");

    m_sentenceQuestionLabel->setAlignment(Qt::AlignCenter);

    QFont questionFont;
    questionFont.setPointSize(20);

    m_sentenceQuestionLabel->setFont(questionFont);

    layout->addWidget(m_sentenceQuestionLabel);

    m_sentenceSpeakButton =
        new QPushButton("Pronounce Word");

    layout->addWidget(m_sentenceSpeakButton);

    m_sentenceInput = new QTextEdit();

    m_sentenceInput->setPlaceholderText(
        "Write a sentence using this word...");

    m_sentenceInput->setMaximumHeight(130);

    layout->addWidget(m_sentenceInput);

    QPushButton *checkButton =
        new QPushButton("Check Answer");

    QPushButton *newWordButton =
        new QPushButton("New Word");

    layout->addWidget(checkButton);
    layout->addWidget(newWordButton);

    m_sentenceResultLabel = new QLabel("");

    m_sentenceResultLabel->setAlignment(Qt::AlignCenter);

    layout->addWidget(m_sentenceResultLabel);
    layout->addStretch();

    connect(checkButton, &QPushButton::clicked,
            this, &MainWindow::checkSentence);

    connect(newWordButton, &QPushButton::clicked,
            this, &MainWindow::pickRandomSentencePrompt);

    connect(m_sentenceSpeakButton, &QPushButton::clicked,
            this, &MainWindow::speakSentenceWord);

    return page;
}

void MainWindow::pickRandomSentencePrompt()
{
    if (!m_sentenceQuestionLabel ||
        !m_sentenceInput ||
        !m_sentenceResultLabel)
        return;

    const QVector<WordItem> &words = currentWords();

    if (words.isEmpty())
    {
        m_sentenceQuestionLabel->setText(
            "No words in this deck");

        m_sentenceInput->clear();
        m_sentenceResultLabel->clear();

        m_sentenceWordIndex = -1;

        return;
    }

    m_sentenceWordIndex =
        QRandomGenerator::global()->bounded(words.size());

    m_sentenceQuestionLabel->setText(
        "Write a sentence using the word: " +
        words[m_sentenceWordIndex].english);

    m_sentenceInput->clear();
    m_sentenceResultLabel->clear();
}

void MainWindow::checkSentence()
{
    if (!m_sentenceInput || !m_sentenceResultLabel)
        return;

    const QVector<WordItem> &words = currentWords();

    if (m_sentenceWordIndex < 0 ||
        m_sentenceWordIndex >= words.size())
        return;

    const QString answer =
        m_sentenceInput->toPlainText().trimmed();

    if (answer.isEmpty())
    {
        m_sentenceResultLabel->setText(
            "Write a sentence first.");

        return;
    }

    const QString word =
        words[m_sentenceWordIndex].english;

    if (answer.contains(word, Qt::CaseInsensitive))
    {
        m_sentenceResultLabel->setText(
            "The word was found in your sentence!");

        m_sentenceResultLabel->setStyleSheet(
            "color: #238636; font-weight: bold;");
    }
    else
    {
        m_sentenceResultLabel->setText(
            "Try to use the word: " + word);

        m_sentenceResultLabel->setStyleSheet(
            "color: #d64545; font-weight: bold;");
    }
}

void MainWindow::speakSentenceWord()
{
    const QVector<WordItem> &words = currentWords();

    if (m_sentenceWordIndex < 0 ||
        m_sentenceWordIndex >= words.size())
        return;

    speakText(words[m_sentenceWordIndex].english);
}

// ==================== ABOUT US ====================

QWidget *MainWindow::createAboutTab()
{
    QWidget *page = new QWidget();

    // Принудительно задаём белый фон и чёрный текст
    // только для страницы About Us.
    page->setStyleSheet(
        "QWidget {"
        " background-color: white;"
        " color: black;"
        "}"
        "QLabel {"
        " color: black;"
        " background-color: transparent;"
        "}"
        );

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(35, 25, 35, 25);
    layout->setSpacing(12);

    QLabel *title = new QLabel("О ПРОЕКТЕ");

    QFont titleFont;
    titleFont.setPointSize(22);
    titleFont.setBold(true);

    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(
        "color: black; background-color: transparent;");

    layout->addWidget(title);

    QLabel *projectInfo = new QLabel(
        "<b>Тема проекта:</b> «Проектирование и разработка "
        "программного тренажёра для изучения английской лексики»."
        );

    projectInfo->setWordWrap(true);
    projectInfo->setStyleSheet(
        "color: black; background-color: transparent;");
    layout->addWidget(projectInfo);

    QLabel *relevanceTitle =
        new QLabel("АКТУАЛЬНОСТЬ ТЕМЫ");

    relevanceTitle->setStyleSheet(
        "color: black; background-color: transparent; font-weight: bold;");

    QLabel *relevanceText = new QLabel(
        "В современном мире английский язык является одним из "
        "основных средств международного общения, образования "
        "и профессиональной деятельности. Одной из основных "
        "трудностей при его изучении является запоминание и "
        "правильное использование новых слов. Традиционные "
        "методы обучения не всегда обеспечивают достаточную "
        "практику и закрепление материала. Поэтому разработка "
        "интерактивного программного тренажёра, позволяющего "
        "изучать и повторять английскую лексику с помощью "
        "различных упражнений, является актуальной задачей."
        );

    relevanceText->setWordWrap(true);
    relevanceText->setStyleSheet(
        "color: black; background-color: transparent;");

    layout->addWidget(relevanceTitle);
    layout->addWidget(relevanceText);

    QLabel *goalTitle = new QLabel("ЦЕЛЬ ПРОЕКТА");
    goalTitle->setStyleSheet(
        "color: black; background-color: transparent; font-weight: bold;");

    QLabel *goalText = new QLabel(
        "Спроектировать и разработать программный тренажёр "
        "для изучения, запоминания и закрепления английской "
        "лексики с использованием интерактивных упражнений."
        );

    goalText->setWordWrap(true);
    goalText->setStyleSheet(
        "color: black; background-color: transparent;");

    layout->addWidget(goalTitle);
    layout->addWidget(goalText);

    QLabel *tasksTitle = new QLabel("ЗАДАЧИ ПРОЕКТА");
    tasksTitle->setStyleSheet(
        "color: black; background-color: transparent; font-weight: bold;");

    QLabel *tasksText = new QLabel(
        "1. Изучить существующие методы и программные средства "
        "изучения английской лексики.<br>"
        "2. Определить основные функциональные требования к приложению.<br>"
        "3. Разработать структуру и интерфейс программного тренажёра.<br>"
        "4. Реализовать функции добавления, хранения и организации "
        "слов в тематические колоды.<br>"
        "5. Разработать упражнения для тренировки лексики и правописания.<br>"
        "6. Реализовать функцию озвучивания английских слов.<br>"
        "7. Провести тестирование разработанного приложения."
        );

    tasksText->setWordWrap(true);
    tasksText->setStyleSheet(
        "color: black; background-color: transparent;");

    layout->addWidget(tasksTitle);
    layout->addWidget(tasksText);

    QLabel *objectTitle =
        new QLabel("ОБЪЕКТ ИССЛЕДОВАНИЯ");

    objectTitle->setStyleSheet(
        "color: black; background-color: transparent; font-weight: bold;");

    QLabel *objectText = new QLabel(
        "Процесс изучения и усвоения английской лексики."
        );

    objectText->setWordWrap(true);
    objectText->setStyleSheet(
        "color: black; background-color: transparent;");

    layout->addWidget(objectTitle);
    layout->addWidget(objectText);

    QLabel *subjectTitle =
        new QLabel("ПРЕДМЕТ ИССЛЕДОВАНИЯ");

    subjectTitle->setStyleSheet(
        "color: black; background-color: transparent; font-weight: bold;");

    QLabel *subjectText = new QLabel(
        "Программные методы и средства автоматизации изучения, "
        "запоминания и закрепления английской лексики."
        );

    subjectText->setWordWrap(true);
    subjectText->setStyleSheet(
        "color: black; background-color: transparent;");

    layout->addWidget(subjectTitle);
    layout->addWidget(subjectText);

    QLabel *significanceTitle =
        new QLabel("ПРАКТИЧЕСКАЯ ЗНАЧИМОСТЬ");

    significanceTitle->setStyleSheet(
        "color: black; background-color: transparent; font-weight: bold;");

    QLabel *significanceText = new QLabel(
        "Разработанный программный тренажёр может использоваться "
        "самостоятельно изучающими английский язык, а также "
        "преподавателями в качестве дополнительного инструмента "
        "для организации занятий и повторения учебного материала."
        );

    significanceText->setWordWrap(true);
    significanceText->setStyleSheet(
        "color: black; background-color: transparent;");

    layout->addWidget(significanceTitle);
    layout->addWidget(significanceText);

    layout->addStretch();

    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setWidget(page);

    // Белый фон также задаётся области прокрутки и её viewport.
    scrollArea->setStyleSheet(
        "QScrollArea {"
        " background-color: white;"
        " border: none;"
        "}"
        "QScrollArea > QWidget > QWidget {"
        " background-color: white;"
        "}"
        );

    scrollArea->viewport()->setStyleSheet(
        "background-color: white;"
        );

    return scrollArea;
}

// ==================== SAVE DATA ====================

void MainWindow::saveData()
{
    QJsonObject root;
    QJsonArray decksArray;

    for (const Deck &deck : qAsConst(m_decks))
    {
        QJsonObject deckObject;

        deckObject["name"] = deck.name;

        QJsonArray wordsArray;

        for (const WordItem &word : qAsConst(deck.words))
        {
            QJsonObject wordObject;

            wordObject["english"] = word.english;
            wordObject["russian"] = word.russian;
            wordObject["hint"] = word.hint;
            wordObject["example"] = word.example;

            wordsArray.append(wordObject);
        }

        deckObject["words"] = wordsArray;

        decksArray.append(deckObject);
    }

    root["decks"] = decksArray;

    const QJsonDocument document(root);

    QFile file(dataFilePath());

    if (!file.open(QIODevice::WriteOnly))
    {
        QMessageBox::warning(
            this,
            "Save Error",
            "Could not save data:\n" +
                file.errorString());

        return;
    }

    file.write(document.toJson(QJsonDocument::Indented));
    file.close();
}

// ==================== LOAD DATA ====================

void MainWindow::loadData()
{
    QFile file(dataFilePath());

    if (file.exists() && file.open(QIODevice::ReadOnly))
    {
        const QByteArray data = file.readAll();
        file.close();

        QJsonParseError error;

        const QJsonDocument document =
            QJsonDocument::fromJson(data, &error);

        if (error.error == QJsonParseError::NoError &&
            document.isObject())
        {
            const QJsonObject root = document.object();

            const QJsonArray decksArray =
                root["decks"].toArray();

            m_decks.clear();

            for (const QJsonValue &deckValue :
                 qAsConst(decksArray))
            {
                const QJsonObject deckObject =
                    deckValue.toObject();

                Deck deck;

                deck.name =
                    deckObject["name"].toString();

                const QJsonArray wordsArray =
                    deckObject["words"].toArray();

                for (const QJsonValue &wordValue :
                     qAsConst(wordsArray))
                {
                    const QJsonObject wordObject =
                        wordValue.toObject();

                    WordItem word;

                    word.english =
                        wordObject["english"].toString();

                    word.russian =
                        wordObject["russian"].toString();

                    word.hint =
                        wordObject["hint"].toString();

                    word.example =
                        wordObject["example"].toString();

                    deck.words.append(word);
                }

                if (!deck.name.isEmpty())
                    m_decks.append(deck);
            }

            return;
        }
    }

    // Import old data from words.json
    // if decks.json does not exist yet.

    QFile oldFile(oldDataFilePath());

    if (oldFile.exists() &&
        oldFile.open(QIODevice::ReadOnly))
    {
        const QByteArray data = oldFile.readAll();
        oldFile.close();

        QJsonParseError error;

        const QJsonDocument document =
            QJsonDocument::fromJson(data, &error);

        if (error.error == QJsonParseError::NoError &&
            document.isObject())
        {
            const QJsonObject root = document.object();

            const QJsonArray wordsArray =
                root["words"].toArray();

            if (!wordsArray.isEmpty())
            {
                Deck oldDeck;
                oldDeck.name = "My Words";

                for (const QJsonValue &value :
                     qAsConst(wordsArray))
                {
                    const QJsonObject object =
                        value.toObject();

                    WordItem word;

                    word.english =
                        object["english"].toString();

                    word.russian =
                        object["russian"].toString();

                    word.hint =
                        object["hint"].toString();

                    word.example =
                        object["example"].toString();

                    oldDeck.words.append(word);
                }

                m_decks.append(oldDeck);
                saveData();
            }
        }
    }
}

// ==================== STYLE ====================

void MainWindow::setupStyle()
{
    setStyleSheet(
        "QMainWindow {"
        "background-color: #f4f6fa;"
        "}"

        "QWidget {"
        "color: #252a34;"
        "font-size: 14px;"
        "}"

        "QLabel {"
        "background: transparent;"
        "}"

        "QLineEdit, QTextEdit {"
        "background-color: white;"
        "border: 1px solid #d5dbe5;"
        "border-radius: 7px;"
        "padding: 9px;"
        "}"

        "QLineEdit:focus, QTextEdit:focus {"
        "border: 1px solid #6488d8;"
        "}"

        "QPushButton {"
        "background-color: #5478c8;"
        "color: white;"
        "border: none;"
        "border-radius: 7px;"
        "padding: 10px 16px;"
        "}"

        "QPushButton:hover {"
        "background-color: #4165b3;"
        "}"

        "QPushButton:pressed {"
        "background-color: #34549a;"
        "}"

        "QPushButton:disabled {"
        "background-color: #aeb8ca;"
        "}"

        "QListWidget, QTableWidget {"
        "background-color: white;"
        "border: 1px solid #dce1e9;"
        "border-radius: 7px;"
        "}"

        "QListWidget::item {"
        "padding: 12px;"
        "}"

        "QListWidget::item:selected {"
        "background-color: #dce7ff;"
        "color: #253d70;"
        "}"

        "QHeaderView::section {"
        "background-color: #e9edf5;"
        "padding: 8px;"
        "border: none;"
        "font-weight: bold;"
        "}"

        "QTabWidget::pane {"
        "border: 1px solid #dce1e9;"
        "background-color: white;"
        "border-radius: 7px;"
        "}"

        "QTabBar::tab {"
        "background-color: #e9edf5;"
        "padding: 11px 18px;"
        "margin-right: 3px;"
        "border-top-left-radius: 6px;"
        "border-top-right-radius: 6px;"
        "}"

        "QTabBar::tab:selected {"
        "background-color: white;"
        "color: #4165b3;"
        "font-weight: bold;"
        "}"
        );
}